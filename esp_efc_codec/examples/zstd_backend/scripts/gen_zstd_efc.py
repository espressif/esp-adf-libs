#!/usr/bin/env python3
"""Pre-build helper: copies giphy_z.efc (zlib) and generates giphy_zstd.efc (Zstd).

Repacks a PRED+DEFLATE (or uncompressed) .efc file into a plane-split Zstd stream:
  - 24-byte RFC 8878 Zstd skippable frame (magic 0x184D2A50, size 16, uint32 clen[0..3])
  - Zstd Frame 0: EFC header + palette + frame directory (with ESP_EFC_FLAG_COMPRESSED set)
  - Zstd Frame 1: struct plane (decompressed on Frame 0 directly into d->struct_buf)
  - Zstd Frame 2: modes plane  (deferred to Frame 1, decompressed directly into d->modes_buf)
  - Zstd Frame 3: lits plane   (deferred to Frame 1, decompressed directly into d->lits_buf)

Because the skippable frame uses official RFC 8878 magic 0x184D2A50, standard Zstd tools
also recognize the stream, while efc_zstd_read_cb() achieves:
  - Fast Frame 0 output (only Frame 0 + Frame 1 are decompressed on Frame 0)
  - Zero intermediate payload buffer (decompresses directly into efc_core's plane buffers)
"""
from __future__ import annotations

import argparse
import ctypes
import ctypes.util
import os
import shutil
import struct
import subprocess
import sys
import zlib


def _zstd_compress_raw_fallback(raw: bytes) -> bytes:
    """RFC 8878 compliant Zstd frame using uncompressed Raw_Block chunks (fallback when host zstd is absent)."""
    n = len(raw)
    # Zstd_Frame_Header: magic 0xFD2FB528, FHD=0xA0 (Single_Segment_Flag=1, FCS_Field_Size=2 -> 4-byte FCS), FCS=n
    out = bytearray(struct.pack("<IBI", 0xFD2FB528, 0xA0, n))
    max_blk = (1 << 17) - 1  # 128 KB max Zstd block size
    if n == 0:
        # Single empty Raw_Block with Last_Block=1, Block_Type=0, Block_Size=0
        out += b"\x01\x00\x00"
        return bytes(out)
    off = 0
    while off < n:
        take = min(max_blk, n - off)
        last = 1 if (off + take >= n) else 0
        bhdr = last | (0 << 1) | (take << 3)
        out += struct.pack("<I", bhdr)[:3]
        out += raw[off : off + take]
        off += take
    return bytes(out)


def _synthesize_fallback_src_z(dst_path: str) -> None:
    """Synthesize a valid 4x4 PRED+DEFLATE .efc file when building standalone outside the full repo."""
    # 2 frames of 4x4 T=1 (2 colors: 0x001F, 0x07E0)
    hdr = struct.pack(
        "<4s4B6H2H",
        b"EFC1", 1, 0x0C, 4, 0,
        4, 4, 4, 4, 2, 2,
        0x001F, 0x07E0,
    )
    fdir = struct.pack("<BII", 0, 0, 3) + struct.pack("<BII", 1, 3, 1)
    planes_raw = [
        bytes([0x00, 0x01, 0x00, 0x14]),      # struct: f0 SOLID_RUN(1,0), f1 OP_PRED
        bytes([0x03, 0x55, 0x55, 0x55]),      # modes: r0=(lit,left,left,left), r1..3=up(0x55)
        bytes([0x01]),                        # lits: idx 1
    ]
    body = bytearray()
    for p in planes_raw:
        c = zlib.compressobj(9, zlib.DEFLATED, -15)
        cb = c.compress(p) + c.flush()
        body += struct.pack("<2I", len(p), len(cb)) + cb
    os.makedirs(os.path.dirname(os.path.abspath(dst_path)), exist_ok=True)
    with open(dst_path, "wb") as fh:
        fh.write(hdr + fdir + bytes(body))


def _zstd_compress_chunk(raw: bytes, level: int = 19) -> bytes:
    if len(raw) == 0:
        return b""
    try:
        import zstandard as zstd_mod  # type: ignore
        cctx = zstd_mod.ZstdCompressor(level=level, write_content_size=True)
        return cctx.compress(raw)
    except ImportError:
        pass

    for lib_name in ("libzstd.so.1", "libzstd.so", "libzstd.dylib", ctypes.util.find_library("zstd")):
        if not lib_name:
            continue
        try:
            lib = ctypes.CDLL(lib_name)
            lib.ZSTD_compress.argtypes = [
                ctypes.c_void_p, ctypes.c_size_t,
                ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int,
            ]
            lib.ZSTD_compress.restype = ctypes.c_size_t
            lib.ZSTD_compressBound.argtypes = [ctypes.c_size_t]
            lib.ZSTD_compressBound.restype = ctypes.c_size_t
            lib.ZSTD_isError.argtypes = [ctypes.c_size_t]
            lib.ZSTD_isError.restype = ctypes.c_uint
            bound = lib.ZSTD_compressBound(len(raw))
            dst = ctypes.create_string_buffer(bound)
            n = lib.ZSTD_compress(dst, bound, raw, len(raw), level)
            if lib.ZSTD_isError(n):
                continue
            return dst.raw[:n]
        except OSError:
            continue

    zstd_cli = shutil.which("zstd")
    if zstd_cli:
        proc = subprocess.run(
            [zstd_cli, f"-{level}", "-c"],
            input=raw, capture_output=True, check=True,
        )
        return proc.stdout

    sys.stderr.write(
        "Warning: libzstd / python-zstandard / zstd CLI not found; "
        "falling back to uncompressed RFC 8878 Zstd raw frame.\n"
    )
    return _zstd_compress_raw_fallback(raw)


def extract_efc_sections(data: bytes) -> tuple[bytes, list[bytes]]:
    """Return (header_prefix_with_comp_flag, [struct_plane, modes_plane, lits_plane])."""
    if len(data) < 20 or data[:4] != b"EFC1":
        raise SystemExit("Error: input is not a valid EFC1 file")
    _m0, _m1, _m2, _m3, _ver, flags, _tsz, _rsv, _w, _h, _wp, _hp, fc, pc = struct.unpack_from("<8B6H", data, 0)
    prefix = 20 + pc * 2 + fc * 9
    compressed = bool(flags & 0x04)
    pred = bool(flags & 0x08)
    if not pred:
        raise SystemExit("Error: input EFC must use PRED mode (flags & 0x08)")

    hdr = bytearray(data[:prefix])
    hdr[5] |= 0x04  # ensure ESP_EFC_FLAG_COMPRESSED is set so efc_core loads planes on demand

    if compressed:
        off = prefix
        raw_planes = []
        for _ in range(3):
            raw_l, clen = struct.unpack_from("<2I", data, off)
            actual = clen if clen > 0 else raw_l
            chunk = data[off + 8 : off + 8 + actual]
            raw_b = zlib.decompress(chunk, -15) if clen > 0 else chunk
            raw_planes.append(raw_b)
            off += 8 + actual
        return bytes(hdr), raw_planes

    modes_len, lits_len = struct.unpack_from("<2I", data, prefix)
    modes_b = data[prefix + 8 : prefix + 8 + modes_len]
    lits_b = data[prefix + 8 + modes_len : prefix + 8 + modes_len + lits_len]
    struc_b = data[prefix + 8 + modes_len + lits_len :]
    return bytes(hdr), [struc_b, modes_b, lits_b]


def convert_efc_to_zstd(src_efc: str, dst_zstd_efc: str, level: int = 19) -> None:
    with open(src_efc, "rb") as fh:
        data = fh.read()
    hdr_bytes, planes = extract_efc_sections(data)
    z_hdr = _zstd_compress_chunk(hdr_bytes, level=level)
    z_planes = [_zstd_compress_chunk(p, level=level) for p in planes]
    # RFC 8878 skippable frame (0x184D2A50, payload size 16): stores compressed sizes of the 4 Zstd frames
    skip_hdr = struct.pack(
        "<6I",
        0x184D2A50,
        16,
        len(z_hdr),
        len(z_planes[0]),
        len(z_planes[1]),
        len(z_planes[2]),
    )
    out_bytes = skip_hdr + z_hdr + z_planes[0] + z_planes[1] + z_planes[2]
    os.makedirs(os.path.dirname(os.path.abspath(dst_zstd_efc)), exist_ok=True)
    with open(dst_zstd_efc, "wb") as fh:
        fh.write(out_bytes)


def main() -> int:
    ap = argparse.ArgumentParser(description="Generate Zstd-backed EFC test assets.")
    ap.add_argument("--src-z", required=True, help="source zlib-compressed .efc file (e.g. giphy_z.efc)")
    ap.add_argument("--out-z", required=True, help="destination copy of zlib .efc file")
    ap.add_argument("--out-zstd", required=True, help="destination Zstd-compressed .efc file")
    ap.add_argument("--level", type=int, default=19, help="Zstd compression level (default: 19)")
    args = ap.parse_args()

    os.makedirs(os.path.dirname(os.path.abspath(args.out_z)), exist_ok=True)
    src_z = args.src_z
    if not os.path.isfile(src_z):
        sys.stderr.write(
            f"Warning: {src_z} not found (standalone build); synthesizing fallback EFC clip.\n"
        )
        _synthesize_fallback_src_z(args.out_z)
        src_z = args.out_z
    elif os.path.abspath(src_z) != os.path.abspath(args.out_z):
        shutil.copyfile(src_z, args.out_z)
    convert_efc_to_zstd(src_z, args.out_zstd, level=args.level)
    return 0


if __name__ == "__main__":
    sys.exit(main())
