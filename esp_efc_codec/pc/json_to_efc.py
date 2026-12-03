#!/usr/bin/env python3
"""Convert a Lottie JSON animation (.json) directly into a compact, fast EFC clip.

Release-ready dual-path pipeline (C/C++ when available, pure-Python fallback):
- Automatically uses `build/efc_tool` (C encoder) and `build/libtvg_lottie.so`
  (C++ ThorVG renderer) when present for maximum speed, and seamlessly falls back
  to the pure-Python + NumPy Lottie renderer and `efc_py.py` (symbol-shuffled
  pure-Python EFC codec) in release environments where C/C++ binaries are absent.
- Applies structure-preserving Lottie optimizations:
  1. AST cleanup: snaps nearly full-screen background layers to the canvas,
     removes <1.5 px accidental keyframe micro-drift during holds, flattens
     <=4-stop gradients on moving sub-asset particles while keeping full-screen
     and multi-stop background gradients intact, and stabilizes multi-glyph text
     layers after fade-in.
  2. Outline edge coverage control (`--aa-mode 1` crisp or `2` 2-level) while
     keeping 100% smooth gradients (`gf`) and layer opacity fades (`o`).
  3. Hybrid tile quantization: channel-adaptive perceptual Bayer smoothing on
     native gradients, supersampled RGB565 only around detected vector edges,
     and bit-exact background shades in the T=1 palette.
  4. Automatic transition step ratio (`--step`) to fit within `--max-bytes`
     (defaults to the input `.json` file size).
"""
from __future__ import annotations

import argparse
from concurrent.futures import ThreadPoolExecutor
import copy
import ctypes
import glob
import json
import math
import os
import shutil
import subprocess
import sys
import tempfile
import time

import numpy as np
from PIL import Image, ImageDraw

PC_DIR = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, PC_DIR)
import efc_quality as qmet
import video_to_efc as v2e

BUILD_DIR = os.path.join(PC_DIR, "build")
EFC_TOOL = os.path.join(BUILD_DIR, "efc_tool")
TVG_SO = os.path.join(BUILD_DIR, "libtvg_lottie.so")


# ---------------------------------------------------------------------------
# Lottie AST Optimization
# ---------------------------------------------------------------------------

def count_paths(shapes: list) -> int:
    total = 0
    for item in shapes:
        ty = item.get("ty")
        if ty == "gr":
            total += count_paths(item.get("it", []))
        elif ty in ("sh", "rc", "el", "sr"):
            total += 1
    return total


def simplify_asset_shapes(items: list, opacity_scale: float = 1.0) -> None:
    for item in items:
        ty = item.get("ty")
        if ty == "gr":
            simplify_asset_shapes(item.get("it", []), opacity_scale)
        elif ty == "gf":
            n_stops = item.get("g", {}).get("p", 0)
            k = item.get("g", {}).get("k", {}).get("k", [])
            if 0 < n_stops <= 4 and len(k) >= n_stops * 4 and isinstance(k[0], (int, float)):
                r_m = sum(k[i * 4 + 1] for i in range(n_stops)) / n_stops * opacity_scale
                g_m = sum(k[i * 4 + 2] for i in range(n_stops)) / n_stops * opacity_scale
                b_m = sum(k[i * 4 + 3] for i in range(n_stops)) / n_stops * opacity_scale
                item.clear()
                item.update({
                    "ty": "fl",
                    "c": {"a": 0, "k": [r_m, g_m, b_m, 1]},
                    "o": {"a": 0, "k": 100},
                    "r": 1,
                    "bm": 0,
                    "nm": "flat_gf",
                    "hd": False,
                })
        elif ty == "fl" and opacity_scale != 1.0:
            c = item.get("c", {}).get("k")
            if isinstance(c, list) and len(c) >= 3 and isinstance(c[0], (int, float)):
                c[0] *= opacity_scale
                c[1] *= opacity_scale
                c[2] *= opacity_scale


def optimize_lottie_ast(doc: dict, flatten_subasset_gradients: bool = True,
                        stabilize_text: bool = False) -> dict:
    doc = copy.deepcopy(doc)
    w, h = float(doc.get("w", 0)), float(doc.get("h", 0))
    if flatten_subasset_gradients:
        for asset in doc.get("assets", []):
            for layer in asset.get("layers", []):
                simplify_asset_shapes(layer.get("shapes", []), 1.0)

    layers = doc.get("layers", [])
    for l_idx, layer in enumerate(layers):
        ks = layer.get("ks", {})
        p = ks.get("p", {})
        # Only snap the bottom-most background layer to exact canvas center
        if l_idx == len(layers) - 1 and p.get("a") == 0 and isinstance(p.get("k"), list) and len(p["k"]) >= 2:
            if abs(p["k"][0] - w / 2.0) < 2.0 and abs(p["k"][1] - h / 2.0) < 2.0:
                p["k"][0] = w / 2.0
                p["k"][1] = h / 2.0

        # Deduplicate accidental <0.5px micro-drift during static holds
        if p.get("a") == 1 and isinstance(p.get("k"), list):
            pkfs = p["k"]
            for i in range(len(pkfs) - 1):
                s0 = pkfs[i].get("s")
                s1 = pkfs[i + 1].get("s")
                to0 = pkfs[i].get("to", [0, 0])
                ti0 = pkfs[i].get("ti", [0, 0])
                if (isinstance(s0, list) and isinstance(s1, list) and len(s0) >= 2 and len(s1) >= 2
                        and abs(s0[0] - s1[0]) + abs(s0[1] - s1[1]) < 0.5
                        and sum(abs(x) for x in to0[:2]) + sum(abs(x) for x in ti0[:2]) < 0.5):
                    pkfs[i + 1]["s"] = list(s0)

        for grp in layer.get("shapes", []):
            for it in grp.get("it", []):
                if it.get("ty") == "sh" and it.get("ks", {}).get("a") == 1:
                    kfs = it["ks"]["k"]
                    for i in range(len(kfs) - 1):
                        d0 = kfs[i].get("s", [{}])[0]
                        d1 = kfs[i + 1].get("s", [{}])[0]
                        s0, s1 = d0.get("v"), d1.get("v")
                        i0, i1 = d0.get("i"), d1.get("i")
                        o0, o1 = d0.get("o"), d1.get("o")
                        if s0 and s1 and len(s0) == len(s1):
                            max_d = max(
                                abs(a[0] - b[0]) + abs(a[1] - b[1])
                                for a, b in zip(s0, s1)
                            )
                            if i0 and i1 and len(i0) == len(i1):
                                max_d = max(max_d, max(abs(a[0] - b[0]) + abs(a[1] - b[1]) for a, b in zip(i0, i1)))
                            if o0 and o1 and len(o0) == len(o1):
                                max_d = max(max_d, max(abs(a[0] - b[0]) + abs(a[1] - b[1]) for a, b in zip(o0, o1)))
                            if max_d < 0.5:
                                kfs[i + 1]["s"] = copy.deepcopy(kfs[i]["s"])
    return doc


# ---------------------------------------------------------------------------
# Pure-Python Vectorized Lottie Renderer (No C/C++ or External Dependencies)
# ---------------------------------------------------------------------------

def _solve_bezier_x(u: float, x1: float, x2: float) -> float:
    if u <= 0.0:
        return 0.0
    if u >= 1.0:
        return 1.0
    t = u
    for _ in range(6):
        inv = 1.0 - t
        bx = 3.0 * inv * inv * t * x1 + 3.0 * inv * t * t * x2 + t * t * t - u
        if abs(bx) < 1e-6:
            break
        dbx = 3.0 * inv * inv * x1 + 6.0 * inv * t * (x2 - x1) + 3.0 * t * t * (1.0 - x2)
        if abs(dbx) < 1e-6:
            break
        t = min(1.0, max(0.0, t - bx / dbx))
    return t


def _eval_bezier_1d(u: float, ox: float, oy: float, ix: float, iy: float) -> float:
    if abs(ox - oy) < 1e-4 and abs(ix - iy) < 1e-4:
        return u
    t = _solve_bezier_x(u, float(ox), float(ix))
    inv = 1.0 - t
    return 3.0 * inv * inv * t * float(oy) + 3.0 * inv * t * t * float(iy) + t * t * t


def _scalar(v):
    return v[0] if isinstance(v, list) else v


def _eval_kf(prop: dict, frame: float):
    if not isinstance(prop, dict):
        return prop
    if prop.get("a", 0) == 0:
        return prop.get("k")
    kfs = prop.get("k", [])
    if not kfs:
        return None
    if frame <= kfs[0]["t"]:
        return kfs[0]["s"]
    if frame >= kfs[-1]["t"]:
        if "s" in kfs[-1]:
            return kfs[-1]["s"]
        return kfs[-2].get("e", kfs[-2]["s"])
    for idx in range(len(kfs) - 1):
        k0, k1 = kfs[idx], kfs[idx + 1]
        t0, t1 = float(k0["t"]), float(k1["t"])
        if t0 <= frame < t1:
            if k0.get("h") == 1 or t1 <= t0:
                return k0["s"]
            v0 = k0["s"]
            v1 = k1.get("s", k0.get("e", v0))
            u = (frame - t0) / (t1 - t0)
            if "o" in k0 and "i" in k0:
                ox, oy = _scalar(k0["o"]["x"]), _scalar(k0["o"]["y"])
                ix, iy = _scalar(k0["i"]["x"]), _scalar(k0["i"]["y"])
                w = _eval_bezier_1d(u, ox, oy, ix, iy)
            else:
                w = u
            if isinstance(v0, list) and len(v0) > 0 and isinstance(v0[0], dict) and "v" in v0[0]:
                s0, s1 = v0[0], v1[0]
                return [{
                    "c": s0.get("c", True),
                    "v": (np.asarray(s0["v"], np.float32) * (1.0 - w) + np.asarray(s1["v"], np.float32) * w).tolist(),
                    "i": (np.asarray(s0["i"], np.float32) * (1.0 - w) + np.asarray(s1["i"], np.float32) * w).tolist(),
                    "o": (np.asarray(s0["o"], np.float32) * (1.0 - w) + np.asarray(s1["o"], np.float32) * w).tolist(),
                }]
            a0 = np.asarray(v0, dtype=np.float64)
            a1 = np.asarray(v1, dtype=np.float64)
            if "to" in k0 and "ti" in k0 and isinstance(k0["to"], list) and isinstance(k0["ti"], list):
                to_v = np.asarray(k0["to"][:len(a0)], dtype=np.float64)
                ti_v = np.asarray(k0["ti"][:len(a0)], dtype=np.float64)
                if np.abs(to_v).sum() + np.abs(ti_v).sum() > 1e-3:
                    inv = 1.0 - w
                    p1 = a0 + to_v
                    p2 = a1 + ti_v
                    return (
                        (inv ** 3) * a0 + 3.0 * (inv ** 2) * w * p1
                        + 3.0 * inv * (w ** 2) * p2 + (w ** 3) * a1
                    ).tolist()
            return (a0 + w * (a1 - a0)).tolist()
    return kfs[-1].get("s", kfs[-2].get("e", kfs[-2]["s"]))


def _make_matrix(ks: dict, frame: float) -> tuple[np.ndarray, float]:
    if not ks:
        return np.eye(3, dtype=np.float64), 100.0
    a = _eval_kf(ks.get("a", {"a": 0, "k": [0, 0]}), frame) or [0, 0]
    p_prop = ks.get("p", {"a": 0, "k": [0, 0]})
    if isinstance(p_prop, dict) and p_prop.get("s") and "x" in p_prop and "y" in p_prop:
        # Lottie separated-dimension position has no combined `k` value.
        # Evaluate its animated x/y channels independently.
        p = [
            _scalar(_eval_kf(p_prop["x"], frame)),
            _scalar(_eval_kf(p_prop["y"], frame)),
        ]
    else:
        p = _eval_kf(p_prop, frame) or [0, 0]
    s = _eval_kf(ks.get("s", {"a": 0, "k": [100, 100]}), frame) or [100, 100]
    r = _eval_kf(ks.get("r", ks.get("rz", {"a": 0, "k": 0})), frame) or 0
    rx = _eval_kf(ks.get("rx", {"a": 0, "k": 0}), frame) or 0
    ry = _eval_kf(ks.get("ry", {"a": 0, "k": 0}), frame) or 0
    o = _eval_kf(ks.get("o", {"a": 0, "k": 100}), frame)
    if o is None:
        o = 100.0
    ax, ay = float(a[0]), float(a[1])
    px, py = float(p[0]), float(p[1])
    # Orthographic projection for the common 3D-layer case.  This preserves
    # the visible foreshortening from X/Y rotations without requiring a full
    # perspective camera implementation.
    sx = (float(s[0]) / 100.0) * math.cos(math.radians(float(_scalar(ry))))
    sy = (float(s[1]) / 100.0) * math.cos(math.radians(float(_scalar(rx))))
    rad = math.radians(float(_scalar(r)))
    cs, sn = math.cos(rad), math.sin(rad)
    m00 = cs * sx
    m01 = -sn * sy
    m10 = sn * sx
    m11 = cs * sy
    tx = px - m00 * ax - m01 * ay
    ty = py - m10 * ax - m11 * ay
    M = np.array([[m00, m01, tx], [m10, m11, ty], [0.0, 0.0, 1.0]], dtype=np.float64)
    return M, float(_scalar(o))


_BEZ_T = np.linspace(0.0, 1.0, 13, dtype=np.float64)[1:, None]
_BEZ_INV = 1.0 - _BEZ_T
_BEZ_W0 = _BEZ_INV ** 3
_BEZ_W1 = 3.0 * (_BEZ_INV ** 2) * _BEZ_T
_BEZ_W2 = 3.0 * _BEZ_INV * (_BEZ_T ** 2)
_BEZ_W3 = _BEZ_T ** 3


def _flatten_sh(sh_dict: dict, M: np.ndarray) -> np.ndarray:
    if isinstance(sh_dict, list):
        sh_dict = sh_dict[0]
    v = np.asarray(sh_dict["v"], dtype=np.float64)
    i = np.asarray(sh_dict["i"], dtype=np.float64)
    o = np.asarray(sh_dict["o"], dtype=np.float64)
    closed = bool(sh_dict.get("c", True))
    n = len(v)
    if n == 0:
        return np.zeros((0, 2), dtype=np.float64)
    pts = [v[0:1]]
    seg_n = n if closed else n - 1
    for k in range(seg_n):
        nxt = (k + 1) % n
        p0 = v[k]
        p3 = v[nxt]
        oi = o[k]
        ii = i[nxt]
        if abs(oi[0]) + abs(oi[1]) + abs(ii[0]) + abs(ii[1]) < 1e-3:
            pts.append(p3[None, :])
        else:
            p1 = p0 + oi
            p2 = p3 + ii
            seg = _BEZ_W0 * p0 + _BEZ_W1 * p1 + _BEZ_W2 * p2 + _BEZ_W3 * p3
            pts.append(seg)
    poly = np.concatenate(pts, axis=0)
    return poly @ M[:2, :2].T + M[:2, 2]


def _flatten_rc(rc_item: dict, frame: float, M: np.ndarray) -> np.ndarray:
    p = _eval_kf(rc_item.get("p", {"a": 0, "k": [0, 0]}), frame)
    s = _eval_kf(rc_item.get("s", {"a": 0, "k": [0, 0]}), frame)
    r = _scalar(_eval_kf(rc_item.get("r", {"a": 0, "k": 0}), frame) or 0)
    cx, cy = float(p[0]), float(p[1])
    hw, hh = float(s[0]) * 0.5, float(s[1]) * 0.5
    rad = min(float(r), hw, hh)
    if rad <= 0.5:
        poly = np.array([
            [cx - hw, cy - hh],
            [cx + hw, cy - hh],
            [cx + hw, cy + hh],
            [cx - hw, cy + hh],
            [cx - hw, cy - hh],
        ], dtype=np.float64)
    else:
        ang = np.linspace(0, math.pi * 0.5, 6)
        cs, sn = np.cos(ang), np.sin(ang)
        c0 = np.column_stack([cx + hw - rad + rad * cs, cy - hh + rad - rad * sn])[::-1]
        c1 = np.column_stack([cx + hw - rad + rad * cs, cy + hh - rad + rad * sn])
        c2 = np.column_stack([cx - hw + rad - rad * cs, cy + hh - rad + rad * sn])[::-1]
        c3 = np.column_stack([cx - hw + rad - rad * cs, cy - hh + rad - rad * sn])
        poly = np.vstack([c0, c1, c2, c3, c0[:1]])
    return poly @ M[:2, :2].T + M[:2, 2]


def _flatten_el(el_item: dict, frame: float, M: np.ndarray) -> np.ndarray:
    p = _eval_kf(el_item.get("p", {"a": 0, "k": [0, 0]}), frame)
    s = _eval_kf(el_item.get("s", {"a": 0, "k": [0, 0]}), frame)
    cx, cy = float(p[0]), float(p[1])
    rx, ry = float(s[0]) * 0.5, float(s[1]) * 0.5
    ang = np.linspace(0, 2.0 * math.pi, 33)
    poly = np.column_stack([cx + rx * np.cos(ang), cy + ry * np.sin(ang)])
    return poly @ M[:2, :2].T + M[:2, 2]


def _trim_polyline(poly: np.ndarray, start: float, end: float,
                   offset: float = 0.0) -> list[np.ndarray]:
    """Trim a flattened path using normalized Lottie start/end positions."""
    if len(poly) < 2:
        return []
    raw_span = end - start
    if abs(raw_span) >= 1.0 - 1e-6:
        return [poly]
    span = raw_span % 1.0
    if span <= 1e-6:
        return []
    start = (start + offset) % 1.0
    end = start + span
    seg = poly[1:] - poly[:-1]
    lens = np.sqrt((seg * seg).sum(axis=1))
    total = float(lens.sum())
    if total <= 1e-6:
        return []
    cumulative = np.concatenate(([0.0], np.cumsum(lens)))

    def extract(lo: float, hi: float) -> np.ndarray | None:
        lo *= total
        hi *= total
        points = []
        for idx, seg_len in enumerate(lens):
            if seg_len <= 1e-9:
                continue
            a, b = cumulative[idx], cumulative[idx + 1]
            left, right = max(lo, a), min(hi, b)
            if left >= right - 1e-9:
                continue
            p0 = poly[idx] + seg[idx] * ((left - a) / seg_len)
            p1 = poly[idx] + seg[idx] * ((right - a) / seg_len)
            if not points or np.linalg.norm(points[-1] - p0) > 1e-6:
                points.append(p0)
            points.append(p1)
        return np.asarray(points) if len(points) >= 2 else None

    ranges = [(start, min(end, 1.0))]
    if end > 1.0:
        ranges.append((0.0, end - 1.0))
    return [
        part for lo, hi in ranges if hi > lo
        if (part := extract(lo, hi)) is not None
    ]


def _rasterize_winding_unclipped(polys: list[np.ndarray], rule: int = 1, ss: int = 1):
    if not polys:
        return None
    all_p = np.vstack(polys)
    xmin = int(math.floor(all_p[:, 0].min()))
    xmax = int(math.ceil(all_p[:, 0].max()))
    ymin = int(math.floor(all_p[:, 1].min()))
    ymax = int(math.ceil(all_p[:, 1].max()))
    if xmin >= xmax or ymin >= ymax:
        return None
    p0s, p1s = [], []
    for poly in polys:
        if len(poly) >= 2:
            p0s.append(poly[:-1])
            p1s.append(poly[1:])
    if not p0s:
        return None
    p0 = np.vstack(p0s)
    p1 = np.vstack(p1s)
    dy = p1[:, 1] - p0[:, 1]
    keep = np.abs(dy) > 1e-6
    if not np.any(keep):
        return None
    x0, y0 = p0[keep, 0], p0[keep, 1]
    x1, y1 = p1[keep, 0], p1[keep, 1]
    inv_slope = (x1 - x0) / (y1 - y0)

    bw = xmax - xmin
    bh = ymax - ymin
    sh = bh * ss
    sw = bw * ss
    ys = ymin + (np.arange(sh, dtype=np.float64) + 0.5) / ss
    down = (y0[None, :] <= ys[:, None]) & (ys[:, None] < y1[None, :])
    up = (y1[None, :] <= ys[:, None]) & (ys[:, None] < y0[None, :])
    rows, edges = np.nonzero(down | up)
    if len(rows) == 0:
        return None
    x_int = x0[edges] + (ys[rows] - y0[edges]) * inv_slope[edges]
    cols = np.clip(np.round((x_int - xmin) * ss).astype(np.int32), 0, sw)
    signs = np.where(down[rows, edges], 1, -1).astype(np.int16)
    diff = np.zeros((sh, sw + 1), dtype=np.int16)
    np.add.at(diff, (rows, cols), signs)
    winding = np.cumsum(diff[:, :-1], axis=1)
    mask = (winding != 0) if rule == 1 else ((winding & 1) != 0)
    if ss > 1:
        cov = mask.reshape(bh, ss, bw, ss).mean(axis=(1, 3)).astype(np.float32)
        if ss == 2:
            cov = np.where(cov < 0.25, np.float32(0.0), np.where(cov < 0.70, np.float32(0.5), np.float32(1.0)))
        return xmin, xmax, ymin, ymax, cov
    return xmin, xmax, ymin, ymax, mask.astype(np.float32)


def _rasterize_stroke_unclipped(polys: list[np.ndarray], width: float, ss: int = 1):
    if not polys or width <= 0:
        return None
    all_p = np.vstack(polys)
    r = width * 0.5
    xmin = int(math.floor(all_p[:, 0].min() - r - 1))
    xmax = int(math.ceil(all_p[:, 0].max() + r + 1))
    ymin = int(math.floor(all_p[:, 1].min() - r - 1))
    ymax = int(math.ceil(all_p[:, 1].max() + r + 1))
    if xmin >= xmax or ymin >= ymax:
        return None
    bw, bh = xmax - xmin, ymax - ymin
    segment_count = sum(max(0, len(poly) - 1) for poly in polys)
    if bw * bh >= 200000 or segment_count >= 192:
        # The exact NumPy distance field below allocates a
        # (height, width, segment-chunk) temporary. Large animated outlines
        # can therefore take seconds per stroke. Pillow's C rasterizer is
        # bounded by the local mask size and provides equivalent round joins
        # at the existing 2x supersampled resolution.
        mask_img = Image.new("L", (bw, bh), 0)
        draw = ImageDraw.Draw(mask_img)
        line_width = max(1, int(round(width)))
        radius = line_width * 0.5
        for poly in polys:
            if len(poly) < 2:
                continue
            points = [
                (float(p[0] - xmin), float(p[1] - ymin))
                for p in poly
            ]
            draw.line(points, fill=255, width=line_width, joint="curve")
            if np.linalg.norm(poly[0] - poly[-1]) > 1e-6:
                for px, py in (points[0], points[-1]):
                    draw.ellipse(
                        (px - radius, py - radius, px + radius, py + radius),
                        fill=255,
                    )
        cov = np.asarray(mask_img, dtype=np.float32) / 255.0
        return xmin, xmax, ymin, ymax, cov
    p0s, p1s = [], []
    for poly in polys:
        if len(poly) >= 2:
            p0s.append(poly[:-1])
            p1s.append(poly[1:])
    if not p0s:
        return None
    p0 = np.vstack(p0s)
    p1 = np.vstack(p1s)
    seg_v = p1 - p0
    seg_l2 = (seg_v ** 2).sum(axis=1)
    keep = seg_l2 > 1e-6
    if not np.any(keep):
        return None
    p0, seg_v, seg_l2 = (
        p0[keep].astype(np.float32),
        seg_v[keep].astype(np.float32),
        seg_l2[keep].astype(np.float32),
    )
    yy, xx = np.mgrid[ymin:ymax, xmin:xmax]
    px = (xx.astype(np.float32) + 0.5)[..., None]
    py = (yy.astype(np.float32) + 0.5)[..., None]
    d2_min = np.full((ymax - ymin, xmax - xmin), 1e12, dtype=np.float32)
    step = 32
    for s_idx in range(0, len(p0), step):
        p0_c = p0[s_idx:s_idx + step]
        sv_c = seg_v[s_idx:s_idx + step]
        sl_c = seg_l2[s_idx:s_idx + step]
        wx = px - p0_c[:, 0]
        wy = py - p0_c[:, 1]
        t = np.clip((wx * sv_c[:, 0] + wy * sv_c[:, 1]) / sl_c, 0.0, 1.0)
        dx = wx - t * sv_c[:, 0]
        dy = wy - t * sv_c[:, 1]
        d2_min = np.minimum(d2_min, (dx * dx + dy * dy).min(axis=-1))
    d = np.sqrt(d2_min)
    if ss > 1:
        cov = np.clip(r + 0.5 - d, 0.0, 1.0).astype(np.float32)
        if ss == 2:
            cov = np.where(cov < 0.25, np.float32(0.0), np.where(cov < 0.70, np.float32(0.5), np.float32(1.0)))
    else:
        cov = (d <= r).astype(np.float32)
    return xmin, xmax, ymin, ymax, cov


def _eval_linear_gradient(gf_item: dict, frame: float, M: np.ndarray,
                          xmin: int, xmax: int, ymin: int, ymax: int,
                          align_4px: bool = True) -> np.ndarray:
    s = _eval_kf(gf_item.get("s", {"a": 0, "k": [0, 0]}), frame)
    e = _eval_kf(gf_item.get("e", {"a": 0, "k": [1, 0]}), frame)
    pts = np.array([[float(s[0]), float(s[1])], [float(e[0]), float(e[1])]], dtype=np.float64) @ M[:2, :2].T + M[:2, 2]
    sx, sy = pts[0]
    ex, ey = pts[1]
    dx, dy = ex - sx, ey - sy
    l2 = dx * dx + dy * dy
    g_data = gf_item.get("g", {})
    n_stops = int(g_data.get("p", 2))
    k = _eval_kf(g_data.get("k", {"a": 0, "k": []}), frame)
    offs = np.array([k[i * 4] for i in range(n_stops)], dtype=np.float64)
    rs = np.array([round(k[i * 4 + 1] * 255.0) for i in range(n_stops)], dtype=np.float64)
    gs = np.array([round(k[i * 4 + 2] * 255.0) for i in range(n_stops)], dtype=np.float64)
    bs = np.array([round(k[i * 4 + 3] * 255.0) for i in range(n_stops)], dtype=np.float64)
    t_lut = np.linspace(0.0, 1.0, 1024)
    lut = np.empty((1024, 3), dtype=np.int32)
    lut[:, 0] = np.round(np.interp(t_lut, offs, rs)).astype(np.int32)
    lut[:, 1] = np.round(np.interp(t_lut, offs, gs)).astype(np.int32)
    lut[:, 2] = np.round(np.interp(t_lut, offs, bs)).astype(np.int32)
    gtype = int(gf_item.get("t", 1))
    if gtype == 1 and abs(dx) <= 1e-2 * abs(dy) and l2 > 1e-6:
        ys = np.arange(ymin, ymax, dtype=np.float64) + 0.5
        t = np.clip((ys - sy) * dy / l2, 0.0, 1.0)
        idx = (t * 1023.0 + 0.5).astype(np.int32)
        return lut[idx][:, None, :]
    yy, xx = np.mgrid[ymin:ymax, xmin:xmax]
    if l2 <= 1e-6:
        t = np.zeros_like(xx, dtype=np.float64)
    elif gtype == 2:
        t = np.clip(np.sqrt(((xx + 0.5 - sx) ** 2 + (yy + 0.5 - sy) ** 2) / l2), 0.0, 1.0)
    else:
        t = np.clip(((xx + 0.5 - sx) * dx + (yy + 0.5 - sy) * dy) / l2, 0.0, 1.0)
    idx = (t * 1023.0 + 0.5).astype(np.int32)
    return lut[idx]


def _is_items_static(items: list) -> bool:
    for it in items:
        ty = it.get("ty")
        if ty == "gr":
            if not _is_items_static(it.get("it", [])):
                return False
        elif ty == "tr":
            for k in ("a", "p", "s", "r", "o"):
                if isinstance(it.get(k), dict) and it[k].get("a", 0) == 1:
                    return False
        elif ty == "sh":
            if it.get("ks", {}).get("a", 0) == 1:
                return False
        elif ty in ("rc", "el"):
            for k in ("p", "s", "r"):
                if isinstance(it.get(k), dict) and it[k].get("a", 0) == 1:
                    return False
        elif ty in ("fl", "st", "gf"):
            for k in ("c", "o", "w", "s", "e"):
                if isinstance(it.get(k), dict) and it[k].get("a", 0) == 1:
                    return False
            if ty == "gf" and it.get("g", {}).get("k", {}).get("a", 0) == 1:
                return False
        elif ty == "tm":
            for k in ("s", "e", "o"):
                if isinstance(it.get(k), dict) and it[k].get("a", 0) == 1:
                    return False
    return True


def _collect_layer_primitives(items: list, frame: float, parent_M: np.ndarray,
                              parent_opa: float, ss: int = 1,
                              align_4px: bool = True,
                              inherited_trim: dict | None = None):
    tr = next((it for it in items if it.get("ty") == "tr"), None)
    if tr is not None:
        gM, gOpa = _make_matrix(tr, frame)
        M = parent_M @ gM
        opa = parent_opa * (gOpa / 100.0)
    else:
        M = parent_M
        opa = parent_opa
    if opa <= 1e-3:
        return []
    local_trim = next(
        (it for it in items if not it.get("hd") and it.get("ty") == "tm"),
        inherited_trim,
    )
    out = []
    for it in reversed(items):
        if not it.get("hd") and it.get("ty") == "gr":
            out.extend(_collect_layer_primitives(
                it.get("it", []), frame, M, opa, ss, align_4px, local_trim
            ))
    polys = []
    trim_applied = False

    def apply_trim(trim: dict) -> None:
        nonlocal polys, trim_applied
        s = float(_scalar(_eval_kf(trim.get("s", {"a": 0, "k": 0}), frame) or 0.0)) / 100.0
        e_val = _eval_kf(trim.get("e", {"a": 0, "k": 100}), frame)
        e = float(_scalar(e_val if e_val is not None else 100.0)) / 100.0
        o = float(_scalar(_eval_kf(trim.get("o", {"a": 0, "k": 0}), frame) or 0.0)) / 360.0
        polys = [
            part for poly in polys for part in _trim_polyline(poly, s, e, o)
        ]
        trim_applied = True

    for it in items:
        if it.get("hd"):
            continue
        ty = it.get("ty")
        if ty == "sh":
            sh_d = _eval_kf(it.get("ks"), frame)
            if sh_d:
                polys.append(_flatten_sh(sh_d, M))
        elif ty == "rc":
            polys.append(_flatten_rc(it, frame, M))
        elif ty == "el":
            polys.append(_flatten_el(it, frame, M))
        elif ty == "tm" and polys:
            apply_trim(it)
        elif ty in ("fl", "gf") and polys:
            if local_trim is not None and not trim_applied:
                apply_trim(local_trim)
                if not polys:
                    continue
            f_opa = float(_scalar(_eval_kf(it.get("o", {"a": 0, "k": 100}), frame) or 100.0)) / 100.0 * opa
            if f_opa <= 1e-3:
                continue
            rule = int(it.get("r", 1))
            res = _rasterize_winding_unclipped(polys, rule=rule, ss=ss)
            if res is None:
                continue
            xmin, xmax, ymin, ymax, cov = res
            alpha_i32 = np.round(cov * (f_opa * 256.0)).astype(np.int32)
            all_solid = bool(np.all(alpha_i32 == 256))
            mask_bool = (alpha_i32 >= 128) if ss == 1 else None
            if ty == "fl":
                c = _eval_kf(it.get("c", {"a": 0, "k": [1, 1, 1]}), frame)
                src_rgb = np.array([round(c[0] * 255.0), round(c[1] * 255.0), round(c[2] * 255.0)], dtype=np.int32)
            else:
                src_rgb = _eval_linear_gradient(it, frame, M, xmin, xmax, ymin, ymax, align_4px=align_4px)
            out.append((xmin, xmax, ymin, ymax, src_rgb, alpha_i32, mask_bool, all_solid))
        elif ty == "st" and polys:
            if local_trim is not None and not trim_applied:
                apply_trim(local_trim)
                if not polys:
                    continue
            s_opa = float(_scalar(_eval_kf(it.get("o", {"a": 0, "k": 100}), frame) or 100.0)) / 100.0 * opa
            if s_opa <= 1e-3:
                continue
            sw = float(_scalar(_eval_kf(it.get("w", {"a": 0, "k": 1}), frame) or 1.0))
            scale = math.hypot(M[0, 0], M[1, 0])
            res = _rasterize_stroke_unclipped(polys, sw * scale, ss=ss)
            if res is None:
                continue
            xmin, xmax, ymin, ymax, cov = res
            alpha_i32 = np.round(cov * (s_opa * 256.0)).astype(np.int32)
            all_solid = bool(np.all(alpha_i32 == 256))
            mask_bool = (alpha_i32 >= 128) if ss == 1 else None
            c = _eval_kf(it.get("c", {"a": 0, "k": [1, 1, 1]}), frame)
            src_rgb = np.array([round(c[0] * 255.0), round(c[1] * 255.0), round(c[2] * 255.0)], dtype=np.int32)
            out.append((xmin, xmax, ymin, ymax, src_rgb, alpha_i32, mask_bool, all_solid))
    return out


_U8 = np.arange(256, dtype=np.uint32)
_R5_NEAREST = (((_U8 * 62 + 255) // 510) << 11).astype(np.uint16)
_G6_NEAREST = (((_U8 * 126 + 255) // 510) << 5).astype(np.uint16)
_B5_NEAREST = ((_U8 * 62 + 255) // 510).astype(np.uint16)
_DITHER_LUTS = tuple(
    (
        (((_U8 * (31 * 8) + bias * 255) // (255 * 8)) << 11).astype(np.uint16),
        (((_U8 * (63 * 8) + bias * 255) // (255 * 8)) << 5).astype(np.uint16),
        ((_U8 * (31 * 8) + bias * 255) // (255 * 8)).astype(np.uint16),
    )
    for bias in (3, 5)
)
_BAYER4_RANK = np.array([
    [0, 8, 2, 10],
    [12, 4, 14, 6],
    [3, 11, 1, 9],
    [15, 7, 13, 5],
], dtype=np.float32)
_BAYER4 = (_BAYER4_RANK + 0.5) / 16.0
_BAYER4_RB = 0.5 + (_BAYER4 - 0.5) * 0.20
_FULL_BAYER4_LUTS = tuple(
    (
        np.floor(_U8 * (31.0 / 255.0) + bias).clip(0, 31).astype(np.uint16) << 11,
        np.floor(_U8 * (63.0 / 255.0) + bias).clip(0, 63).astype(np.uint16) << 5,
        np.floor(_U8 * (31.0 / 255.0) + bias).clip(0, 31).astype(np.uint16),
    )
    for bias in _BAYER4.reshape(-1)
)
_PERCEPTUAL_BAYER4_LUTS = tuple(
    (
        np.floor(_U8 * (31.0 / 255.0) + bias_rb).clip(0, 31).astype(np.uint16) << 11,
        np.floor(_U8 * (63.0 / 255.0) + bias_g).clip(0, 63).astype(np.uint16) << 5,
        np.floor(_U8 * (31.0 / 255.0) + bias_rb).clip(0, 31).astype(np.uint16),
    )
    for bias_g, bias_rb in zip(_BAYER4.reshape(-1), _BAYER4_RB.reshape(-1))
)


def _rgb888_to_565_nearest(rgb888: np.ndarray) -> np.ndarray:
    return (
        _R5_NEAREST[rgb888[..., 0]]
        | _G6_NEAREST[rgb888[..., 1]]
        | _B5_NEAREST[rgb888[..., 2]]
    )


def _rgb888_to_565_perceptual_bayer_bg(rgb888: np.ndarray) -> np.ndarray:
    """Channel-adaptive Bayer4: smooth visible ramps, weaken minor chroma grain."""
    packed = _rgb888_to_565_nearest(rgb888)
    bg_code = packed[..., 2]
    row_has_bg = (bg_code == packed[..., -3]) & (bg_code != 0)
    is_bg = row_has_bg[..., None] & (packed == bg_code[..., None])
    bg = rgb888[..., 2, :]
    h, w = rgb888.shape[-3:-1]
    # A channel needs full dither only when it contributes materially to this
    # frame's vertical luminance range.  Green-only scenes therefore avoid
    # red/blue grain, while amber scenes correctly smooth both red and green.
    channel_range = np.ptp(bg.astype(np.int16), axis=-2).astype(np.float32)
    weighted_range = channel_range * np.array([0.2126, 0.7152, 0.0722], np.float32)
    if float(weighted_range.max()) < 2.0:
        return packed
    full_strength = weighted_range >= max(1.0, float(weighted_range.max()) * 0.20)
    for y_phase in range(4):
        for x_phase in range(4):
            idx = y_phase * 4 + x_phase
            weak_luts = _PERCEPTUAL_BAYER4_LUTS[idx]
            full_luts = _FULL_BAYER4_LUTS[idx]
            r_lut = full_luts[0] if full_strength[0] else weak_luts[0]
            g_lut = full_luts[1] if full_strength[1] else weak_luts[1]
            b_lut = full_luts[2] if full_strength[2] else weak_luts[2]
            dithered = r_lut[bg[..., 0]] | g_lut[bg[..., 1]] | b_lut[bg[..., 2]]
            dst = packed[..., y_phase:h:4, x_phase:w:4]
            np.copyto(
                dst, dithered[..., y_phase:h:4, None],
                where=is_bg[..., y_phase:h:4, x_phase:w:4],
            )
    return packed


def _hybrid_native_supersampled_565(native_rgb: np.ndarray,
                                     supersampled_rgb: np.ndarray) -> np.ndarray:
    """Use perceptually dithered native tiles and supersampled edge tiles."""
    if native_rgb.shape != supersampled_rgb.shape:
        raise ValueError("native and supersampled renders must have equal shape")
    n, h, w, _ = native_rgb.shape
    hp = (h + 3) & ~3
    wp = (w + 3) & ~3
    out = np.empty((n, h, w), dtype=np.uint16)
    for f in range(n):
        native = native_rgb[f]
        sharp = supersampled_rgb[f]
        sharp565 = _rgb888_to_565_nearest(sharp)
        native565 = _rgb888_to_565_nearest(native)
        bg_col = native[:, 2, :].astype(np.int16)
        weighted_range = np.ptp(bg_col, axis=0).astype(np.float32)
        weighted_range *= np.array([0.2126, 0.7152, 0.0722], np.float32)
        row_uniform = (
            (native565[:, 2] == native565[:, -3])
            & (native565[:, 2] != 0)
        )
        if float(weighted_range.max()) < 2.0 or row_uniform.mean() < 0.5:
            out[f] = sharp565
            continue
        base565 = _rgb888_to_565_perceptual_bayer_bg(native)

        s16 = sharp.astype(np.int16)
        edge = np.zeros((h, w), dtype=np.bool_)
        dx = np.abs(s16[:, 1:] - s16[:, :-1]).max(axis=-1) >= 12
        dy = np.abs(s16[1:] - s16[:-1]).max(axis=-1) >= 12
        edge[:, 1:] |= dx
        edge[:, :-1] |= dx
        edge[1:] |= dy
        edge[:-1] |= dy
        edge |= np.abs(
            s16 - native.astype(np.int16)
        ).max(axis=-1) >= 6

        padded = np.zeros((hp, wp), dtype=np.bool_)
        padded[:h, :w] = edge
        tiles = padded.reshape(hp // 4, 4, wp // 4, 4).any(axis=(1, 3))
        # One-tile halo keeps antialiasing from being cut at tile boundaries.
        halo = np.pad(tiles, 1)
        expanded = np.zeros_like(tiles)
        for oy in range(3):
            for ox in range(3):
                expanded |= halo[oy:oy + tiles.shape[0], ox:ox + tiles.shape[1]]
        use_sharp = np.repeat(np.repeat(expanded, 4, axis=0), 4, axis=1)[:h, :w]
        out[f] = np.where(use_sharp, sharp565, base565)
    return out


def _rgb888_to_565_bayer_bg(rgb888: np.ndarray, dither_bg: bool = True) -> np.ndarray:
    """Convert RGB888 to RGB565, using a weak fixed 2x2 ordered dither only on
    full-width gradients.

    The old 4x4 Bayer pattern hid contours well but nearly doubled animated
    gradient files.  A small +/-1/8-LSB checker avoids both horizontal contour
    bands and the vertical stripes produced by a 2x1 pattern.  It remains
    exactly repeatable inside the 4x4 codec grid and changes substantially
    fewer pixels than Bayer4.  Process long clips in chunks so the dither masks
    do not add another full-clip allocation.
    """
    squeeze = rgb888.ndim == 3
    frames = rgb888[None, ...] if squeeze else rgb888
    n = frames.shape[0]
    out = np.empty(frames.shape[:3], dtype=np.uint16)
    for start in range(0, n, 32):
        src = frames[start:start + 32]
        packed = (
            _R5_NEAREST[src[..., 0]]
            | _G6_NEAREST[src[..., 1]]
            | _B5_NEAREST[src[..., 2]]
        )
        if dither_bg:
            bg_code = packed[:, :, 2]
            row_has_bg = (bg_code == packed[:, :, -3]) & (bg_code != 0)
            is_bg = row_has_bg[:, :, None] & (packed == bg_code[:, :, None])
            bg = src[:, :, 2, :]
            # The two LUT sets are fixed +/-1/8-LSB rounding biases.
            for phase, (r_lut, g_lut, b_lut) in enumerate(_DITHER_LUTS):
                dithered = r_lut[bg[..., 0]] | g_lut[bg[..., 1]] | b_lut[bg[..., 2]]
                for y_parity in (0, 1):
                    x_parity = phase ^ y_parity
                    dst = packed[:, y_parity::2, x_parity::2]
                    np.copyto(
                        dst, dithered[:, y_parity::2, None],
                        where=is_bg[:, y_parity::2, x_parity::2],
                    )
        out[start:start + len(src)] = packed
    return out[0] if squeeze else out


def _blit_primitive_i32(canvas_rgb: np.ndarray, W: int, H: int,
                        xmin: int, xmax: int, ymin: int, ymax: int,
                        src_rgb: np.ndarray, alpha_i32: np.ndarray,
                        mask_bool: np.ndarray | None, all_solid: bool,
                        dx: int = 0, dy: int = 0, opa_scale_256: int = 256,
                        blend_mode: int = 0, matte_mask: tuple | None = None,
                        align_4px: bool = False):
    if opa_scale_256 <= 0:
        return
    x0 = xmin + dx
    x1 = xmax + dx
    y0 = ymin + dy
    y1 = ymax + dy
    cx0 = max(0, x0)
    cx1 = min(W, x1)
    cy0 = max(0, y0)
    cy1 = min(H, y1)
    if cx0 >= cx1 or cy0 >= cy1:
        return
    sx0 = cx0 - x0
    sx1 = sx0 + (cx1 - cx0)
    sy0 = cy0 - y0
    sy1 = sy0 + (cy1 - cy0)

    if matte_mask is not None:
        mx0, mx1, my0, my1, m_cov = matte_mask
        ix0 = max(cx0, mx0)
        ix1 = min(cx1, mx1)
        iy0 = max(cy0, my0)
        iy1 = min(cy1, my1)
        if ix0 >= ix1 or iy0 >= iy1:
            return
        a_slice = alpha_i32[sy0 + (iy0 - cy0):sy0 + (iy1 - cy0), sx0 + (ix0 - cx0):sx0 + (ix1 - cx0)]
        if opa_scale_256 < 256:
            a_slice = (a_slice * opa_scale_256) >> 8
        a_sub = (a_slice * m_cov[iy0 - my0:iy1 - my0, ix0 - mx0:ix1 - mx0]) >> 8
        if src_rgb.ndim == 3:
            if src_rgb.shape[1] == 1:
                s_sub = src_rgb[sy0 + (iy0 - cy0):sy0 + (iy1 - cy0)]
            else:
                s_sub = src_rgb[sy0 + (iy0 - cy0):sy0 + (iy1 - cy0), sx0 + (ix0 - cx0):sx0 + (ix1 - cx0)]
        else:
            s_sub = src_rgb
        dst = canvas_rgb[iy0:iy1, ix0:ix1]
        a3 = a_sub[..., None]
        if blend_mode == 2:
            scr = s_sub + dst - ((s_sub * dst + 255) >> 8)
            canvas_rgb[iy0:iy1, ix0:ix1] = (dst * (256 - a3) + scr * a3) >> 8
        else:
            canvas_rgb[iy0:iy1, ix0:ix1] = (dst * (256 - a3) + s_sub * a3) >> 8
        return

    if src_rgb.ndim == 3:
        if src_rgb.shape[1] == 1:
            if align_4px and (cy1 - cy0) >= 64:
                cy = np.arange(cy0, cy1, dtype=np.int32)
                cy_al = np.clip(((cy >> 2) << 2) + 1, cy0, cy1 - 1) - cy0
                s_slice = src_rgb[sy0 + cy_al]
            else:
                s_slice = src_rgb[sy0:sy1]
        else:
            s_slice = src_rgb[sy0:sy1, sx0:sx1]
    else:
        s_slice = src_rgb
    dst = canvas_rgb[cy0:cy1, cx0:cx1]
    if blend_mode == 0 and opa_scale_256 >= 256:
        if all_solid:
            canvas_rgb[cy0:cy1, cx0:cx1] = s_slice
            return
        if mask_bool is not None:
            m_slice = mask_bool[sy0:sy1, sx0:sx1]
            if s_slice.ndim == 3:
                dst[m_slice] = np.broadcast_to(s_slice, dst.shape)[m_slice]
            else:
                dst[m_slice] = s_slice
            return

    a_slice = alpha_i32[sy0:sy1, sx0:sx1]
    if opa_scale_256 < 256:
        a_slice = (a_slice * opa_scale_256) >> 8
    a3 = a_slice[..., None]
    if blend_mode == 2:
        scr = s_slice + dst - ((s_slice * dst + 255) >> 8)
        canvas_rgb[cy0:cy1, cx0:cx1] = (dst * (256 - a3) + scr * a3) >> 8
    else:
        canvas_rgb[cy0:cy1, cx0:cx1] = (dst * (256 - a3) + s_slice * a3) >> 8


def render_lottie_pure_python(doc: dict, step: int = 1, aa_mode: int = 2,
                              align_4px: bool = False,
                              dither_bg: bool = True,
                              ss2x: bool = True,
                              return_rgb: bool = False) -> np.ndarray:
    W, H = int(doc["w"]), int(doc["h"])
    ip = float(doc.get("ip", 0.0))
    op = float(doc.get("op", 0.0))
    nf = max(1, int(round(op - ip)))
    use_ss2x = bool(ss2x and int(aa_mode) == 2)
    if use_ss2x and dither_bg and not align_4px and not return_rgb:
        native = render_lottie_pure_python(
            doc, step=step, aa_mode=aa_mode, align_4px=False,
            dither_bg=False, ss2x=False, return_rgb=True,
        )
        sharp = render_lottie_pure_python(
            doc, step=step, aa_mode=aa_mode, align_4px=False,
            dither_bg=False, ss2x=True, return_rgb=True,
        )
        return _hybrid_native_supersampled_565(native, sharp)
    RW = W * 2 if use_ss2x else W
    RH = H * 2 if use_ss2x else H
    root_M = np.diag([2.0, 2.0, 1.0]) if use_ss2x else np.eye(3, dtype=np.float64)
    ss = 2 if int(aa_mode) == 2 else (4 if int(aa_mode) == 0 else 1)
    assets_map = {a["id"]: a for a in doc.get("assets", []) if "id" in a}
    prim_cache: dict = {}
    static_flags: dict = {}
    frame_cache: dict = {}

    def check_layer_cacheable(layer: dict) -> str:
        lid = id(layer)
        if lid in static_flags:
            return static_flags[lid]
        if layer.get("ty") != 4 or not _is_items_static(layer.get("shapes", [])):
            static_flags[lid] = "none"
            return "none"
        ks = layer.get("ks", {})
        r_anim = isinstance(ks.get("r"), dict) and ks["r"].get("a", 0) == 1
        a_anim = isinstance(ks.get("a"), dict) and ks["a"].get("a", 0) == 1
        s_anim = isinstance(ks.get("s"), dict) and ks["s"].get("a", 0) == 1
        if r_anim or a_anim:
            static_flags[lid] = "none"
        elif not s_anim:
            static_flags[lid] = "trans_only"
        else:
            static_flags[lid] = "scale_trans"
        return static_flags[lid]

    def get_layer_prims(layer: dict, local_f: float, parent_M: np.ndarray):
        mode = check_layer_cacheable(layer)
        ks = layer.get("ks", {})
        lM, lOpa = _make_matrix(ks, local_f)
        if lOpa <= 1e-3:
            return [], 0, 0, 0.0
        total_M = parent_M @ lM
        is_parent_trans = (
            abs(parent_M[0, 1]) < 1e-5 and abs(parent_M[1, 0]) < 1e-5 and
            abs(parent_M[0, 2]) < 1e-5 and abs(parent_M[1, 2]) < 1e-5
        )
        if is_parent_trans and mode in ("trans_only", "scale_trans"):
            sx_q = round(total_M[0, 0], 2)
            sy_q = round(total_M[1, 1], 2)
            key = (id(layer), sx_q, sy_q)
            if key not in prim_cache:
                base_M = np.array([
                    [total_M[0, 0], total_M[0, 1], 0.0],
                    [total_M[1, 0], total_M[1, 1], 0.0],
                    [0.0, 0.0, 1.0],
                ], dtype=np.float64)
                prim_cache[key] = _collect_layer_primitives(
                    layer.get("shapes", []), 0.0, base_M, 1.0, ss=ss,
                    align_4px=(align_4px and not use_ss2x),
                )
            dx = int(round(total_M[0, 2]))
            dy = int(round(total_M[1, 2]))
            return prim_cache[key], dx, dy, lOpa / 100.0
        prims = _collect_layer_primitives(
            layer.get("shapes", []), local_f, total_M, 1.0, ss=ss,
            align_4px=(align_4px and not use_ss2x),
        )
        return prims, 0, 0, lOpa / 100.0

    def resolve_parent_M(layer: dict, ind_map: dict, comp_f: float,
                         base_parent_M: np.ndarray) -> np.ndarray:
        chain = []
        p_ind = layer.get("parent")
        visited = set()
        while p_ind is not None and p_ind in ind_map and p_ind not in visited:
            visited.add(p_ind)
            p_layer = ind_map[p_ind]
            # Transform keyframe timestamps are in the containing
            # composition's timeline.  `st`/`sr` remap precomposition
            # contents, not the layer's own transform.
            pM, _ = _make_matrix(p_layer.get("ks", {}), comp_f)
            chain.append(pM)
            p_ind = p_layer.get("parent")
        M = base_parent_M
        for pM in reversed(chain):
            M = M @ pM
        return M

    def _val_sig(v) -> tuple:
        if v is None:
            return ()
        if isinstance(v, (int, float, np.floating)):
            return (round(float(v), 2),)
        if isinstance(v, dict):
            if "v" in v:
                pts = []
                for arr_k in ("v", "i", "o"):
                    arr = v.get(arr_k) or []
                    pts.append(tuple((round(float(p[0]), 1), round(float(p[1]), 1)) for p in arr))
                return (bool(v.get("c", False)), *pts)
            return tuple((k, _val_sig(val)) for k, val in sorted(v.items()))
        if isinstance(v, (list, tuple, np.ndarray)):
            return tuple(_val_sig(x) for x in v)
        return (str(v),)

    def _items_sig(items: list, f: float) -> tuple:
        acc = []
        for it in items:
            if it.get("hd"):
                continue
            ty = it.get("ty")
            if ty == "gr":
                acc.append(("gr", _items_sig(it.get("it", []), f)))
            elif ty == "tr":
                gM, gOpa = _make_matrix(it, f)
                acc.append((
                    "tr",
                    round(float(gM[0, 0]), 3), round(float(gM[0, 1]), 3),
                    round(float(gM[1, 0]), 3), round(float(gM[1, 1]), 3),
                    round(float(gM[0, 2]), 2), round(float(gM[1, 2]), 2),
                    int(round(gOpa * 2.56)),
                ))
            elif ty == "sh":
                acc.append(("sh", _val_sig(_eval_kf(it.get("ks"), f))))
            elif ty in ("rc", "el"):
                acc.append((
                    ty,
                    _val_sig(_eval_kf(it.get("p"), f)),
                    _val_sig(_eval_kf(it.get("s"), f)),
                    _val_sig(_eval_kf(it.get("r"), f)),
                ))
            elif ty == "tm":
                acc.append((
                    "tm",
                    _val_sig(_eval_kf(it.get("s"), f)),
                    _val_sig(_eval_kf(it.get("e"), f)),
                    _val_sig(_eval_kf(it.get("o"), f)),
                ))
            elif ty in ("fl", "st", "gf", "gs"):
                g_prop = it.get("g", {}).get("k") if ty in ("gf", "gs") else None
                acc.append((
                    ty,
                    _val_sig(_eval_kf(it.get("c"), f)),
                    _val_sig(_eval_kf(it.get("o"), f)),
                    _val_sig(_eval_kf(it.get("w"), f)),
                    _val_sig(_eval_kf(it.get("s"), f)),
                    _val_sig(_eval_kf(it.get("e"), f)),
                    _val_sig(_eval_kf(g_prop, f)) if g_prop is not None else (),
                ))
        return tuple(acc)

    def _masks_sig(masks: list, f: float) -> tuple:
        if not masks:
            return ()
        acc = []
        for m in masks:
            if m.get("mode") == "n":
                continue
            acc.append((
                m.get("mode", "a"),
                bool(m.get("inv", False)),
                _val_sig(_eval_kf(m.get("pt"), f)),
                _val_sig(_eval_kf(m.get("o"), f)),
                _val_sig(_eval_kf(m.get("x"), f)),
            ))
        return tuple(acc)

    def compute_sig(layers: list, comp_f: float) -> tuple:
        ind_map = {l["ind"]: l for l in layers if "ind" in l}
        sig = []
        for layer in layers:
            if layer.get("hd"):
                continue
            lip = float(layer.get("ip", 0.0))
            lop = float(layer.get("op", 999999.0))
            if comp_f < lip or comp_f >= lop:
                continue
            st = float(layer.get("st", 0.0))
            sr = float(layer.get("sr", 1.0) or 1.0)
            lf = (comp_f - st) / sr
            lM, lOpa = _make_matrix(layer.get("ks", {}), comp_f)
            if layer.get("parent") is not None:
                lM = resolve_parent_M(layer, ind_map, comp_f, root_M) @ lM
            else:
                lM = root_M @ lM
            op_i = int(round(lOpa * 2.56))
            if op_i <= 0:
                continue
            m_sig = (
                int(round(lM[0, 2])), int(round(lM[1, 2])),
                round(float(lM[0, 0]), 3), round(float(lM[0, 1]), 3),
                round(float(lM[1, 0]), 3), round(float(lM[1, 1]), 3),
            )
            mode = check_layer_cacheable(layer)
            if layer.get("ty") == 4 and mode != "none" and layer.get("parent") is None:
                sig.append((id(layer), op_i, m_sig))
            elif layer.get("ty") == 0:
                asset = assets_map.get(layer.get("refId"))
                sub_sig = compute_sig(asset.get("layers", []), lf) if asset else ()
                sig.append((
                    id(layer), op_i, m_sig,
                    _masks_sig(layer.get("masksProperties") or [], comp_f),
                    sub_sig,
                ))
            else:
                sig.append((
                    id(layer), op_i, m_sig,
                    _items_sig(layer.get("shapes", []), comp_f),
                    _masks_sig(layer.get("masksProperties") or [], comp_f),
                ))
        return tuple(sig)

    def render_layers_list(layers: list, comp_f: float, parent_M: np.ndarray,
                           parent_opa: float, canvas_rgb: np.ndarray):
        ind_map = {l["ind"]: l for l in layers if "ind" in l}
        n_l = len(layers)
        for idx in range(n_l - 1, -1, -1):
            layer = layers[idx]
            if layer.get("hd") or layer.get("td") == 1:
                continue
            lip = float(layer.get("ip", 0.0))
            lop = float(layer.get("op", 999999.0))
            if comp_f < lip or comp_f >= lop:
                continue
            st = float(layer.get("st", 0.0))
            sr = float(layer.get("sr", 1.0) or 1.0)
            local_f = (comp_f - st) / sr
            ty = layer.get("ty")
            bm = int(layer.get("bm", 0))
            eff_parent_M = resolve_parent_M(layer, ind_map, comp_f, parent_M)
            matte_mask = None
            if layer.get("tt") == 1 and idx - 1 >= 0:
                m_layer = layers[idx - 1]
                mlip = float(m_layer.get("ip", 0.0))
                mlop = float(m_layer.get("op", 999999.0))
                if mlip <= comp_f < mlop:
                    m_parent_M = resolve_parent_M(m_layer, ind_map, comp_f, parent_M)
                    m_prims, mdx, mdy, m_opa = get_layer_prims(
                        m_layer, comp_f, m_parent_M
                    )
                    if m_prims and m_opa > 1e-3:
                        px0, px1, py0, py1, _, p_a, _, _ = m_prims[0]
                        m_opa_256 = int(round(m_opa * 256.0))
                        m_cov = p_a if m_opa_256 >= 256 else ((p_a * m_opa_256) >> 8)
                        matte_mask = (px0 + mdx, px1 + mdx, py0 + mdy, py1 + mdy, m_cov)
                    else:
                        continue
                else:
                    continue

            if ty == 4:
                prims, dx, dy, l_opa = get_layer_prims(layer, comp_f, eff_parent_M)
                tot_opa_256 = int(round(parent_opa * l_opa * 256.0))
                if tot_opa_256 <= 0:
                    continue
                for xmin, xmax, ymin, ymax, src_rgb, alpha_i32, mask_bool, all_solid in prims:
                    _blit_primitive_i32(
                        canvas_rgb, RW, RH, xmin, xmax, ymin, ymax,
                        src_rgb, alpha_i32, mask_bool, all_solid,
                        dx=dx, dy=dy, opa_scale_256=tot_opa_256,
                        blend_mode=bm, matte_mask=matte_mask,
                        align_4px=(align_4px and not use_ss2x),
                    )
            elif ty == 1:
                lM, lOpa = _make_matrix(layer.get("ks", {}), comp_f)
                tot_opa_256 = int(round(parent_opa * (lOpa / 100.0) * 256.0))
                if tot_opa_256 <= 0:
                    continue
                sc = str(layer.get("sc", "#000000")).lstrip("#")
                if len(sc) == 6:
                    s_rgb = np.array([int(sc[0:2], 16), int(sc[2:4], 16), int(sc[4:6], 16)], dtype=np.int32)
                else:
                    s_rgb = np.zeros(3, dtype=np.int32)
                sw = float(layer.get("sw", W))
                sh = float(layer.get("sh", H))
                tot_M = eff_parent_M @ lM
                poly = np.array([[0.0, 0.0], [sw, 0.0], [sw, sh], [0.0, sh], [0.0, 0.0]], dtype=np.float64)
                poly = poly @ tot_M[:2, :2].T + tot_M[:2, 2]
                res = _rasterize_winding_unclipped([poly], rule=1, ss=ss)
                if res is not None:
                    xmin, xmax, ymin, ymax, cov = res
                    alpha_i32 = np.round(cov * 256.0).astype(np.int32)
                    masks = layer.get("masksProperties", [])
                    if masks:
                        combined = np.zeros_like(alpha_i32)
                        have_mask = False
                        # Additive masks form the base region; subtraction is
                        # applied to that union. This matches ThorVG/AE for
                        # stacks containing later additive masks.
                        ordered_masks = (
                            [m for m in masks if m.get("mode", "a") != "s"]
                            + [m for m in masks if m.get("mode", "a") == "s"]
                        )
                        for mask in ordered_masks:
                            mode = mask.get("mode", "a")
                            if mode == "n":
                                continue
                            path = _eval_kf(mask.get("pt", {}), comp_f)
                            if not path:
                                continue
                            mask_poly = _flatten_sh(path, tot_M)
                            mask_res = _rasterize_winding_unclipped(
                                [mask_poly], rule=1, ss=ss
                            )
                            mask_cov = np.zeros_like(alpha_i32)
                            if mask_res is not None:
                                mx0, mx1, my0, my1, mcov = mask_res
                                ix0, ix1 = max(xmin, mx0), min(xmax, mx1)
                                iy0, iy1 = max(ymin, my0), min(ymax, my1)
                                if ix0 < ix1 and iy0 < iy1:
                                    mask_cov[
                                        iy0 - ymin:iy1 - ymin,
                                        ix0 - xmin:ix1 - xmin,
                                    ] = np.round(
                                        mcov[
                                            iy0 - my0:iy1 - my0,
                                            ix0 - mx0:ix1 - mx0,
                                        ] * 256.0
                                    ).astype(np.int32)
                            mask_opa = _eval_kf(mask.get("o", {"a": 0, "k": 100}), comp_f)
                            mask_cov = (
                                mask_cov * int(round(float(_scalar(mask_opa)) * 2.56))
                            ) >> 8
                            if mask.get("inv"):
                                mask_cov = 256 - mask_cov
                            if mode == "s":
                                if not have_mask:
                                    combined.fill(256)
                                    have_mask = True
                                combined = (combined * (256 - mask_cov)) >> 8
                            elif mode == "i":
                                if not have_mask:
                                    combined[:] = mask_cov
                                    have_mask = True
                                else:
                                    combined = (combined * mask_cov) >> 8
                            else:
                                combined = np.maximum(combined, mask_cov)
                                have_mask = True
                        if have_mask:
                            alpha_i32 = (alpha_i32 * combined) >> 8
                    _blit_primitive_i32(
                        canvas_rgb, RW, RH, xmin, xmax, ymin, ymax,
                        s_rgb, alpha_i32, (alpha_i32 >= 128) if ss == 1 else None,
                        bool(np.all(alpha_i32 == 256)),
                        dx=0, dy=0, opa_scale_256=tot_opa_256,
                        blend_mode=bm, matte_mask=matte_mask,
                        align_4px=(align_4px and not use_ss2x),
                    )
            elif ty == 0:
                ref_id = layer.get("refId")
                asset = assets_map.get(ref_id)
                if not asset:
                    continue
                lM, lOpa = _make_matrix(layer.get("ks", {}), comp_f)
                tot_opa = parent_opa * (lOpa / 100.0)
                if tot_opa <= 1e-3:
                    continue
                render_layers_list(
                    asset.get("layers", []), local_f, eff_parent_M @ lM, tot_opa, canvas_rgb
                )

    rgb_frames = np.empty((nf, H, W, 3), dtype=np.uint8)
    canvas_rgb = np.zeros((RH, RW, 3), dtype=np.int32)
    root_layers = doc.get("layers", [])
    step = max(1, int(step))
    for f in range(nf):
        if f > 0 and f % step != 0:
            rgb_frames[f] = rgb_frames[f - 1]
            continue
        sig = compute_sig(root_layers, ip + f)
        if sig in frame_cache:
            rgb_frames[f] = frame_cache[sig]
            continue
        canvas_rgb.fill(0)
        render_layers_list(root_layers, ip + f, root_M, 1.0, canvas_rgb)
        if use_ss2x:
            r2 = np.clip(canvas_rgb, 0, 255).reshape(H, 2, W, 2, 3)
            frame_u8 = ((r2[:, 0, :, 0] + r2[:, 0, :, 1] + r2[:, 1, :, 0] + r2[:, 1, :, 1] + 2) >> 2).astype(np.uint8)
        else:
            frame_u8 = np.clip(canvas_rgb, 0, 255).astype(np.uint8)
        rgb_frames[f] = frame_u8
        frame_cache[sig] = frame_u8
    if use_ss2x:
        rgb_frames = _stabilize_tiles_rgb888(rgb_frames, tile_avg_dz=6.0, tile_max_dz=8)
    if return_rgb:
        return rgb_frames
    return _rgb888_to_565_bayer_bg(rgb_frames, dither_bg=(dither_bg and not align_4px))


# ---------------------------------------------------------------------------
# Optional C++ ThorVG Renderer (Used Automatically When Present, else Python)
# ---------------------------------------------------------------------------

def find_thorvg_dir() -> str | None:
    env_dir = os.environ.get("THORVG_DIR")
    if env_dir and os.path.isdir(env_dir):
        return os.path.abspath(env_dir)
    candidates = [
        os.path.join(
            PC_DIR, "..", "examples", "emote_player", "managed_components",
            "lvgl__lvgl", "src", "libs", "thorvg",
        ),
        os.path.join(
            PC_DIR, "..", "examples", "perf_test", "managed_components",
            "lvgl__lvgl", "src", "libs", "thorvg",
        ),
    ]
    candidates.extend(glob.glob(os.path.expanduser(
        "~/.cache/Espressif/ComponentManager/**/src/libs/thorvg"
    ), recursive=True))
    for path in candidates:
        abspath = os.path.abspath(path)
        if os.path.isdir(abspath):
            return abspath
    return None


def ensure_tvg_lib(build_if_missing: bool = False) -> ctypes.CDLL | None:
    need_build = not os.path.isfile(TVG_SO)
    if not need_build and build_if_missing:
        try:
            probe = ctypes.CDLL(TVG_SO)
            need_build = not hasattr(probe, "efc_tvg_downsample_2x2")
        except OSError:
            need_build = True
    if need_build:
        if not build_if_missing:
            return None
        tvg_src = find_thorvg_dir()
        if not tvg_src:
            return None
        os.makedirs(BUILD_DIR, exist_ok=True)
        work = tempfile.mkdtemp(prefix="efc_tvg_build_")
        try:
            sub_dir = os.path.join(work, "sub", "sub")
            obj_dir = os.path.join(work, "obj")
            os.makedirs(obj_dir, exist_ok=True)
            shutil.copytree(tvg_src, sub_dir)
            with open(os.path.join(work, "lvgl_public.h"), "w", encoding="utf-8") as fh:
                fh.write(
                    "#pragma once\n"
                    "#include <stdlib.h>\n"
                    "#include <string.h>\n"
                    "#include <inttypes.h>\n"
                    "#include <assert.h>\n"
                    "#define LV_USE_THORVG_INTERNAL 1\n"
                    "#define LV_USE_LOTTIE 1\n"
                    "#define LV_DRAW_SW_DRAW_UNIT_CNT 1\n"
                    "#define lv_malloc malloc\n"
                    "#define lv_free free\n"
                    "#define lv_realloc realloc\n"
                    "#define lv_zalloc(sz) calloc(1, (sz))\n"
                    "#define lv_strdup strdup\n"
                    "#define LV_ASSERT_MALLOC(p) ((void)(p))\n"
                    "#define LV_ASSERT(c) assert(c)\n"
                )
            rle_path = os.path.join(sub_dir, "tvgSwRle.cpp")
            with open(rle_path, "r", encoding="utf-8") as fh:
                rle_code = fh.read()
            target = "    if (!rw.antiAlias) coverage = 255;"
            patch = (
                "    if (!rw.antiAlias) coverage = 255;\n"
                "    extern int g_efc_tvg_aa_mode;\n"
                "    if (g_efc_tvg_aa_mode == 1) {\n"
                "        if (coverage < 112) return;\n"
                "        coverage = 255;\n"
                "    } else if (g_efc_tvg_aa_mode == 2) {\n"
                "        if (coverage < 64) return;\n"
                "        coverage = (coverage < 180) ? 128 : 255;\n"
                "    }"
            )
            rle_code = rle_code.replace(target, patch, 1)
            rle_code += (
                "\nint g_efc_tvg_aa_mode = 0;\n"
                'extern "C" __attribute__((visibility("default"))) '
                "void efc_tvg_set_aa_mode(int mode) { g_efc_tvg_aa_mode = mode; }\n"
                'extern "C" __attribute__((visibility("default"))) '
                "void efc_tvg_downsample_2x2(const uint8_t *src, uint8_t *dst, int w, int h) {\n"
                "    int stride = w * 8;\n"
                "    for (int y = 0; y < h; y++) {\n"
                "        const uint8_t *r0 = src + (size_t)(y * 2) * stride;\n"
                "        const uint8_t *r1 = r0 + stride;\n"
                "        uint8_t *d = dst + (size_t)y * w * 3;\n"
                "        for (int x = 0; x < w; x++) {\n"
                "            const uint8_t *p00 = r0 + x * 8;\n"
                "            const uint8_t *p01 = p00 + 4;\n"
                "            const uint8_t *p10 = r1 + x * 8;\n"
                "            const uint8_t *p11 = p10 + 4;\n"
                "            d[x * 3 + 0] = (uint8_t)((p00[0] + p01[0] + p10[0] + p11[0] + 2) >> 2);\n"
                "            d[x * 3 + 1] = (uint8_t)((p00[1] + p01[1] + p10[1] + p11[1] + 2) >> 2);\n"
                "            d[x * 3 + 2] = (uint8_t)((p00[2] + p01[2] + p10[2] + p11[2] + 2) >> 2);\n"
                "        }\n"
                "    }\n"
                "}\n"
            )
            with open(rle_path, "w", encoding="utf-8") as fh:
                fh.write(rle_code)

            cpp_files = sorted(glob.glob(os.path.join(sub_dir, "*.cpp")))

            def compile_one(cpp: str) -> str:
                obj = os.path.join(obj_dir, os.path.basename(cpp) + ".o")
                subprocess.run(
                    ["g++", "-O3", "-fPIC", "-std=c++14", f"-I{sub_dir}", "-c", cpp, "-o", obj],
                    check=True,
                )
                return obj

            with ThreadPoolExecutor(max_workers=min(8, os.cpu_count() or 4)) as ex:
                objs = list(ex.map(compile_one, cpp_files))
            subprocess.run(
                ["g++", "-O3", "-fPIC", "-shared"] + objs + ["-o", TVG_SO, "-lpthread"],
                check=True,
            )
        finally:
            shutil.rmtree(work, ignore_errors=True)

    lib = ctypes.CDLL(TVG_SO)
    lib.tvg_engine_init.argtypes = [ctypes.c_int, ctypes.c_uint]
    lib.tvg_engine_init.restype = ctypes.c_int
    lib.tvg_swcanvas_create.restype = ctypes.c_void_p
    lib.tvg_canvas_destroy.argtypes = [ctypes.c_void_p]
    lib.tvg_swcanvas_set_target.argtypes = [
        ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint32,
        ctypes.c_uint32, ctypes.c_uint32, ctypes.c_int,
    ]
    lib.tvg_canvas_push.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
    lib.tvg_canvas_update.argtypes = [ctypes.c_void_p]
    lib.tvg_canvas_draw.argtypes = [ctypes.c_void_p]
    lib.tvg_canvas_sync.argtypes = [ctypes.c_void_p]
    lib.tvg_animation_new.restype = ctypes.c_void_p
    lib.tvg_animation_del.argtypes = [ctypes.c_void_p]
    lib.tvg_animation_get_picture.argtypes = [ctypes.c_void_p]
    lib.tvg_animation_get_picture.restype = ctypes.c_void_p
    lib.tvg_animation_get_total_frame.argtypes = [
        ctypes.c_void_p, ctypes.POINTER(ctypes.c_float),
    ]
    lib.tvg_animation_set_frame.argtypes = [ctypes.c_void_p, ctypes.c_float]
    lib.tvg_picture_load_data.argtypes = [
        ctypes.c_void_p, ctypes.c_char_p, ctypes.c_uint32,
        ctypes.c_char_p, ctypes.c_bool,
    ]
    lib.tvg_picture_set_size.argtypes = [
        ctypes.c_void_p, ctypes.c_float, ctypes.c_float,
    ]
    if hasattr(lib, "efc_tvg_set_aa_mode"):
        lib.efc_tvg_set_aa_mode.argtypes = [ctypes.c_int]
    if hasattr(lib, "efc_tvg_downsample_2x2"):
        lib.efc_tvg_downsample_2x2.argtypes = [
            ctypes.c_void_p, ctypes.c_void_p, ctypes.c_int, ctypes.c_int,
        ]
    lib.tvg_engine_init(2, 0)
    return lib


def _render_tvg_pass(lib: ctypes.CDLL, raw_json: bytes, w: int, h: int,
                     step: int, aa_mode: int, ss2x: bool = False) -> np.ndarray:
    if hasattr(lib, "efc_tvg_set_aa_mode"):
        lib.efc_tvg_set_aa_mode(int(aa_mode))
    rw = w * 2 if ss2x else w
    rh = h * 2 if ss2x else h
    anim = lib.tvg_animation_new()
    pic = lib.tvg_animation_get_picture(anim)
    canvas = lib.tvg_swcanvas_create()
    buf = np.zeros((rh, rw, 4), dtype=np.uint8)
    buf_ptr = buf.ctypes.data_as(ctypes.c_void_p)
    has_c_ds = ss2x and hasattr(lib, "efc_tvg_downsample_2x2")
    ff_bin = shutil.which("ffmpeg") if (ss2x and not has_c_ds) else None
    lib.tvg_swcanvas_set_target(canvas, buf_ptr, rw, rw, rh, 0)
    lib.tvg_canvas_push(canvas, pic)
    lib.tvg_picture_load_data(pic, raw_json, len(raw_json), b"lottie", True)
    lib.tvg_picture_set_size(pic, float(rw), float(rh))
    total_f = ctypes.c_float(0)
    lib.tvg_animation_get_total_frame(anim, ctypes.byref(total_f))
    nf = max(1, int(round(total_f.value)))
    out = np.empty((nf, h, w, 3), dtype=np.uint8)
    raw_2x = np.empty((nf, rh, rw, 3), dtype=np.uint8) if ff_bin else None
    step = max(1, int(step))
    for f in range(nf):
        if f > 0 and f % step != 0:
            if raw_2x is not None:
                raw_2x[f] = raw_2x[f - 1]
            else:
                out[f] = out[f - 1]
            continue
        buf.fill(0)
        lib.tvg_animation_set_frame(anim, float(f))
        lib.tvg_canvas_update(canvas)
        lib.tvg_canvas_draw(canvas)
        lib.tvg_canvas_sync(canvas)
        if has_c_ds:
            lib.efc_tvg_downsample_2x2(
                buf_ptr, out[f].ctypes.data_as(ctypes.c_void_p), w, h
            )
        elif raw_2x is not None:
            raw_2x[f] = buf[..., :3]
        elif ss2x:
            r2 = buf[..., :3].reshape(h, 2, w, 2, 3).astype(np.uint16)
            out[f] = ((r2[:, 0, :, 0] + r2[:, 0, :, 1] + r2[:, 1, :, 0] + r2[:, 1, :, 1] + 2) >> 2).astype(np.uint8)
        else:
            out[f] = buf[..., :3]
    lib.tvg_animation_del(anim)
    lib.tvg_canvas_destroy(canvas)
    if raw_2x is not None:
        proc = subprocess.run(
            [
                ff_bin, "-v", "error",
                "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{rw}x{rh}", "-i", "pipe:0",
                "-vf", f"scale={w}:{h}:flags=area",
                "-f", "rawvideo", "-pix_fmt", "rgb24", "pipe:1",
            ],
            input=raw_2x.tobytes(), capture_output=True, check=True,
        )
        out[:] = np.frombuffer(proc.stdout, dtype=np.uint8).reshape(nf, h, w, 3)
    return out


def _stabilize_tiles_rgb888(rgb: np.ndarray, tile_avg_dz: float = 8.0,
                            tile_max_dz: int = 12) -> np.ndarray:
    """Adaptive whole-4x4-tile temporal hysteresis:
    - Never holds over any 4x4 tile whose rows are horizontally uniform (solid tiles
      and vertical background gradients always update immediately with zero banding).
    - On odd frames, holds subtle/slow-drifting non-uniform boundary tiles.
    - On even frames, snaps every tile to exact 2x(aa=2) ground truth (zero error accumulation).
    """
    nf, h, w, _ = rgb.shape
    if nf <= 1:
        return rgb
    th, tw = h // 4, w // 4
    h4, w4 = th * 4, tw * 4
    prev = rgb[0].astype(np.int16)
    for f in range(1, nf):
        cur = rgb[f].astype(np.int16)
        if f & 1:
            c4 = cur[:h4, :w4].reshape(th, 4, tw, 4, 3)
            is_row_unif = np.all(c4 == c4[:, :, :, :1, :], axis=(1, 3, 4))
            d4 = np.abs(cur[:h4, :w4] - prev[:h4, :w4]).max(axis=-1).reshape(th, 4, tw, 4)
            t_hold = (~is_row_unif) & (d4.mean(axis=(1, 3)) <= 28.0) & (d4.max(axis=(1, 3)) <= 128)
            if np.any(t_hold):
                t_mask = np.repeat(np.repeat(t_hold, 4, axis=0), 4, axis=1)
                cur[:h4, :w4] = np.where(t_mask[..., None], prev[:h4, :w4], cur[:h4, :w4])
                rgb[f] = cur.astype(np.uint8)
        prev = cur
    return rgb


def render_lottie_565(lib: ctypes.CDLL, raw_json: bytes, step: int = 1,
                      aa_mode: int = 2, dither_bg: bool = True,
                      ss2x: bool = True) -> np.ndarray:
    meta = json.loads(raw_json)
    w, h = int(meta["w"]), int(meta["h"])
    if ss2x and int(aa_mode) == 2:
        # Smooth native gradients with perceptually weighted dithering and
        # borrow only edge tiles from the 2x supersampled pass.
        native = _render_tvg_pass(lib, raw_json, w, h, step, 2, ss2x=False)
        rgb = _render_tvg_pass(lib, raw_json, w, h, step, 2, ss2x=True)
        rgb = _stabilize_tiles_rgb888(rgb, tile_avg_dz=6.0, tile_max_dz=8)
        if dither_bg:
            return _hybrid_native_supersampled_565(native, rgb)
    else:
        rgb = _render_tvg_pass(lib, raw_json, w, h, step, int(aa_mode), ss2x=False)
    return _rgb888_to_565_bayer_bg(rgb, dither_bg=dither_bg)


def align_and_preserve_gradients(p565: np.ndarray, max_colors: int = 256,
                                 already_aligned: bool = False,
                                 dither_bg: bool = True) -> np.ndarray:
    """Preserve background RGB565 colors in the global palette and quantize
    foreground colors with root-weighted k-means when unique colors exceed
    max_colors.
    """
    if max_colors <= 0:
        return p565
    fc, h, _w = p565.shape
    if dither_bg:
        seen = np.zeros(65536, dtype=np.bool_)
        for f in range(fc):
            seen[p565[f]] = True
        uniq = np.flatnonzero(seen)
        if uniq.size <= max_colors:
            return p565
        bg_pat = p565[:, :, :4]
        bg_cnt = np.bincount(bg_pat.reshape(-1).astype(np.int32), minlength=65536)
        bg_used = np.flatnonzero(bg_cnt)
        if bg_used.size > 232:
            bg_order = np.argsort(-bg_cnt[bg_used])
            bg_u = bg_used[bg_order[:232]].astype(np.uint16)
        else:
            bg_u = bg_used.astype(np.uint16)
        f0_u = np.unique(p565[0])
        if f0_u.size <= 32:
            bg_u = np.unique(np.concatenate([f0_u, bg_u]))[:236]
        cnt = np.bincount(p565.reshape(-1).astype(np.int32), minlength=65536).astype(np.float64)
        cnt[bg_u] = 0.0
        used_fg = np.flatnonzero(cnt)
        if used_fg.size == 0:
            return p565
        table = v2e.oklab_565_table()
        want = max(16, min(max_colors, 256) - int(bg_u.size))
        centers = v2e._kmeans(
            table[used_fg], min(want, int(used_fg.size)), weights=cnt[used_fg] ** 0.35
        )
        fg_rgb = v2e.snap_565(
            v2e.oklab_to_rgb(centers.reshape(-1, 1, 1, 3)).reshape(-1, 3)
        )
        fg_565 = np.unique(v2e.to_565(fg_rgb.reshape(-1, 1, 3)).reshape(-1))
        pal_565 = np.unique(np.concatenate([bg_u, fg_565]))[:max_colors]
        lut = np.arange(65536, dtype=np.uint16)
        lut[uniq] = pal_565[v2e._nearest(table[uniq], table[pal_565])]
        lut[bg_u] = bg_u
        return lut[p565]

    if already_aligned:
        seen = np.zeros(65536, dtype=np.bool_)
        for f in range(fc):
            seen[p565[f]] = True
        uniq = np.flatnonzero(seen)
        if uniq.size <= max_colors:
            return p565
        bg_col = p565[:, :, 2]
        is_bg = p565 == bg_col[:, :, None]
        bg_tile = bg_col
        out = p565
    else:
        bg_col = p565[:, :, 2]
        is_bg = p565 == bg_col[:, :, None]
        bg_tile = np.repeat(bg_col[:, 1::4], 4, axis=1)[:, :h]
        out = np.where(is_bg, bg_tile[:, :, None], p565)
        seen = np.zeros(65536, dtype=np.bool_)
        for f in range(fc):
            seen[out[f]] = True
        uniq = np.flatnonzero(seen)
        if uniq.size <= max_colors:
            return out

    bg_seen = np.zeros(65536, dtype=np.bool_)
    bg_seen[bg_tile] = True
    bg_u = np.flatnonzero(bg_seen).astype(np.uint16)
    fg_pix = out[~is_bg]
    cnt = np.bincount(fg_pix.astype(np.int32), minlength=65536).astype(np.float64)
    used_fg = np.flatnonzero(cnt)
    table = v2e.oklab_565_table()
    want = max(8, min(max_colors, 256) - int(bg_u.size))
    centers = v2e._kmeans(
        table[used_fg], min(want, int(used_fg.size)), weights=cnt[used_fg] ** 0.35
    )
    fg_rgb = v2e.snap_565(
        v2e.oklab_to_rgb(centers.reshape(-1, 1, 1, 3)).reshape(-1, 3)
    )
    fg_565 = np.unique(v2e.to_565(fg_rgb.reshape(-1, 1, 3)).reshape(-1))
    pal_565 = np.unique(np.concatenate([bg_u, fg_565]))
    lut = np.arange(65536, dtype=np.uint16)
    lut[used_fg] = pal_565[v2e._nearest(table[used_fg], table[pal_565])]
    return np.where(is_bg, bg_tile[:, :, None], lut[out])


def encode_rgb565_to_efc(p565: np.ndarray, out_efc: str,
                         force_python: bool = False,
                         compress: bool = True) -> tuple[int, str]:
    nf, h, w = p565.shape
    out_dir = os.path.dirname(os.path.abspath(out_efc))
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)
    if not force_python and os.path.isfile(EFC_TOOL):
        fd, raw_path = tempfile.mkstemp(prefix="json_to_efc_", suffix=".rgb565")
        os.close(fd)
        try:
            np.ascontiguousarray(p565, dtype="<u2").tofile(raw_path)
            cmd = [
                EFC_TOOL, "encode-raw", raw_path, str(w), str(h), out_efc, "4",
                "z" if compress else "0",
            ]
            proc = subprocess.run(
                cmd,
                capture_output=True, text=True, check=True,
            )
            lines = [ln for ln in (proc.stdout or "").splitlines() if "lossless=" in ln]
            return os.path.getsize(out_efc), (lines[-1] if lines else "encoded")
        finally:
            if os.path.exists(raw_path):
                os.remove(raw_path)
    import efc_py
    t0 = time.perf_counter()
    rgb = np.ascontiguousarray(p565, dtype="<u2")
    blob = efc_py.encode_frames(rgb, tile=4, compress=compress)
    back, info = efc_py.decode_frames(blob)
    if back.shape != rgb.shape or not np.array_equal(back, rgb):
        raise SystemExit("EFC round-trip failed")
    with open(out_efc, "wb") as fh:
        fh.write(blob)
    ms = (time.perf_counter() - t0) * 1000.0
    z_tag = "ON" if info.get("compressed", compress) else "off"
    line = (
        f"{w}x{h} f={nf} tile={info['tile']} T={info['token_width']} "
        f"pal={info['palette_count']} efc={len(blob)} enc={ms:.0f}ms lossless=YES z={z_tag}"
    )
    return len(blob), line


def save_comparison_sheet(ref_565: np.ndarray, dec_565: np.ndarray, path: str) -> None:
    n = len(dec_565)
    picks = [min(n - 1, max(0, int(round(p * (n - 1))))) for p in (0.15, 0.4, 0.65, 0.85)]
    h = ref_565.shape[1]
    gap = np.full((h, 4, 3), 255, dtype=np.uint8)
    rows = []
    for idx in picks:
        a = v2e.from_565(ref_565[idx])
        b = v2e.from_565(dec_565[idx])
        rows.append(np.concatenate([a, gap, b], axis=1))
    gap_y = np.full((4, rows[0].shape[1], 3), 255, dtype=np.uint8)
    sheet = rows[0]
    for r in rows[1:]:
        sheet = np.concatenate([sheet, gap_y, r], axis=0)
    Image.fromarray(sheet).save(path)


LEVEL_PRESETS: dict[int, dict] = {
    0: {
        "name": "0 (lossless RGB565, aa-mode=0, step=1, unquantized)",
        "aa_mode": 0,
        "step": 1,
        "ss2x": False,
        "colors": 0,
        "opt_ast": False,
    },
    1: {
        "name": "1 (high quality, aa-mode=2 2x-supersampled, step=1, 256-color T=1)",
        "aa_mode": 2,
        "step": 1,
        "ss2x": True,
        "colors": 256,
        "opt_ast": True,
    },
    2: {
        "name": "2 (medium, aa-mode=2 1x-native, step=1, 256-color T=1)",
        "aa_mode": 2,
        "step": 1,
        "ss2x": False,
        "colors": 256,
        "opt_ast": True,
    },
    3: {
        "name": "3 (auto tune <= JSON size, aa-mode=2, step=auto)",
        "aa_mode": 2,
        "step": 0,
        "ss2x": True,
        "colors": 256,
        "opt_ast": True,
    },
}

LEVEL_ALIASES: dict[str, int] = {
    "0": 0, "lossless": 0, "raw": 0,
    "1": 1, "high": 1, "smooth": 1,
    "2": 2, "medium": 2, "compact": 2,
    "3": 3, "auto": 3, "small": 3,
}


def parse_level(text: str) -> int:
    key = text.strip().lower()
    if key in LEVEL_ALIASES:
        return LEVEL_ALIASES[key]
    raise argparse.ArgumentTypeError(
        f"invalid --level {text!r}; choose 0..3 or lossless|high|medium|auto"
    )


def main() -> int:
    ap = argparse.ArgumentParser(
        description="Encode a Lottie JSON animation (.json) into a compact EFC file."
    )
    ap.add_argument("input_json", help="input Lottie .json file")
    ap.add_argument("output_efc", help="output .efc file")
    ap.add_argument(
        "-l", "--level", type=parse_level, default=3,
        metavar="0..3",
        help=(
            "one-step quality/size level (default: 3/auto): "
            "0/lossless (aa-mode=0, step=1, unquantized RGB565), "
            "1/high (aa-mode=2 2x-supersampled, step=1), "
            "2/medium (aa-mode=2 1x-native, step=1), "
            "3/auto (aa-mode=2, auto-tune step to fit <= JSON size)"
        ),
    )
    ap.add_argument(
        "--step", type=int, default=None,
        help="override transition frame step (1 = full rate, 2 = half rate, 0 = auto fit <= JSON size)",
    )
    ap.add_argument(
        "--cut", default="", metavar="FROM,TO",
        help="convert only inclusive zero-based frame indexes FROM through TO",
    )
    ap.add_argument(
        "--max-bytes", "--size", dest="max_bytes", type=v2e.parse_size, default=None,
        help="target byte budget (defaults to the input .json file size in auto mode)",
    )
    ap.add_argument(
        "--aa-mode", type=int, choices=(0, 1, 2), default=None,
        help="override vector edge coverage mode: 2=subpixel AA, 1=crisp, 0=full 256-level",
    )
    ap.add_argument(
        "--scale-off", "--no-ss2x", dest="ss2x", action="store_false", default=None,
        help="disable 2x supersampled decode + 2x2 box downsampling (render directly at 1x native resolution)",
    )
    ap.add_argument(
        "--ss2x", dest="ss2x", action="store_true", default=None,
        help="enable 2x supersampled decode + 2x2 box downsampling when aa-mode=2",
    )
    ap.add_argument(
        "--colors", type=int, default=None,
        help="override maximum palette colors (default 256; 0 = unquantized)",
    )
    ap.add_argument(
        "--renderer", choices=("auto", "py", "tvg"), default="auto",
        help="Lottie renderer backend: auto=use C++ libtvg_lottie.so when built, else pure Python/NumPy (default)",
    )
    ap.add_argument(
        "--pure-python", action="store_true",
        help="use pure-Python renderer and efc_py.py encoder even if C/C++ build binaries are present",
    )
    ap.add_argument(
        "--no-zlib", "--raw", dest="compress", action="store_false", default=True,
        help="skip zlib/DEFLATE compression backend and output an uncompressed EFC file (default: zlib ON)",
    )
    ap.add_argument("--cmp", default="", help="save side-by-side reference vs EFC PNG sheet")
    ap.add_argument("--preview", default="", help="save side-by-side animated GIF preview")
    args = ap.parse_args()

    lv = LEVEL_PRESETS[args.level]
    if args.aa_mode is None:
        args.aa_mode = lv["aa_mode"]
    if args.step is None:
        args.step = lv["step"]
    if args.ss2x is None:
        args.ss2x = lv["ss2x"]
    if args.colors is None:
        args.colors = lv["colors"]
    opt_ast = lv["opt_ast"] and args.aa_mode != 0

    t0 = time.perf_counter()
    json_size = os.path.getsize(args.input_json)
    budget = args.max_bytes or json_size
    with open(args.input_json, "rb") as fh:
        raw_orig = fh.read()
    doc_orig = json.loads(raw_orig)
    fps = float(doc_orig.get("fr", 30.0) or 30.0)
    w, h = int(doc_orig["w"]), int(doc_orig["h"])
    source_ip = float(doc_orig.get("ip", 0.0))
    total_frames = max(
        1, int(round(float(doc_orig.get("op", source_ip + 1.0)) - source_ip))
    )
    cut_from, cut_to = 0, total_frames - 1
    if args.cut:
        try:
            parts = [part.strip() for part in args.cut.split(",")]
            if len(parts) != 2 or not all(parts):
                raise ValueError
            cut_from, cut_to = int(parts[0]), int(parts[1])
        except ValueError:
            ap.error(
                f"invalid --cut {args.cut!r}; file contains {total_frames} frames "
                f"(valid inclusive indexes: 0,{total_frames - 1})"
            )
        if cut_from < 0 or cut_to < cut_from or cut_to >= total_frames:
            ap.error(
                f"--cut {args.cut!r} is outside the file range; "
                f"file contains {total_frames} frames "
                f"(valid inclusive indexes: 0,{total_frames - 1})"
            )

    doc_opt = optimize_lottie_ast(doc_orig) if opt_ast else copy.deepcopy(doc_orig)
    doc_ref = doc_orig
    if args.cut:
        crop_ip = source_ip + cut_from
        crop_op = source_ip + cut_to + 1
        doc_opt["ip"] = crop_ip
        doc_opt["op"] = crop_op
        doc_ref = dict(doc_orig)
        doc_ref["ip"] = crop_ip
        doc_ref["op"] = crop_op
    if args.pure_python or args.renderer == "py":
        tvg_lib = None
    elif args.renderer == "tvg":
        tvg_lib = ensure_tvg_lib(build_if_missing=True)
    else:
        tvg_lib = ensure_tvg_lib(build_if_missing=False)
    raw_opt = json.dumps(doc_opt).encode("utf-8") if tvg_lib is not None else b""

    steps_to_try = [args.step] if args.step > 0 else [1, 2, 3, 5]
    chosen_p565 = None
    chosen_size = 0
    chosen_step = steps_to_try[0]
    chosen_line = ""

    print(
        f"Input:    {args.input_json} "
        f"({w}x{h}, {fps:g} fps, {total_frames} frames, "
        f"JSON {v2e.human_size(json_size)})"
    )
    print(f"Level:    {lv['name']}")
    if args.cut:
        print(
            f"Frames:   {cut_from}..{cut_to} inclusive "
            f"({cut_to - cut_from + 1} of {total_frames})"
        )
    print(f"Renderer: {'Pure Python (NumPy)' if tvg_lib is None else 'ThorVG C++ (build/libtvg_lottie.so)'}")
    if args.step == 0 or args.max_bytes is not None:
        print(f"Budget:   {v2e.human_size(budget)}")

    # Try native-gradient/supersampled-edge hybrid first; only try 4px tile-row alignment
    # when searching transition steps for a strict budget.
    modes_to_try = [True] if (args.aa_mode == 0 or args.step > 0) else [True, False]
    fit_found = False
    for use_dither_bg in modes_to_try:
        base_p565 = None
        mode_tag = "hybrid" if use_dither_bg else "4px-row"
        for st in steps_to_try:
            if base_p565 is None:
                if tvg_lib is not None:
                    raw_p565 = render_lottie_565(
                        tvg_lib, raw_opt, step=st, aa_mode=args.aa_mode,
                        dither_bg=use_dither_bg, ss2x=args.ss2x,
                    )
                    q_p565 = align_and_preserve_gradients(
                        raw_p565, max_colors=args.colors, already_aligned=False, dither_bg=use_dither_bg
                    )
                else:
                    raw_p565 = render_lottie_pure_python(
                        doc_opt, step=st, aa_mode=args.aa_mode,
                        align_4px=(not use_dither_bg), dither_bg=use_dither_bg,
                        ss2x=args.ss2x,
                    )
                    q_p565 = align_and_preserve_gradients(
                        raw_p565, max_colors=args.colors,
                        already_aligned=(not use_dither_bg), dither_bg=use_dither_bg,
                    )
                base_p565 = q_p565 if st == 1 else None
                p565 = q_p565
            else:
                p565 = base_p565.copy()
                for f in range(1, len(p565)):
                    if f % st != 0:
                        p565[f] = p565[f - 1]
            sz, line = encode_rgb565_to_efc(
                p565, args.output_efc, force_python=args.pure_python, compress=args.compress
            )
            fits = sz <= budget
            status_str = (
                ("fits" if fits else "over budget")
                if (args.step == 0 or args.max_bytes is not None)
                else "done"
            )
            print(
                f"  Trying {mode_tag} step={st} ({fps / st:.1f} Hz updates): "
                f"{v2e.human_size(sz)} ({sz / json_size:.2f}x JSON) — {status_str}"
            )
            if chosen_p565 is None or fits or sz < chosen_size:
                chosen_p565 = p565
                chosen_size = sz
                chosen_step = st
                chosen_line = line
            if fits:
                fit_found = True
                break
        if fit_found:
            break

    # If the final encode_rgb565_to_efc candidate was larger than the best candidate,
    # re-write the best candidate so output_efc always matches chosen_p565.
    if chosen_p565 is not None and os.path.getsize(args.output_efc) != chosen_size:
        chosen_size, chosen_line = encode_rgb565_to_efc(
            chosen_p565, args.output_efc, force_python=args.pure_python, compress=args.compress
        )

    elapsed = time.perf_counter() - t0
    nf = len(chosen_p565)
    delay_ms = 1000.0 / fps
    print("\nDone")
    print(f"  Output:   {args.output_efc}")
    print(f"  Size:     {v2e.human_size(chosen_size)} ({chosen_size:,} B vs JSON {json_size:,} B, {chosen_size / json_size:.2f}x)")
    print(f"  Frames:   {nf} frames @ {fps:g} fps (delay {delay_ms:.1f} ms, transition step={chosen_step})")
    print(f"  Codec:    {chosen_line}")
    print(f"  Elapsed:  {elapsed:.2f} s")

    if args.cmp or args.preview:
        if tvg_lib is not None:
            raw_ref = (
                json.dumps(doc_ref).encode("utf-8") if args.cut else raw_orig
            )
            ref_565 = render_lottie_565(
                tvg_lib, raw_ref, step=1, aa_mode=0, dither_bg=True
            )
        else:
            ref_565 = render_lottie_pure_python(
                doc_ref, step=1, aa_mode=0,
                align_4px=False, dither_bg=True,
            )
        if args.cmp:
            save_comparison_sheet(ref_565, chosen_p565, args.cmp)
            print(f"  Comparison: {args.cmp}")
        if args.preview:
            qmet.save_preview(
                v2e.from_565(ref_565), v2e.from_565(chosen_p565),
                None, args.preview, delay_ms=int(round(delay_ms)),
            )
            print(f"  Preview:    {args.preview}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
