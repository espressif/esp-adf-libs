\
\
\
\
\
\

from __future__ import annotations

import zlib

import numpy as np

_wnlvmhec = 0x00
_cfomrienr = 0x01
_yjexhmm = 0x02
_aolftdpb = 0x03
_ljhzfwyhc = 0x04
_qpkxojtc = 0x05
_qnfyke = 0x06
_wltpszoc = 0x07
_nbvcyrszk = 0x08
_ldrwcsb = 0x12
_pvrnyko = 0x13
_ipwvcb = 0x14
_usvojwmv = 0x15

_yvzrmmmmd = 1
_ewqtuvxb = 2
_ijaenrl = 4
_umbgcgofd = 8
_bhbrejner = 0x01
_hcrnbs = 0x02
_emubcrdl = 0x04
_qgbcnn = 0x08
_huusbs = 0x10


def _dmokcvhnc(_ctekiux: bytearray, _txaetjsn: int) -> None:
    _ctekiux.append(_txaetjsn & 255)
    _ctekiux.append((_txaetjsn >> 8) & 255)


def _vjzdyew(_ctekiux: bytearray, _joqvfil: int, _txaetjsn: int) -> None:
    _ctekiux[_joqvfil] = _txaetjsn & 255
    _ctekiux[_joqvfil + 1] = (_txaetjsn >> 8) & 255
    _ctekiux[_joqvfil + 2] = (_txaetjsn >> 16) & 255
    _ctekiux[_joqvfil + 3] = (_txaetjsn >> 24) & 255


def _fvhfwnqmk(_ctekiux: bytearray, _txaetjsn: int) -> None:
    while _txaetjsn >= 0x80:
        _ctekiux.append((_txaetjsn & 0x7F) | 0x80)
        _txaetjsn >>= 7
    _ctekiux.append(_txaetjsn)


def _glkcxlakr(_aburltus, _qfotiyyv: int) -> tuple[int, int]:
    _txaetjsn = _ogfeyczzu = 0
    while True:
        _pldluo = _aburltus[_qfotiyyv]
        _qfotiyyv += 1
        _txaetjsn |= (_pldluo & 0x7F) << _ogfeyczzu
        _ogfeyczzu += 7
        if not (_pldluo & 0x80):
            return _txaetjsn, _qfotiyyv


def _vlerreaaz(_dpwoymz: np.ndarray, S: int) -> np.ndarray:

    _npwofh, _lrcrrpzmg = _dpwoymz.shape
    _psqbdy = (_npwofh + S - 1) // S
    _urwpovib = (_lrcrrpzmg + S - 1) // S
    if _npwofh == _psqbdy * S and _lrcrrpzmg == _urwpovib * S:
        _swmocavmt = _dpwoymz.reshape(_psqbdy, S, _urwpovib, S).transpose(0, 2, 1, 3)
    else:
        _dzyugjk = np.empty((_psqbdy * S, _urwpovib * S), _dpwoymz.dtype)
        _dzyugjk[:_npwofh, :_lrcrrpzmg] = _dpwoymz
        if _urwpovib * S > _lrcrrpzmg:
            _dzyugjk[:_npwofh, _lrcrrpzmg:] = _dpwoymz[:, _lrcrrpzmg - 1:_lrcrrpzmg]
        if _psqbdy * S > _npwofh:
            _dzyugjk[_npwofh:, :] = _dzyugjk[_npwofh - 1:_npwofh, :]
        _swmocavmt = _dzyugjk.reshape(_psqbdy, S, _urwpovib, S).transpose(0, 2, 1, 3)
    return np.ascontiguousarray(_swmocavmt.reshape(_psqbdy * _urwpovib, S * S))


def _qxengg(frames: np.ndarray, S: int) -> np.ndarray:

    _rygmly, _npwofh, _lrcrrpzmg = frames.shape
    _psqbdy = (_npwofh + S - 1) // S
    _urwpovib = (_lrcrrpzmg + S - 1) // S
    if _npwofh == _psqbdy * S and _lrcrrpzmg == _urwpovib * S:
        _swmocavmt = frames.reshape(_rygmly, _psqbdy, S, _urwpovib, S).transpose(0, 1, 3, 2, 4)
    else:
        _dzyugjk = np.empty((_rygmly, _psqbdy * S, _urwpovib * S), frames.dtype)
        _dzyugjk[:, :_npwofh, :_lrcrrpzmg] = frames
        if _urwpovib * S > _lrcrrpzmg:
            _dzyugjk[:, :_npwofh, _lrcrrpzmg:] = frames[:, :, _lrcrrpzmg - 1:_lrcrrpzmg]
        if _psqbdy * S > _npwofh:
            _dzyugjk[:, _npwofh:, :] = _dzyugjk[:, _npwofh - 1:_npwofh, :]
        _swmocavmt = _dzyugjk.reshape(_rygmly, _psqbdy, S, _urwpovib, S).transpose(0, 1, 3, 2, 4)
    return np.ascontiguousarray(_swmocavmt.reshape(_rygmly, _psqbdy * _urwpovib, S * S))


def _igjqhy(_cgqzprh: np.ndarray, _hxyghxuo: int, _gqtuquunt: int) -> np.ndarray:

    _vkmfzzid, _tqxphfabb = _cgqzprh.shape
    _cabeuld = np.zeros((_vkmfzzid, _gqtuquunt * 8), np.uint8)
    _atrvge = _tqxphfabb * _hxyghxuo
    for _qphodvu in range(_hxyghxuo):
        _cabeuld[:, _qphodvu:_atrvge:_hxyghxuo] = (_cgqzprh >> _qphodvu) & 1
    return np.packbits(_cabeuld, axis=1, bitorder="little")


def _tacgtmeu(_cgdepa: np.ndarray, _pynrdcu: int) -> tuple[np.ndarray, np.ndarray]:
    _uuaatbvx = np.all(_cgdepa == _cgdepa[:, :, :1], axis=2)
    _mtoruy = np.zeros(_uuaatbvx.shape, np.bool_)
    _mtoruy[:, 1:] = np.all(_cgdepa[:, 1:] == _cgdepa[:, :-1], axis=2)
    _ibzwfn = np.zeros(_uuaatbvx.shape, np.bool_)
    if _cgdepa.shape[1] > _pynrdcu:
        _ibzwfn[:, _pynrdcu:] = np.all(_cgdepa[:, _pynrdcu:] == _cgdepa[:, :-_pynrdcu], axis=2)
    _jywtexeh = np.zeros(_uuaatbvx.shape, np.bool_)
    if _cgdepa.shape[0] > 1:
        _jywtexeh[1:] = np.all(_cgdepa[1:] == _cgdepa[:-1], axis=2)
    _bmboczbig = np.zeros(_uuaatbvx.shape, np.uint8)
    _bmboczbig[_uuaatbvx] |= _umbgcgofd
    _bmboczbig[_mtoruy] |= _ewqtuvxb
    _bmboczbig[_ibzwfn] |= _ijaenrl
    _bmboczbig[_jywtexeh] |= _yvzrmmmmd
    _zdqppyeb = np.ascontiguousarray(_cgdepa[:, :, 0])
    return _bmboczbig, _zdqppyeb


def _ltlpddpo(_ulorqs: np.ndarray) -> np.ndarray:

    _tqxphfabb = _ulorqs.shape[1]
    _jyghohi = np.int16 if _tqxphfabb < 32767 else np.int32
    _dutwtl = np.arange(_tqxphfabb, dtype=_jyghohi)
    _pwzfps = np.where(~_ulorqs, _dutwtl, _jyghohi(_tqxphfabb))
    _jugcqafi = np.minimum.accumulate(_pwzfps[:, ::-1], axis=1)[:, ::-1]
    return np.where(_ulorqs, _jugcqafi - _dutwtl, _jyghohi(0))


def _ktqtqgwio(_uuaatbvx: np.ndarray, _axnmnxq: np.ndarray) -> np.ndarray:

    _tqxphfabb = _uuaatbvx.shape[1]
    _jyghohi = np.int16 if _tqxphfabb < 32767 else np.int32
    _dutwtl = np.arange(_tqxphfabb, dtype=_jyghohi)
    _mpyzzz = np.where(_uuaatbvx, _axnmnxq.astype(np.int32, copy=False), -(_dutwtl.astype(np.int32) + 1))
    _vjuehi = np.empty(_uuaatbvx.shape, np.bool_)
    _vjuehi[:, 0] = True
    if _tqxphfabb > 1:
        _vjuehi[:, 1:] = _mpyzzz[:, 1:] != _mpyzzz[:, :-1]
    _pwzfps = np.where(_vjuehi, _dutwtl, _jyghohi(_tqxphfabb))
    _lezjrw = np.minimum.accumulate(_pwzfps[:, ::-1], axis=1)[:, ::-1]
    _jugcqafi = np.empty(_uuaatbvx.shape, _jyghohi)
    if _tqxphfabb > 1:
        _jugcqafi[:, :-1] = _lezjrw[:, 1:]
    _jugcqafi[:, -1] = _jyghohi(_tqxphfabb)
    return np.where(_uuaatbvx, _jugcqafi - _dutwtl, _jyghohi(0))


def _qereqqaoy(_acmqoohzd: np.ndarray, _kouwhqg: np.ndarray, _yjjisi: np.ndarray, _ehvhaps: int,
              pal: np.ndarray | None = None, rgb: np.ndarray | None = None):

    _tqxphfabb, _sjrvfd = _acmqoohzd.shape
    _tbklsxopv = np.zeros((_tqxphfabb, 8), np.uint16)
    _qjcjubx = np.ones(_tqxphfabb, np.int32)
    if _tqxphfabb > 0:
        _tbklsxopv[:, 0] = _acmqoohzd[:, 0]
        _ujkppnt = (_acmqoohzd == _tbklsxopv[:, 0:1])
        _nnuwvl = np.arange(_tqxphfabb)
        for _xmganfndc in range(1, 9):
            _pmyzoizys = ~_ujkppnt
            _notvhxr = np.any(_pmyzoizys, axis=1)
            if not np.any(_notvhxr):
                break
            _qjcjubx += _notvhxr.astype(np.int32)
            if _xmganfndc < 8:
                _pwzfps = np.argmax(_pmyzoizys, axis=1)
                _jwakiinfs = np.where(_notvhxr, _acmqoohzd[_nnuwvl, _pwzfps], _tbklsxopv[:, _xmganfndc - 1])
                _tbklsxopv[:, _xmganfndc] = _jwakiinfs
                _ujkppnt |= (_acmqoohzd == _jwakiinfs[:, None])
    _cgqzprh = np.zeros((_tqxphfabb, _sjrvfd), np.uint8)
    for _xmganfndc in range(1, 8):
        _cgqzprh[(_qjcjubx > _xmganfndc)[:, None] & (_acmqoohzd == _tbklsxopv[:, _xmganfndc:_xmganfndc + 1])] = np.uint8(_xmganfndc)

    _bwqunxw = np.int32(1 << 30)
    _vfudonk = np.int32(1 + _sjrvfd * _ehvhaps)
    _jibtuwzt = _qjcjubx <= 8
    _hxyghxuo = np.where(_qjcjubx <= 2, np.int16(1), np.where(_qjcjubx <= 4, np.int16(2), np.int16(3)))
    _ryvbvk = np.where(_qjcjubx <= 2, np.int16(2), np.where(_qjcjubx <= 4, np.int16(4), np.int16(8)))
    _nqlbephtu = (np.int32(_sjrvfd) * _hxyghxuo + 7) >> 3
    _nkjjixxui = np.where(_jibtuwzt, 1 + _ryvbvk * _ehvhaps + _nqlbephtu, _bwqunxw).astype(np.int32)
    _cemsbmaj = np.where(_nkjjixxui < _vfudonk, _nkjjixxui, _vfudonk)

    _nwujba = _acmqoohzd != _kouwhqg
    _wyddcjqsg = _nwujba.sum(axis=1, dtype=np.int32)
    _qisfjgwh = np.where(_yjjisi, 2 + _wyddcjqsg * (1 + _ehvhaps), _bwqunxw).astype(np.int32)
    _imlselky = np.where(_yjjisi, 1 + ((_sjrvfd + 7) >> 3) + _wyddcjqsg * _ehvhaps, _bwqunxw).astype(np.int32)
    _fduycpzwr = (_qisfjgwh <= _cemsbmaj) & (_qisfjgwh <= _imlselky)
    _ohftxb = ~_fduycpzwr & (_imlselky <= _cemsbmaj)
    _uhjprvmdf = ~_fduycpzwr & ~_ohftxb & (_nkjjixxui < _vfudonk)
    _uwdnhzmw = ~(_fduycpzwr | _ohftxb | _uhjprvmdf)

    _qijusvkx = 2 + _sjrvfd * (1 + _ehvhaps)
    _lpwbrs = np.zeros((_tqxphfabb, _qijusvkx), np.uint8)
    _oqofaatp = np.zeros(_tqxphfabb, np.uint16)
    _pulzuc(_lpwbrs, _oqofaatp, _acmqoohzd, _uwdnhzmw, _ehvhaps)
    _ozxllchd(_lpwbrs, _oqofaatp, _acmqoohzd, _tbklsxopv, _cgqzprh, _hxyghxuo, _uhjprvmdf, _ehvhaps)
    _pgkgptt(_lpwbrs, _oqofaatp, _acmqoohzd, _nwujba, _wyddcjqsg, _fduycpzwr, _ohftxb, _ehvhaps)
    if _tqxphfabb and int(_oqofaatp.min()) <= 0:
        raise RuntimeError("internal encoder missed a tile")
    return _lpwbrs, _oqofaatp


def _pulzuc(_lpwbrs, _oqofaatp, _acmqoohzd, _skzeql, _ehvhaps: int) -> None:
    if not np.any(_skzeql):
        return
    _tqxphfabb = _acmqoohzd.shape[1]
    _lpwbrs[_skzeql, 0] = _aolftdpb
    _jyybalp = _acmqoohzd[_skzeql]
    if _ehvhaps == 1:
        _lpwbrs[_skzeql, 1:1 + _tqxphfabb] = _jyybalp.astype(np.uint8)
        _oqofaatp[_skzeql] = 1 + _tqxphfabb
        return
    _vxuyuws = np.ascontiguousarray(_jyybalp, dtype="<u2").view(np.uint8).reshape(-1, _tqxphfabb * 2)
    _lpwbrs[_skzeql, 1:1 + _tqxphfabb * 2] = _vxuyuws
    _oqofaatp[_skzeql] = 1 + _tqxphfabb * 2


def _ozxllchd(_lpwbrs, _oqofaatp, _acmqoohzd, _tbklsxopv, _cgqzprh, _hxyghxuo, _uhjprvmdf, _ehvhaps: int) -> None:
    for _mcpvjybtu, op in ((1, _ljhzfwyhc), (2, _qpkxojtc), (3, _qnfyke)):
        _skzeql = _uhjprvmdf & (_hxyghxuo == _mcpvjybtu)
        if not np.any(_skzeql):
            continue
        _sloyfeabr = 1 << _mcpvjybtu
        _xbhejt = (_acmqoohzd.shape[1] * _mcpvjybtu + 7) // 8
        _cabeuld = _igjqhy(_cgqzprh[_skzeql], _mcpvjybtu, _xbhejt)
        _lpwbrs[_skzeql, 0] = op
        _mikybpi = _tbklsxopv[_skzeql, :_sloyfeabr]
        if _ehvhaps == 1:
            _lpwbrs[_skzeql, 1:1 + _sloyfeabr] = _mikybpi.astype(np.uint8)
            _lpwbrs[_skzeql, 1 + _sloyfeabr:1 + _sloyfeabr + _xbhejt] = _cabeuld
            _oqofaatp[_skzeql] = 1 + _sloyfeabr + _xbhejt
        else:
            _vxuyuws = np.ascontiguousarray(_mikybpi, dtype="<u2").view(np.uint8).reshape(-1, _sloyfeabr * 2)
            _lpwbrs[_skzeql, 1:1 + _sloyfeabr * 2] = _vxuyuws
            _lpwbrs[_skzeql, 1 + _sloyfeabr * 2:1 + _sloyfeabr * 2 + _xbhejt] = _cabeuld
            _oqofaatp[_skzeql] = 1 + _sloyfeabr * 2 + _xbhejt


def _pgkgptt(_lpwbrs, _oqofaatp, _acmqoohzd, _nwujba, _wyddcjqsg, _fduycpzwr, _ohftxb, _ehvhaps: int) -> None:
    _tqxphfabb = _acmqoohzd.shape[1]
    _xbhejt = (_tqxphfabb + 7) // 8
    if np.any(_ohftxb):
        _vfbnyd = _nwujba[_ohftxb]
        _bvuouyf = _acmqoohzd[_ohftxb]
        _irumxz = np.zeros((_vfbnyd.shape[0], _xbhejt), np.uint8)
        for _qfotiyyv in range(_tqxphfabb):
            _irumxz[:, _qfotiyyv >> 3] |= _vfbnyd[:, _qfotiyyv].astype(np.uint8) << (_qfotiyyv & 7)
        _uvwwtvc = np.zeros((_vfbnyd.shape[0], _lpwbrs.shape[1]), np.uint8)
        _uvwwtvc[:, 0] = _nbvcyrszk
        _uvwwtvc[:, 1:1 + _xbhejt] = _irumxz
        _ubiimmba, _evqquzgc = np.nonzero(_vfbnyd)
        if len(_ubiimmba):
            _frtxafkow = np.cumsum(_vfbnyd, axis=1)[_ubiimmba, _evqquzgc] - 1
            _jezsei = _bvuouyf[_ubiimmba, _evqquzgc]
            _ailkrkhbj = 1 + _xbhejt
            if _ehvhaps == 1:
                _uvwwtvc[_ubiimmba, _ailkrkhbj + _frtxafkow] = _jezsei.astype(np.uint8)
            else:
                _uvwwtvc[_ubiimmba, _ailkrkhbj + _frtxafkow * 2] = _jezsei & 255
                _uvwwtvc[_ubiimmba, _ailkrkhbj + _frtxafkow * 2 + 1] = (_jezsei >> 8) & 255
        _lpwbrs[_ohftxb] = _uvwwtvc
        _oqofaatp[_ohftxb] = (1 + _xbhejt + _wyddcjqsg[_ohftxb] * _ehvhaps).astype(np.uint16)
    if not np.any(_fduycpzwr):
        return
    _vfbnyd = _nwujba[_fduycpzwr]
    _bvuouyf = _acmqoohzd[_fduycpzwr]
    _uvwwtvc = np.zeros((_vfbnyd.shape[0], _lpwbrs.shape[1]), np.uint8)
    _uvwwtvc[:, 0] = _wltpszoc
    _uvwwtvc[:, 1] = _wyddcjqsg[_fduycpzwr].astype(np.uint8)
    _ubiimmba, _evqquzgc = np.nonzero(_vfbnyd)
    if len(_ubiimmba):
        _frtxafkow = np.cumsum(_vfbnyd, axis=1)[_ubiimmba, _evqquzgc] - 1
        _mjdabg = 1 + _ehvhaps
        _uvwwtvc[_ubiimmba, 2 + _frtxafkow * _mjdabg] = _evqquzgc.astype(np.uint8)
        _jezsei = _bvuouyf[_ubiimmba, _evqquzgc]
        if _ehvhaps == 1:
            _uvwwtvc[_ubiimmba, 3 + _frtxafkow * _mjdabg] = _jezsei.astype(np.uint8)
        else:
            _uvwwtvc[_ubiimmba, 3 + _frtxafkow * _mjdabg] = _jezsei & 255
            _uvwwtvc[_ubiimmba, 4 + _frtxafkow * _mjdabg] = (_jezsei >> 8) & 255
    _lpwbrs[_fduycpzwr] = _uvwwtvc
    _oqofaatp[_fduycpzwr] = (2 + _wyddcjqsg[_fduycpzwr] * (1 + _ehvhaps)).astype(np.uint16)


def _uhtzzygz(frames: np.ndarray, S: int, _ehvhaps: int, _znanqy: np.ndarray,
                  _akykmdgw: np.ndarray | None, _jebpkbt: int) -> tuple[bytearray, tuple]:
    _rygmly, _npwofh, _lrcrrpzmg = frames.shape
    _pynrdcu = (_lrcrrpzmg + S - 1) // S
    _geuanaavv = (_npwofh + S - 1) // S
    ntiles = _pynrdcu * _geuanaavv
    _tqxphfabb = S * S
    _kqiqlgupz = _akykmdgw[frames] if _ehvhaps == 1 else frames
    _cgdepa = _qxengg(_kqiqlgupz, S)
    _bmboczbig, _zdqppyeb = _tacgtmeu(_cgdepa, _pynrdcu)
    _fvdgme = _ltlpddpo((_bmboczbig & _yvzrmmmmd) != 0)
    _unjshnmv = _ltlpddpo((_bmboczbig & _ewqtuvxb) != 0)
    _iauczi = _ltlpddpo((_bmboczbig & _ijaenrl) != 0)
    _kpyqrygj = _ktqtqgwio((_bmboczbig & _umbgcgofd) != 0, _zdqppyeb)
    _mldehxg = []
    _jezsei = []
    _evqquzgc = []
    _wgqcxovdr = []
    _npepfazx = [0]
    _uzmcstl, _mmvmtyh, _sclnyibid, _purxhel = _mldehxg.append, _jezsei.append, _evqquzgc.append, _wgqcxovdr.append
    for f in range(_rygmly):
        _ukldmm = memoryview(_fvdgme[f])
        _klbgfmf = memoryview(_unjshnmv[f])
        _fgjujq = memoryview(_iauczi[f])
        _knirbjjlp = memoryview(_kpyqrygj[f])
        _vjolnnvcf = memoryview(_zdqppyeb[f])
        _ailkrkhbj = f * ntiles
        _njvjnbjx = f > 0
        t = 0
        while t < ntiles:
            _poewph = _ukldmm[t] if _njvjnbjx else 0
            _mtoruy = _klbgfmf[t]
            _ibzwfn = _fgjujq[t]
            _wnuekdv = _knirbjjlp[t]
            _cemsbmaj = _poewph
            _tgpfsgbmq = 0 if _poewph else -1
            if _mtoruy > _cemsbmaj:
                _cemsbmaj, _tgpfsgbmq = _mtoruy, 1
            if _ibzwfn > _cemsbmaj:
                _cemsbmaj, _tgpfsgbmq = _ibzwfn, 2
            if _wnuekdv > _cemsbmaj:
                _cemsbmaj, _tgpfsgbmq = _wnuekdv, 3
            if _tgpfsgbmq >= 0 and _cemsbmaj:
                _uzmcstl(_tgpfsgbmq)
                _mmvmtyh(_cemsbmaj)
                _sclnyibid(_vjolnnvcf[t] if _tgpfsgbmq == 3 else 0)
                t += _cemsbmaj
            else:
                _uzmcstl(4)
                _mmvmtyh(_ailkrkhbj + t)
                _sclnyibid(0)
                _purxhel(_ailkrkhbj + t)
                t += 1
        _npepfazx.append(len(_mldehxg))
    _inhepp = np.asarray(_wgqcxovdr, np.int32) if _wgqcxovdr else np.zeros(0, np.int32)
    _tklikt = _cgdepa.reshape(_rygmly * ntiles, _tqxphfabb)
    if _inhepp.size:
        _crybazehs = _tklikt[_inhepp]
        _zjxjnig = np.zeros_like(_crybazehs)
        _yjjisi = _inhepp >= ntiles
        if np.any(_yjjisi):
            _zjxjnig[_yjjisi] = _tklikt[_inhepp[_yjjisi] - ntiles]
        _lpwbrs, _oqofaatp = _qereqqaoy(
            _crybazehs, _zjxjnig, _yjjisi, _ehvhaps,
            _znanqy if _ehvhaps == 1 else None,
            None,
        )
        _frtxafkow = np.empty(_rygmly * ntiles, np.int32)
        _frtxafkow[_inhepp] = np.arange(_inhepp.size, dtype=np.int32)
    else:
        _lpwbrs = np.zeros((0, 1), np.uint8)
        _oqofaatp = np.zeros(0, np.uint16)
        _frtxafkow = None

    _ctekiux = bytearray()
    _ctekiux += b"EFC1"
    _ctekiux.append(1)
    _ctekiux.append(_bhbrejner if _ehvhaps == 2 else 0)
    _ctekiux.append(S)
    _ctekiux.append(0)
    _dmokcvhnc(_ctekiux, _lrcrrpzmg)
    _dmokcvhnc(_ctekiux, _npwofh)
    _dmokcvhnc(_ctekiux, _pynrdcu * S)
    _dmokcvhnc(_ctekiux, _geuanaavv * S)
    _dmokcvhnc(_ctekiux, _rygmly)
    _dmokcvhnc(_ctekiux, 0 if _ehvhaps == 2 else len(_znanqy))
    if _ehvhaps == 1:
        for _tseapbpi in _znanqy:
            _dmokcvhnc(_ctekiux, int(_tseapbpi))
    _pvuncih = len(_ctekiux)
    _ctekiux.extend(b"\x00" * (_rygmly * 9))
    _zncbwpgl = len(_ctekiux)
    for f in range(_rygmly):
        _hncubpr = len(_ctekiux)
        if f == 0 and _jebpkbt >= 0:
            _ctekiux.append(_pvrnyko)
            _ctekiux.append(_jebpkbt)
        for _qkgylznaz in range(_npepfazx[f], _npepfazx[f + 1]):
            _tgpfsgbmq = _mldehxg[_qkgylznaz]
            _jwakiinfs = _jezsei[_qkgylznaz]
            if _tgpfsgbmq == 0:
                _ctekiux.append(_cfomrienr)
                _fvhfwnqmk(_ctekiux, _jwakiinfs)
            elif _tgpfsgbmq == 1:
                _ctekiux.append(_yjexhmm)
                _fvhfwnqmk(_ctekiux, _jwakiinfs)
            elif _tgpfsgbmq == 2:
                _ctekiux.append(_ldrwcsb)
                _fvhfwnqmk(_ctekiux, _jwakiinfs)
            elif _tgpfsgbmq == 3:
                _ctekiux.append(_wnlvmhec)
                _fvhfwnqmk(_ctekiux, _jwakiinfs)
                if _ehvhaps == 1:
                    _ctekiux.append(_evqquzgc[_qkgylznaz] & 255)
                else:
                    _dmokcvhnc(_ctekiux, _evqquzgc[_qkgylznaz])
            else:
                _irgfwz = int(_frtxafkow[_jwakiinfs])
                _ctekiux.extend(_lpwbrs[_irgfwz, :int(_oqofaatp[_irgfwz])])
        _qwaanxhsj = _hncubpr - _zncbwpgl
        _actxwdg = len(_ctekiux) - _hncubpr
        _ihztaarjo = _pvuncih + f * 9
        _ctekiux[_ihztaarjo] = 1 if f else 0
        _vjzdyew(_ctekiux, _ihztaarjo + 1, _qwaanxhsj)
        _vjzdyew(_ctekiux, _ihztaarjo + 5, _actxwdg)
    return _ctekiux, (_cgdepa, _fvdgme, _unjshnmv, _iauczi, _kpyqrygj, _zdqppyeb)


def _omxcxffea(blob: bytearray) -> bytes:
    _rygmly = blob[16] | (blob[17] << 8)
    pal = blob[18] | (blob[19] << 8)
    _foowyish = 20 + pal * 2 + _rygmly * 9
    _vxuyuws = bytes(blob[_foowyish:])
    _hmmuonja = zlib.compressobj(9, zlib.DEFLATED, -15, 9)
    _waabewu = _hmmuonja.compress(_vxuyuws) + _hmmuonja.flush()
    if not _waabewu or _foowyish + 4 + len(_waabewu) >= len(blob):
        return bytes(blob)
    _mfhfby = bytearray(blob[:_foowyish])
    _mfhfby[5] |= _emubcrdl
    _txaetjsn = len(_vxuyuws)
    return bytes(_mfhfby + bytes((_txaetjsn & 255, (_txaetjsn >> 8) & 255, (_txaetjsn >> 16) & 255, (_txaetjsn >> 24) & 255)) + _waabewu)


def _eieohxdm(_txaetjsn: int) -> bytes:
    return bytes((_txaetjsn & 255, (_txaetjsn >> 8) & 255, (_txaetjsn >> 16) & 255, (_txaetjsn >> 24) & 255))


def _qlflyhrr(_vxuyuws: bytes) -> bytes:
    if not _vxuyuws:
        return _eieohxdm(0) + _eieohxdm(0)
    _hmmuonja = zlib.compressobj(9, zlib.DEFLATED, -15, 9)
    _waabewu = _hmmuonja.compress(_vxuyuws) + _hmmuonja.flush()
    if _waabewu and len(_waabewu) < len(_vxuyuws):
        return _eieohxdm(len(_vxuyuws)) + _eieohxdm(len(_waabewu)) + _waabewu
    return _eieohxdm(len(_vxuyuws)) + _eieohxdm(0) + _vxuyuws


def _sozuett(_lpwbrs: bytes, _bnwyzps: bool):
    if not _bnwyzps:
        if len(_lpwbrs) < 8:
            raise ValueError("truncated predictor planes")
        _uevzim = int.from_bytes(_lpwbrs[0:4], "little")
        _byqmuz = int.from_bytes(_lpwbrs[4:8], "little")
        _ailkrkhbj = 8
        if len(_lpwbrs) < _ailkrkhbj + _uevzim + _byqmuz:
            raise ValueError("truncated predictor planes")
        modes = _lpwbrs[_ailkrkhbj:_ailkrkhbj + _uevzim]
        lits = _lpwbrs[_ailkrkhbj + _uevzim:_ailkrkhbj + _uevzim + _byqmuz]
        return _lpwbrs[_ailkrkhbj + _uevzim + _byqmuz:], modes, lits

    def _jfnbkans(_qfotiyyv):
        if _qfotiyyv + 8 > len(_lpwbrs):
            raise ValueError("truncated predictor plane")
        _vxuyuws = int.from_bytes(_lpwbrs[_qfotiyyv:_qfotiyyv + 4], "little")
        _ujpbref = int.from_bytes(_lpwbrs[_qfotiyyv + 4:_qfotiyyv + 8], "little")
        _qfotiyyv += 8
        if _ujpbref:
            if _qfotiyyv + _ujpbref > len(_lpwbrs):
                raise ValueError("truncated predictor plane")
            _uwjeui = zlib.decompress(_lpwbrs[_qfotiyyv:_qfotiyyv + _ujpbref], -15)
            if len(_uwjeui) != _vxuyuws:
                raise ValueError("predictor plane length mismatch")
            return _uwjeui, _qfotiyyv + _ujpbref
        if _qfotiyyv + _vxuyuws > len(_lpwbrs):
            raise ValueError("truncated predictor plane")
        return _lpwbrs[_qfotiyyv:_qfotiyyv + _vxuyuws], _qfotiyyv + _vxuyuws

    _tyvbzqrtm, _qfotiyyv = _jfnbkans(0)
    modes, _qfotiyyv = _jfnbkans(_qfotiyyv)
    lits, _mzwygp = _jfnbkans(_qfotiyyv)
    return _tyvbzqrtm, modes, lits


def _irnebxlo(_blkebgi: np.ndarray, _wcsjfna: int, _oaeitxma: int) -> np.ndarray:
    _npwofh, _lrcrrpzmg = _blkebgi.shape
    if _npwofh == _wcsjfna and _lrcrrpzmg == _oaeitxma:
        return _blkebgi
    _waabewu = np.empty((_wcsjfna, _oaeitxma), _blkebgi.dtype)
    _waabewu[:_npwofh, :_lrcrrpzmg] = _blkebgi
    if _lrcrrpzmg < _oaeitxma:
        _waabewu[:_npwofh, _lrcrrpzmg:] = _blkebgi[:, _lrcrrpzmg - 1:_lrcrrpzmg]
    if _npwofh < _wcsjfna:
        _waabewu[_npwofh:, :] = _waabewu[_npwofh - 1:_npwofh, :]
    return _waabewu


def _mxzhgqp(frames: np.ndarray, _ehvhaps: int, _znanqy: np.ndarray, _akykmdgw, _jebpkbt: int,
                 _rrgxcbxno: bytearray, run_cache: tuple | None = None) -> bytes:

    _rygmly, _npwofh, _lrcrrpzmg = frames.shape
    _ogfeyczzu = 4
    _pynrdcu = (_lrcrrpzmg + _ogfeyczzu - 1) // _ogfeyczzu
    _geuanaavv = (_npwofh + _ogfeyczzu - 1) // _ogfeyczzu
    _nialijbw = 0 if _ehvhaps == 2 else len(_znanqy)
    _foowyish = 20 + _nialijbw * 2 + _rygmly * 9
    _kuhpqhrh = 20 + _nialijbw * 2
    _pjzzfvz = int.from_bytes(_rrgxcbxno[_kuhpqhrh + 5:_kuhpqhrh + 9], "little")
    _tyvbzqrtm = bytearray(_rrgxcbxno[_foowyish:_foowyish + _pjzzfvz])
    _zztcqgmy = [0]
    _wyethkko = [_pjzzfvz]
    ntiles = _pynrdcu * _geuanaavv
    if run_cache is not None:
        _cgdepa, _fvdgme, _unjshnmv, _iauczi, _kpyqrygj, _zdqppyeb = run_cache
    else:
        _dutwtl = _akykmdgw[frames] if _ehvhaps == 1 else frames
        _cgdepa = _qxengg(_dutwtl, _ogfeyczzu)
        _bmboczbig, _zdqppyeb = _tacgtmeu(_cgdepa, _pynrdcu)
        _fvdgme = _ltlpddpo((_bmboczbig & _yvzrmmmmd) != 0)
        _unjshnmv = _ltlpddpo((_bmboczbig & _ewqtuvxb) != 0)
        _iauczi = _ltlpddpo((_bmboczbig & _ijaenrl) != 0)
        _kpyqrygj = _ktqtqgwio((_bmboczbig & _umbgcgofd) != 0, _zdqppyeb)
    modes = bytearray()
    lits = bytearray()
    _rtywytu = (np.arange(16, dtype=np.uint32) * 2)[None, :]
    for f in range(1, _rygmly):
        _kgkwje = len(_tyvbzqrtm)
        _ukldmm = _fvdgme[f]
        if int(_ukldmm[0]) == ntiles:
            _tyvbzqrtm.append(_cfomrienr)
            _fvhfwnqmk(_tyvbzqrtm, ntiles)
            _zztcqgmy.append(_kgkwje)
            _wyethkko.append(len(_tyvbzqrtm) - _kgkwje)
            continue
        _klbgfmf = _unjshnmv[f]
        _fgjujq = _iauczi[f]
        _knirbjjlp = _kpyqrygj[f]
        _vjolnnvcf = _zdqppyeb[f]
        t = 0
        _nrqfmuho = 0
        _lskqeo = []
        _udigmo = _lskqeo.append
        while t < ntiles:
            _poewph = int(_ukldmm[t])
            _mtoruy = int(_klbgfmf[t])
            _ibzwfn = int(_fgjujq[t])
            _wnuekdv = int(_knirbjjlp[t])
            _cemsbmaj = _poewph
            _tgpfsgbmq = 0 if _poewph else -1
            if _mtoruy >= 2 and _mtoruy > _cemsbmaj:
                _cemsbmaj, _tgpfsgbmq = _mtoruy, 1
            if _ibzwfn >= 2 and _ibzwfn > _cemsbmaj:
                _cemsbmaj, _tgpfsgbmq = _ibzwfn, 2
            if _wnuekdv >= 2 and _wnuekdv > _cemsbmaj:
                _cemsbmaj, _tgpfsgbmq = _wnuekdv, 3
            if _tgpfsgbmq >= 0 and _cemsbmaj > 0:
                if _nrqfmuho == 1:
                    _tyvbzqrtm.append(_ipwvcb)
                    _nrqfmuho = 0
                elif _nrqfmuho >= 2:
                    _tyvbzqrtm.append(_usvojwmv)
                    _fvhfwnqmk(_tyvbzqrtm, _nrqfmuho)
                    _nrqfmuho = 0
                if _tgpfsgbmq == 0:
                    _tyvbzqrtm.append(_cfomrienr)
                    _fvhfwnqmk(_tyvbzqrtm, _cemsbmaj)
                elif _tgpfsgbmq == 1:
                    _tyvbzqrtm.append(_yjexhmm)
                    _fvhfwnqmk(_tyvbzqrtm, _cemsbmaj)
                elif _tgpfsgbmq == 2:
                    _tyvbzqrtm.append(_ldrwcsb)
                    _fvhfwnqmk(_tyvbzqrtm, _cemsbmaj)
                else:
                    _tyvbzqrtm.append(_wnlvmhec)
                    _fvhfwnqmk(_tyvbzqrtm, _cemsbmaj)
                    _tseapbpi = int(_vjolnnvcf[t])
                    if _ehvhaps == 1:
                        _tyvbzqrtm.append(_tseapbpi & 255)
                    else:
                        _dmokcvhnc(_tyvbzqrtm, _tseapbpi)
                t += _cemsbmaj
                continue
            _nrqfmuho += 1
            _udigmo(t)
            t += 1
        if _nrqfmuho == 1:
            _tyvbzqrtm.append(_ipwvcb)
        elif _nrqfmuho >= 2:
            _tyvbzqrtm.append(_usvojwmv)
            _fvhfwnqmk(_tyvbzqrtm, _nrqfmuho)
        if _lskqeo:
            _amznwh = np.asarray(_lskqeo, dtype=np.int32)
            _vagcuj = _cgdepa[f, _amznwh]
            _vrzujg = _cgdepa[f - 1, _amznwh]
            _tdsehfyo = np.full(_vagcuj.shape, 3, dtype=np.uint8)
            _tdsehfyo[_vagcuj == _vrzujg] = 2
            _bjvxmlkof = np.zeros(_vagcuj.shape, dtype=np.bool_)
            _bjvxmlkof[:, 4:] = _vagcuj[:, 4:] == _vagcuj[:, :-4]
            _ejsgkcm = _amznwh >= _pynrdcu
            if np.any(_ejsgkcm):
                _bjvxmlkof[_ejsgkcm, :4] = _vagcuj[_ejsgkcm, :4] == _cgdepa[f, _amznwh[_ejsgkcm] - _pynrdcu, 12:]
            _tdsehfyo[_bjvxmlkof] = 1
            _acicln = np.zeros(_vagcuj.shape, dtype=np.bool_)
            _acicln[:, 1:4] = _vagcuj[:, 1:4] == _vagcuj[:, 0:3]
            _acicln[:, 5:8] = _vagcuj[:, 5:8] == _vagcuj[:, 4:7]
            _acicln[:, 9:12] = _vagcuj[:, 9:12] == _vagcuj[:, 8:11]
            _acicln[:, 13:16] = _vagcuj[:, 13:16] == _vagcuj[:, 12:15]
            _ixigohfh = (_amznwh % _pynrdcu) != 0
            if np.any(_ixigohfh):
                _acicln[_ixigohfh, ::4] = _vagcuj[_ixigohfh, ::4] == _cgdepa[f, _amznwh[_ixigohfh] - 1][:, 3::4]
            _tdsehfyo[_acicln] = 0
            _qauzlqknx = np.all(_acicln.reshape(-1, 4, 4), axis=2)
            _qldsorg = (~_qauzlqknx) & np.all(_bjvxmlkof.reshape(-1, 4, 4), axis=2)
            _gvfmqydxt = (~_qauzlqknx) & (~_qldsorg) & np.all((_vagcuj == _vrzujg).reshape(-1, 4, 4), axis=2)
            _zegmzrft = _tdsehfyo.reshape(-1, 4, 4)
            _zegmzrft[_qldsorg] = 1
            _zegmzrft[_gvfmqydxt] = 2
            _orbuaurvh = np.bitwise_or.reduce(_tdsehfyo.astype(np.uint32) << _rtywytu, axis=1)
            modes.extend(_orbuaurvh.astype("<u4").tobytes())
            _buecxk = _vagcuj[_tdsehfyo == 3]
            if _buecxk.size:
                if _ehvhaps == 1:
                    lits.extend(_buecxk.astype(np.uint8).tobytes())
                else:
                    lits.extend(_buecxk.astype("<u2").tobytes())
        _zztcqgmy.append(_kgkwje)
        _wyethkko.append(len(_tyvbzqrtm) - _kgkwje)
    _hqqhuzdu = bytearray(_rrgxcbxno[:_foowyish])
    _hqqhuzdu[5] |= _qgbcnn | _emubcrdl
    for f in range(_rygmly):
        _joqvfil = _kuhpqhrh + f * 9
        _hqqhuzdu[_joqvfil] = 0 if f == 0 else 1
        _vjzdyew(_hqqhuzdu, _joqvfil + 1, _zztcqgmy[f])
        _vjzdyew(_hqqhuzdu, _joqvfil + 5, _wyethkko[f])
    return bytes(_hqqhuzdu) + _qlflyhrr(bytes(_tyvbzqrtm)) + _qlflyhrr(bytes(modes)) + _qlflyhrr(bytes(lits))


def dither_hold(frames: np.ndarray, color_key: int | None = None) -> np.ndarray:

    _kqiqlgupz = np.ascontiguousarray(frames, dtype="<u2")
    _rygmly, _npwofh, _lrcrrpzmg = _kqiqlgupz.shape
    _gazjxqcgp = _kqiqlgupz.copy()
    if _rygmly <= 1:
        return _gazjxqcgp

    def _abaslj(_axytzuca: np.ndarray) -> np.ndarray:
        _yuujpd = np.pad(_axytzuca, 1, mode="edge")
        _txaetjsn = np.stack([_yuujpd[_tembga:_tembga + _npwofh, _dtptfhpn:_dtptfhpn + _lrcrrpzmg] for _tembga in range(3) for _dtptfhpn in range(3)], 0)
        _txaetjsn.sort(axis=0)
        return _txaetjsn[4]

    _tqlfhkgi = _abaslj(_kqiqlgupz[0])
    for _qfotiyyv in range(1, _rygmly):
        _eeqvdxw = _abaslj(_kqiqlgupz[_qfotiyyv])
        _ojyrueypl = _eeqvdxw == _tqlfhkgi
        if color_key is not None:
            _mpyzzz = np.uint16(color_key)
            _ojyrueypl &= _kqiqlgupz[_qfotiyyv] != _mpyzzz
            _ojyrueypl &= _gazjxqcgp[_qfotiyyv - 1] != _mpyzzz
        _gazjxqcgp[_qfotiyyv][_ojyrueypl] = _gazjxqcgp[_qfotiyyv - 1][_ojyrueypl]
        _tqlfhkgi = _eeqvdxw
    return _gazjxqcgp


def encode_frames(frames: np.ndarray, tile: int = 4, color_key: int | None = None,
                  compress: bool = True, legacy: bool = False, hold: bool = False) -> bytes:

    frames = np.ascontiguousarray(frames, dtype="<u2")
    if frames.ndim != 3:
        raise ValueError("frames must be (count, height, width)")
    if hold:
        frames = dither_hold(frames, color_key)
    _rygmly, _npwofh, _lrcrrpzmg = (int(frames.shape[0]), int(frames.shape[1]), int(frames.shape[2]))
    if _rygmly <= 0 or _npwofh <= 0 or _lrcrrpzmg <= 0:
        raise ValueError("bad geometry")
    _ezdlufu, _gklxpaunh = np.unique(frames.reshape(-1), return_index=True)
    if _ezdlufu.size <= 256:
        _ehvhaps = 1
        _znanqy = _ezdlufu[np.argsort(_gklxpaunh)].astype("<u2")
        _akykmdgw = np.full(65536, -1, np.int16)
        _akykmdgw[_znanqy] = np.arange(_znanqy.size, dtype=np.int16)
    else:
        _ehvhaps = 2
        _znanqy = np.empty(0, np.uint16)
        _akykmdgw = None
    _jebpkbt = -1
    if _ehvhaps == 1 and color_key is not None and 0 <= int(color_key) <= 65535 and int(_akykmdgw[int(color_key)]) >= 0:
        _jebpkbt = int(_akykmdgw[int(color_key)])
    modes = (4, 8) if tile == 0 else (tile,)
    _cemsbmaj = None
    _ykxpejxtu = None
    _uhcsqyev = None
    for S in modes:
        if S not in (4, 8):
            raise ValueError("tile must be 4, 8, or 0")
        blob, run_cache = _uhtzzygz(frames, S, _ehvhaps, _znanqy, _akykmdgw, _jebpkbt)
        _vxuyuws = bytes(blob)
        if _cemsbmaj is None or len(_vxuyuws) < len(_cemsbmaj):
            _cemsbmaj = _vxuyuws
        if S == 4:
            _ykxpejxtu = blob
            _uhcsqyev = run_cache
    if compress:
        _cemsbmaj = _omxcxffea(bytearray(_cemsbmaj))
        if 4 in modes and _ykxpejxtu is not None and not legacy:
            _nualgj = _mxzhgqp(frames, _ehvhaps, _znanqy, _akykmdgw, _jebpkbt, _ykxpejxtu, _uhcsqyev)
            if len(_nualgj) < len(_cemsbmaj):
                _cemsbmaj = _nualgj
    if _ehvhaps == 2 and color_key is not None:
        _wjboffi = bytearray(_cemsbmaj)
        _wjboffi[7] = 1
        _cemsbmaj = bytes(_wjboffi)
    return _cemsbmaj


def _qhwqirgoe(_aburltus, _qfotiyyv: int, _ehvhaps: int, pal) -> tuple[int, int]:
    if _ehvhaps == 1:
        return int(pal[_aburltus[_qfotiyyv]]), _qfotiyyv + 1
    return _aburltus[_qfotiyyv] | (_aburltus[_qfotiyyv + 1] << 8), _qfotiyyv + 2


def _tayzefe(_tklikt, _thmuwvrp, _wgvpjw, _imggcscex, _vprmqjwgh, _gwxuemlb):
    _tseapbpi = (_wgvpjw, _imggcscex)
    _tklikt[_thmuwvrp] = _tseapbpi[_vprmqjwgh & 1]
    _tklikt[_thmuwvrp + 1] = _tseapbpi[(_vprmqjwgh >> 1) & 1]
    _tklikt[_thmuwvrp + 2] = _tseapbpi[(_vprmqjwgh >> 2) & 1]
    _tklikt[_thmuwvrp + 3] = _tseapbpi[(_vprmqjwgh >> 3) & 1]
    _tklikt[_thmuwvrp + 4] = _tseapbpi[(_vprmqjwgh >> 4) & 1]
    _tklikt[_thmuwvrp + 5] = _tseapbpi[(_vprmqjwgh >> 5) & 1]
    _tklikt[_thmuwvrp + 6] = _tseapbpi[(_vprmqjwgh >> 6) & 1]
    _tklikt[_thmuwvrp + 7] = _tseapbpi[(_vprmqjwgh >> 7) & 1]
    _tklikt[_thmuwvrp + 8] = _tseapbpi[_gwxuemlb & 1]
    _tklikt[_thmuwvrp + 9] = _tseapbpi[(_gwxuemlb >> 1) & 1]
    _tklikt[_thmuwvrp + 10] = _tseapbpi[(_gwxuemlb >> 2) & 1]
    _tklikt[_thmuwvrp + 11] = _tseapbpi[(_gwxuemlb >> 3) & 1]
    _tklikt[_thmuwvrp + 12] = _tseapbpi[(_gwxuemlb >> 4) & 1]
    _tklikt[_thmuwvrp + 13] = _tseapbpi[(_gwxuemlb >> 5) & 1]
    _tklikt[_thmuwvrp + 14] = _tseapbpi[(_gwxuemlb >> 6) & 1]
    _tklikt[_thmuwvrp + 15] = _tseapbpi[(_gwxuemlb >> 7) & 1]


def _txdrbkvqq(_tklikt, _thmuwvrp, _tseapbpi, _vprmqjwgh, _gwxuemlb, _acuxinf, _cvmqvj):
    _tklikt[_thmuwvrp] = _tseapbpi[_vprmqjwgh & 3]
    _tklikt[_thmuwvrp + 1] = _tseapbpi[(_vprmqjwgh >> 2) & 3]
    _tklikt[_thmuwvrp + 2] = _tseapbpi[(_vprmqjwgh >> 4) & 3]
    _tklikt[_thmuwvrp + 3] = _tseapbpi[(_vprmqjwgh >> 6) & 3]
    _tklikt[_thmuwvrp + 4] = _tseapbpi[_gwxuemlb & 3]
    _tklikt[_thmuwvrp + 5] = _tseapbpi[(_gwxuemlb >> 2) & 3]
    _tklikt[_thmuwvrp + 6] = _tseapbpi[(_gwxuemlb >> 4) & 3]
    _tklikt[_thmuwvrp + 7] = _tseapbpi[(_gwxuemlb >> 6) & 3]
    _tklikt[_thmuwvrp + 8] = _tseapbpi[_acuxinf & 3]
    _tklikt[_thmuwvrp + 9] = _tseapbpi[(_acuxinf >> 2) & 3]
    _tklikt[_thmuwvrp + 10] = _tseapbpi[(_acuxinf >> 4) & 3]
    _tklikt[_thmuwvrp + 11] = _tseapbpi[(_acuxinf >> 6) & 3]
    _tklikt[_thmuwvrp + 12] = _tseapbpi[_cvmqvj & 3]
    _tklikt[_thmuwvrp + 13] = _tseapbpi[(_cvmqvj >> 2) & 3]
    _tklikt[_thmuwvrp + 14] = _tseapbpi[(_cvmqvj >> 4) & 3]
    _tklikt[_thmuwvrp + 15] = _tseapbpi[(_cvmqvj >> 6) & 3]


def _zydrbhgib(_tklikt, _thmuwvrp, _tseapbpi, _thcido):
    _tklikt[_thmuwvrp] = _tseapbpi[_thcido & 7]
    _tklikt[_thmuwvrp + 1] = _tseapbpi[(_thcido >> 3) & 7]
    _tklikt[_thmuwvrp + 2] = _tseapbpi[(_thcido >> 6) & 7]
    _tklikt[_thmuwvrp + 3] = _tseapbpi[(_thcido >> 9) & 7]
    _tklikt[_thmuwvrp + 4] = _tseapbpi[(_thcido >> 12) & 7]
    _tklikt[_thmuwvrp + 5] = _tseapbpi[(_thcido >> 15) & 7]
    _tklikt[_thmuwvrp + 6] = _tseapbpi[(_thcido >> 18) & 7]
    _tklikt[_thmuwvrp + 7] = _tseapbpi[(_thcido >> 21) & 7]
    _tklikt[_thmuwvrp + 8] = _tseapbpi[(_thcido >> 24) & 7]
    _tklikt[_thmuwvrp + 9] = _tseapbpi[(_thcido >> 27) & 7]
    _tklikt[_thmuwvrp + 10] = _tseapbpi[(_thcido >> 30) & 7]
    _tklikt[_thmuwvrp + 11] = _tseapbpi[(_thcido >> 33) & 7]
    _tklikt[_thmuwvrp + 12] = _tseapbpi[(_thcido >> 36) & 7]
    _tklikt[_thmuwvrp + 13] = _tseapbpi[(_thcido >> 39) & 7]
    _tklikt[_thmuwvrp + 14] = _tseapbpi[(_thcido >> 42) & 7]
    _tklikt[_thmuwvrp + 15] = _tseapbpi[(_thcido >> 45) & 7]


def _wfqagqlew(_zbmxrm: bytes, _lhpbwkwnl, pal: np.ndarray, _ehvhaps: int, _lrcrrpzmg: int, _npwofh: int,
               modes: bytes | None = None, lits: bytes | None = None):

    S = 4
    _pynrdcu = (_lrcrrpzmg + S - 1) // S
    _geuanaavv = (_npwofh + S - 1) // S
    ntiles = _pynrdcu * _geuanaavv
    _rygmly = len(_lhpbwkwnl)
    _waabewu = np.empty((_rygmly, _npwofh, _lrcrrpzmg), np.uint16)
    _acmqoohzd = np.zeros((ntiles, 16), np.uint16)
    _tklikt = memoryview(_acmqoohzd).cast("B").cast("H")
    _aburltus = memoryview(_zbmxrm)
    _kytqpjtx = tuple(int(_txaetjsn) for _txaetjsn in pal) if _ehvhaps == 1 else ()
    color_key = None
    _mtscsfe = _ehvhaps == 1
    _segltpfe = memoryview(modes) if modes is not None else None
    _hoytyofzp = memoryview(lits) if lits is not None else None
    _zhweod = 0
    _dcelnlczo = 0
    for f, (_qwaanxhsj, _actxwdg) in enumerate(_lhpbwkwnl):
        _yuujpd = _qwaanxhsj
        _xdcfkgfu = _qwaanxhsj + _actxwdg
        if _yuujpd < _xdcfkgfu and _aburltus[_yuujpd] == _pvrnyko:
            if not _mtscsfe or _yuujpd + 1 >= _xdcfkgfu or _aburltus[_yuujpd + 1] >= len(_kytqpjtx):
                raise ValueError("bad color-key opcode")
            color_key = _kytqpjtx[_aburltus[_yuujpd + 1]]
            _yuujpd += 2
        t = 0
        while _yuujpd < _xdcfkgfu and t < ntiles:
            op = _aburltus[_yuujpd]
            _yuujpd += 1
            if op == _wnlvmhec:
                _dhjxmqhz, _yuujpd = _glkcxlakr(_aburltus, _yuujpd)
                _tseapbpi, _yuujpd = _qhwqirgoe(_aburltus, _yuujpd, _ehvhaps, _kytqpjtx if _mtscsfe else pal)
                _acmqoohzd[t:t + _dhjxmqhz] = _tseapbpi
                t += _dhjxmqhz
            elif op == _cfomrienr:
                _dhjxmqhz, _yuujpd = _glkcxlakr(_aburltus, _yuujpd)
                t += _dhjxmqhz
            elif op == _yjexhmm:
                _dhjxmqhz, _yuujpd = _glkcxlakr(_aburltus, _yuujpd)
                if t > 0 and _dhjxmqhz:
                    _acmqoohzd[t:t + _dhjxmqhz] = _acmqoohzd[t - 1]
                t += _dhjxmqhz
            elif op == _ldrwcsb:
                _dhjxmqhz, _yuujpd = _glkcxlakr(_aburltus, _yuujpd)
                if t >= _pynrdcu and _dhjxmqhz:
                    if _dhjxmqhz <= _pynrdcu:
                        _acmqoohzd[t:t + _dhjxmqhz] = _acmqoohzd[t - _pynrdcu:t - _pynrdcu + _dhjxmqhz]
                    else:
                        _kqiqlgupz = _acmqoohzd[t - _pynrdcu:t]
                        _inpoatn = (_dhjxmqhz + _pynrdcu - 1) // _pynrdcu
                        _acmqoohzd[t:t + _dhjxmqhz] = np.tile(_kqiqlgupz, (_inpoatn, 1))[:_dhjxmqhz]
                t += _dhjxmqhz
            elif op == _aolftdpb:
                _thmuwvrp = t * 16
                if _mtscsfe:
                    for _qfotiyyv in range(16):
                        _tklikt[_thmuwvrp + _qfotiyyv] = _kytqpjtx[_aburltus[_yuujpd]]
                        _yuujpd += 1
                else:
                    for _qfotiyyv in range(16):
                        _tklikt[_thmuwvrp + _qfotiyyv] = _aburltus[_yuujpd] | (_aburltus[_yuujpd + 1] << 8)
                        _yuujpd += 2
                t += 1
            elif op == _ljhzfwyhc:
                if _mtscsfe:
                    _owamkqtjq = _kytqpjtx[_aburltus[_yuujpd]]
                    _qphodvu = _kytqpjtx[_aburltus[_yuujpd + 1]]
                    _yuujpd += 2
                else:
                    _owamkqtjq = _aburltus[_yuujpd] | (_aburltus[_yuujpd + 1] << 8)
                    _yuujpd += 2
                    _qphodvu = _aburltus[_yuujpd] | (_aburltus[_yuujpd + 1] << 8)
                    _yuujpd += 2
                _tayzefe(_tklikt, t * 16, _owamkqtjq, _qphodvu, _aburltus[_yuujpd], _aburltus[_yuujpd + 1])
                _yuujpd += 2
                t += 1
            elif op == _qpkxojtc:
                if _mtscsfe:
                    _wgvpjw, _imggcscex, _mjxenlmkd, _xjilcm = _kytqpjtx[_aburltus[_yuujpd]], _kytqpjtx[_aburltus[_yuujpd + 1]], _kytqpjtx[_aburltus[_yuujpd + 2]], _kytqpjtx[_aburltus[_yuujpd + 3]]
                    _yuujpd += 4
                else:
                    _wgvpjw = _aburltus[_yuujpd] | (_aburltus[_yuujpd + 1] << 8)
                    _imggcscex = _aburltus[_yuujpd + 2] | (_aburltus[_yuujpd + 3] << 8)
                    _mjxenlmkd = _aburltus[_yuujpd + 4] | (_aburltus[_yuujpd + 5] << 8)
                    _xjilcm = _aburltus[_yuujpd + 6] | (_aburltus[_yuujpd + 7] << 8)
                    _yuujpd += 8
                _txdrbkvqq(_tklikt, t * 16, (_wgvpjw, _imggcscex, _mjxenlmkd, _xjilcm), _aburltus[_yuujpd], _aburltus[_yuujpd + 1], _aburltus[_yuujpd + 2], _aburltus[_yuujpd + 3])
                _yuujpd += 4
                t += 1
            elif op == _qnfyke:
                if _mtscsfe:
                    _evqquzgc = tuple(_kytqpjtx[_aburltus[_yuujpd + _qfotiyyv]] for _qfotiyyv in range(8))
                    _yuujpd += 8
                else:
                    _evqquzgc = tuple(_aburltus[_yuujpd + 2 * _qfotiyyv] | (_aburltus[_yuujpd + 2 * _qfotiyyv + 1] << 8) for _qfotiyyv in range(8))
                    _yuujpd += 16
                _thcido = int.from_bytes(_aburltus[_yuujpd:_yuujpd + 6], "little")
                _zydrbhgib(_tklikt, t * 16, _evqquzgc, _thcido)
                _yuujpd += 6
                t += 1
            elif op == _wltpszoc:
                _eljfqfc = _aburltus[_yuujpd]
                _yuujpd += 1
                _thmuwvrp = t * 16
                for _nzukczx in range(_eljfqfc):
                    _pwzfps = _aburltus[_yuujpd]
                    _yuujpd += 1
                    _tseapbpi, _yuujpd = _qhwqirgoe(_aburltus, _yuujpd, _ehvhaps, _kytqpjtx if _mtscsfe else pal)
                    _tklikt[_thmuwvrp + _pwzfps] = _tseapbpi
                t += 1
            elif op == _nbvcyrszk:
                _vkmfzzid = _aburltus[_yuujpd] | (_aburltus[_yuujpd + 1] << 8)
                _yuujpd += 2
                _thmuwvrp = t * 16
                _qyqszav = 1
                for _qfotiyyv in range(16):
                    if _vkmfzzid & _qyqszav:
                        _tseapbpi, _yuujpd = _qhwqirgoe(_aburltus, _yuujpd, _ehvhaps, _kytqpjtx if _mtscsfe else pal)
                        _tklikt[_thmuwvrp + _qfotiyyv] = _tseapbpi
                    _qyqszav <<= 1
                t += 1
            elif op == _ipwvcb or op == _usvojwmv:
                _dhjxmqhz = 1
                if op == _usvojwmv:
                    _dhjxmqhz, _yuujpd = _glkcxlakr(_aburltus, _yuujpd)
                if _segltpfe is None or _hoytyofzp is None or _zhweod + 4 * _dhjxmqhz > len(_segltpfe):
                    raise ValueError("truncated predictor modes")
                for _tbdaserd in range(_dhjxmqhz):
                    _cabeuld = (_segltpfe[_zhweod] | (_segltpfe[_zhweod + 1] << 8) |
                            (_segltpfe[_zhweod + 2] << 16) | (_segltpfe[_zhweod + 3] << 24))
                    _zhweod += 4
                    _mjjxtf, _abauvt = divmod(t, _pynrdcu)
                    tile = _acmqoohzd[t]
                    for _qfotiyyv in range(16):
                        mode = (_cabeuld >> (2 * _qfotiyyv)) & 3
                        if mode == 2:
                            continue
                        if mode == 0:
                            if _qfotiyyv & 3:
                                tile[_qfotiyyv] = tile[_qfotiyyv - 1]
                            elif _abauvt:
                                tile[_qfotiyyv] = _acmqoohzd[t - 1][_qfotiyyv + 3]
                            else:
                                raise ValueError("predictor left edge")
                        elif mode == 1:
                            if _qfotiyyv >= 4:
                                tile[_qfotiyyv] = tile[_qfotiyyv - 4]
                            elif _mjjxtf:
                                tile[_qfotiyyv] = _acmqoohzd[t - _pynrdcu][_qfotiyyv + 12]
                            else:
                                raise ValueError("predictor top edge")
                        else:
                            if _mtscsfe:
                                if _dcelnlczo >= len(_hoytyofzp) or _hoytyofzp[_dcelnlczo] >= len(_kytqpjtx):
                                    raise ValueError("truncated predictor literal")
                                tile[_qfotiyyv] = _kytqpjtx[_hoytyofzp[_dcelnlczo]]
                                _dcelnlczo += 1
                            else:
                                if _dcelnlczo + 2 > len(_hoytyofzp):
                                    raise ValueError("truncated predictor literal")
                                tile[_qfotiyyv] = _hoytyofzp[_dcelnlczo] | (_hoytyofzp[_dcelnlczo + 1] << 8)
                                _dcelnlczo += 2
                    t += 1
            else:
                raise ValueError(f"unknown opcode {op:#x} in frame {f}")
        if t != ntiles:
            raise ValueError(f"frame {f} covered {t} tiles, expected {ntiles}")
        _blkebgi = _acmqoohzd.reshape(_geuanaavv, _pynrdcu, S, S).transpose(0, 2, 1, 3).reshape(_geuanaavv * S, _pynrdcu * S)
        _waabewu[f] = _blkebgi[:_npwofh, :_lrcrrpzmg]
    return _waabewu, color_key


def _pjcedxkxi(_zbmxrm: bytes, _lhpbwkwnl, pal: np.ndarray, _ehvhaps: int, _lrcrrpzmg: int, _npwofh: int, S: int):
    _pynrdcu = (_lrcrrpzmg + S - 1) // S
    _geuanaavv = (_npwofh + S - 1) // S
    _isyazmo, _dbgtsgc = _pynrdcu * S, _geuanaavv * S
    ntiles = _pynrdcu * _geuanaavv
    _tqxphfabb = S * S
    _rygmly = len(_lhpbwkwnl)
    _waabewu = np.empty((_rygmly, _npwofh, _lrcrrpzmg), np.uint16)
    _acmqoohzd = np.zeros((ntiles, _tqxphfabb), np.uint16)
    _aburltus = memoryview(_zbmxrm)
    color_key = None
    for f, (_qwaanxhsj, _actxwdg) in enumerate(_lhpbwkwnl):
        _yuujpd = _qwaanxhsj
        _xdcfkgfu = _qwaanxhsj + _actxwdg
        if _yuujpd < _xdcfkgfu and _aburltus[_yuujpd] == _pvrnyko:
            if _ehvhaps != 1 or _yuujpd + 1 >= _xdcfkgfu or _aburltus[_yuujpd + 1] >= len(pal):
                raise ValueError("bad color-key opcode")
            color_key = int(pal[_aburltus[_yuujpd + 1]])
            _yuujpd += 2
        t = 0
        while _yuujpd < _xdcfkgfu and t < ntiles:
            op = _aburltus[_yuujpd]
            _yuujpd += 1
            if op == _wnlvmhec:
                _dhjxmqhz, _yuujpd = _glkcxlakr(_aburltus, _yuujpd)
                _tseapbpi, _yuujpd = _qhwqirgoe(_aburltus, _yuujpd, _ehvhaps, pal)
                _acmqoohzd[t:t + _dhjxmqhz] = _tseapbpi
                t += _dhjxmqhz
            elif op == _cfomrienr:
                _dhjxmqhz, _yuujpd = _glkcxlakr(_aburltus, _yuujpd)
                t += _dhjxmqhz
            elif op == _yjexhmm:
                _dhjxmqhz, _yuujpd = _glkcxlakr(_aburltus, _yuujpd)
                for _tbdaserd in range(_dhjxmqhz):
                    if t > 0:
                        _acmqoohzd[t] = _acmqoohzd[t - 1]
                    t += 1
            elif op == _ldrwcsb:
                _dhjxmqhz, _yuujpd = _glkcxlakr(_aburltus, _yuujpd)
                for _tbdaserd in range(_dhjxmqhz):
                    if t >= _pynrdcu:
                        _acmqoohzd[t] = _acmqoohzd[t - _pynrdcu]
                    t += 1
            elif op == _aolftdpb:
                _irgfwz = _acmqoohzd[t]
                for _qfotiyyv in range(_tqxphfabb):
                    _irgfwz[_qfotiyyv], _yuujpd = _qhwqirgoe(_aburltus, _yuujpd, _ehvhaps, pal)
                t += 1
            elif op in (_ljhzfwyhc, _qpkxojtc, _qnfyke):
                _hxyghxuo = 1 if op == _ljhzfwyhc else 2 if op == _qpkxojtc else 3
                _sloyfeabr = 1 << _hxyghxuo
                _oeiqpgsi = [0] * _sloyfeabr
                for _xmganfndc in range(_sloyfeabr):
                    _oeiqpgsi[_xmganfndc], _yuujpd = _qhwqirgoe(_aburltus, _yuujpd, _ehvhaps, pal)
                _nqlbephtu = (_tqxphfabb * _hxyghxuo + 7) >> 3
                _ulorqs = _aburltus[_yuujpd:_yuujpd + _nqlbephtu]
                _yuujpd += _nqlbephtu
                _irgfwz = _acmqoohzd[t]
                for _qfotiyyv in range(_tqxphfabb):
                    _cgqzprh = 0
                    _qyqszav = _qfotiyyv * _hxyghxuo
                    for _qphodvu in range(_hxyghxuo):
                        _xxpizc = _qyqszav + _qphodvu
                        if _ulorqs[_xxpizc >> 3] & (1 << (_xxpizc & 7)):
                            _cgqzprh |= 1 << _qphodvu
                    _irgfwz[_qfotiyyv] = _oeiqpgsi[_cgqzprh]
                t += 1
            elif op == _wltpszoc:
                _eljfqfc = _aburltus[_yuujpd]
                _yuujpd += 1
                _irgfwz = _acmqoohzd[t]
                for _tbdaserd in range(_eljfqfc):
                    _pwzfps = _aburltus[_yuujpd]
                    _yuujpd += 1
                    _irgfwz[_pwzfps], _yuujpd = _qhwqirgoe(_aburltus, _yuujpd, _ehvhaps, pal)
                t += 1
            elif op == _nbvcyrszk:
                _nqlbephtu = (_tqxphfabb + 7) >> 3
                _ulorqs = _aburltus[_yuujpd:_yuujpd + _nqlbephtu]
                _yuujpd += _nqlbephtu
                _irgfwz = _acmqoohzd[t]
                for _qfotiyyv in range(_tqxphfabb):
                    if _ulorqs[_qfotiyyv >> 3] & (1 << (_qfotiyyv & 7)):
                        _irgfwz[_qfotiyyv], _yuujpd = _qhwqirgoe(_aburltus, _yuujpd, _ehvhaps, pal)
                t += 1
            else:
                raise ValueError(f"unknown opcode {op:#x} in frame {f}")
        if t != ntiles:
            raise ValueError(f"frame {f} covered {t} tiles, expected {ntiles}")
        _blkebgi = _acmqoohzd.reshape(_geuanaavv, _pynrdcu, S, S).transpose(0, 2, 1, 3).reshape(_dbgtsgc, _isyazmo)
        _waabewu[f] = _blkebgi[:_npwofh, :_lrcrrpzmg]
    return _waabewu, color_key


def _yqjucw(_zbmxrm: bytes, _lhpbwkwnl, pal: np.ndarray, _ehvhaps: int, _lrcrrpzmg: int, _npwofh: int, S: int,
                   modes: bytes | None = None, lits: bytes | None = None):
    if S == 4:
        return _wfqagqlew(_zbmxrm, _lhpbwkwnl, pal, _ehvhaps, _lrcrrpzmg, _npwofh, modes, lits)
    return _pjcedxkxi(_zbmxrm, _lhpbwkwnl, pal, _ehvhaps, _lrcrrpzmg, _npwofh, S)


def _qorayc(frames: np.ndarray, _ggdbbzy: int, _wcxbcs: int,
              color_key: int | None, output_tile: int = 0) -> np.ndarray:

    _xaazipig, _txugak, _rpcndzmvr = frames.shape

    def _ibaaxq(_grvcywmd: int, _vlftjcgbz: int):
        if output_tile:
            _pwzfps = np.arange(_grvcywmd, dtype=np.int32)
            _cltyifk = _pwzfps % output_tile
            _qwhdfi = np.array(
                [(_qfotiyyv * (output_tile - 1) + 1) // 3 for _qfotiyyv in range(4)],
                dtype=np.int32,
            )
            _vlejmb = np.sum(_cltyifk[:, None] >= _qwhdfi[None, 1:], axis=1)
            _ailkrkhbj = (_pwzfps // output_tile) * 4 + _vlejmb
            _addtfl = np.minimum(_ailkrkhbj + 1, _vlftjcgbz - 1)
            _jtbvmow = np.zeros(_grvcywmd, np.uint32)
            _krnite = _vlejmb < 3
            _dzhdci = _qwhdfi[_vlejmb[_krnite]]
            _byfiyenv = _qwhdfi[_vlejmb[_krnite] + 1]
            _jtbvmow[_krnite] = (
                (_cltyifk[_krnite] - _dzhdci) * 256 // (_byfiyenv - _dzhdci)
            ).astype(np.uint32)
            _ailkrkhbj = np.minimum(_ailkrkhbj, _vlftjcgbz - 1)
            return _ailkrkhbj, _addtfl, _jtbvmow
        if _grvcywmd <= 1:
            _ixwwki = np.zeros(_grvcywmd, np.uint32)
        else:
            _ixwwki = ((np.arange(_grvcywmd, dtype=np.uint64) * (_vlftjcgbz - 1) * 256
                   + (_grvcywmd - 1) // 2) // (_grvcywmd - 1)).astype(np.uint32)
        _ailkrkhbj = (_ixwwki >> 8).astype(np.int32)
        _jtbvmow = (_ixwwki & 255).astype(np.uint32)
        _nbwbfmo = _ailkrkhbj >= _vlftjcgbz - 1
        _ailkrkhbj[_nbwbfmo] = _vlftjcgbz - 1
        _jtbvmow[_nbwbfmo] = 0
        _addtfl = np.minimum(_ailkrkhbj + 1, _vlftjcgbz - 1)
        return _ailkrkhbj, _addtfl, _jtbvmow

    _ektali, _dbgsps, _rzlych = _ibaaxq(_ggdbbzy, _rpcndzmvr)
    _iyindoy, _ibkgfmc, _ggcfzwj = _ibaaxq(_wcxbcs, _txugak)

    def _qlrhns(_owamkqtjq, _qphodvu, _jtbvmow):
        _owamkqtjq = _owamkqtjq.astype(np.uint32)
        _qphodvu = _qphodvu.astype(np.uint32)
        _nnayzlug = 256 - _jtbvmow
        _nwssxun = (((_owamkqtjq >> 11) * _nnayzlug + (_qphodvu >> 11) * _jtbvmow + 128) >> 8)
        _fndcitcg = ((((_owamkqtjq >> 5) & 63) * _nnayzlug + ((_qphodvu >> 5) & 63) * _jtbvmow + 128) >> 8)
        _qughqyac = (((_owamkqtjq & 31) * _nnayzlug + (_qphodvu & 31) * _jtbvmow + 128) >> 8)
        return ((_nwssxun << 11) | (_fndcitcg << 5) | _qughqyac).astype(np.uint16)

    _waabewu = np.empty((len(frames), _wcxbcs, _ggdbbzy), np.uint16)
    _sqiqkpqsg = _rzlych[None, :]
    _sslmyqeh = _ggcfzwj[:, None]
    if output_tile:
        def _cwtwfuzht(_owamkqtjq, _qphodvu, _jtbvmow):
            if color_key is None:
                return _qlrhns(_owamkqtjq, _qphodvu, _jtbvmow)
            _mpyzzz = np.uint16(color_key)
            _wramnxocx = np.where(_jtbvmow >= 128, _qphodvu, _owamkqtjq)
            _yxwwexyc = _wramnxocx == _mpyzzz
            _merqspwk = np.where(_owamkqtjq == _mpyzzz, _wramnxocx, _owamkqtjq)
            _lfakmcp = np.where(_qphodvu == _mpyzzz, _wramnxocx, _qphodvu)
            _ukyampd = _qlrhns(_merqspwk, _lfakmcp, _jtbvmow)
            _ukyampd = np.where(_yxwwexyc, _mpyzzz, _ukyampd)
            return np.where(
                ~_yxwwexyc & (_ukyampd == _mpyzzz), _ukyampd ^ np.uint16(1), _ukyampd
            ).astype(np.uint16)

        for f, _kqiqlgupz in enumerate(frames):
            _bdapholbj = _cwtwfuzht(
                _kqiqlgupz[:, _ektali], _kqiqlgupz[:, _dbgsps], _sqiqkpqsg
            )
            _waabewu[f] = _cwtwfuzht(
                _bdapholbj[_iyindoy], _bdapholbj[_ibkgfmc], _sslmyqeh
            )
        return _waabewu

    _wbiurvnv = np.where(_rzlych >= 128, _dbgsps, _ektali)
    _xgfxkgm = np.where(_ggcfzwj >= 128, _ibkgfmc, _iyindoy)
    for f, _kqiqlgupz in enumerate(frames):
        _wramnxocx = _kqiqlgupz[_xgfxkgm[:, None], _wbiurvnv[None, :]]
        _oooydrgj = _kqiqlgupz[_iyindoy[:, None], _ektali[None, :]]
        _pajocq = _kqiqlgupz[_iyindoy[:, None], _dbgsps[None, :]]
        _letuqidw = _kqiqlgupz[_ibkgfmc[:, None], _ektali[None, :]]
        _hppmafap = _kqiqlgupz[_ibkgfmc[:, None], _dbgsps[None, :]]
        if color_key is not None:
            _mpyzzz = np.uint16(color_key)
            _oooydrgj = np.where(_oooydrgj == _mpyzzz, _wramnxocx, _oooydrgj)
            _pajocq = np.where(_pajocq == _mpyzzz, _wramnxocx, _pajocq)
            _letuqidw = np.where(_letuqidw == _mpyzzz, _wramnxocx, _letuqidw)
            _hppmafap = np.where(_hppmafap == _mpyzzz, _wramnxocx, _hppmafap)
        _xshoxxfb = _qlrhns(_oooydrgj, _pajocq, _sqiqkpqsg)
        _iaozcxqrc = _qlrhns(_letuqidw, _hppmafap, _sqiqkpqsg)
        _ukyampd = _qlrhns(_xshoxxfb, _iaozcxqrc, _sslmyqeh)
        if color_key is not None:
            _yxwwexyc = _wramnxocx == _mpyzzz
            _ukyampd = np.where(_yxwwexyc, _mpyzzz, _ukyampd)
            _ukyampd = np.where(~_yxwwexyc & (_ukyampd == _mpyzzz), _ukyampd ^ np.uint16(1), _ukyampd)
        _waabewu[f] = _ukyampd
    return _waabewu


def decode_frames(blob: bytes) -> tuple[np.ndarray, dict]:

    if len(blob) < 20 or blob[:4] != b"EFC1":
        raise ValueError("not an EFC1 file")
    _bmboczbig = blob[5]
    if _bmboczbig & _hcrnbs:
        raise ValueError("quadtree EFC is not supported by the Python codec")
    S = blob[6]
    if S not in (4, 8):
        raise ValueError(f"unsupported tile size {S}")
    _lrcrrpzmg, _npwofh, _isyazmo, _dbgtsgc, _rygmly, _nialijbw = np.frombuffer(blob[8:20], dtype="<u2")
    _lrcrrpzmg, _npwofh, _isyazmo, _dbgtsgc, _rygmly, _nialijbw = (int(_lrcrrpzmg), int(_npwofh), int(_isyazmo), int(_dbgtsgc), int(_rygmly), int(_nialijbw))
    _pazxzil = bool(_bmboczbig & _huusbs)
    _iwmvinv = (blob[7] >> 1) & 7
    if blob[7] & 0xF0 or _iwmvinv > 4 or (_iwmvinv and not _pazxzil):
        raise ValueError("invalid fixed scale stage")
    if _pazxzil and (S != 4 or not _isyazmo or not _dbgtsgc or _isyazmo > _lrcrrpzmg or _dbgtsgc > _npwofh or (_isyazmo & 3) or (_dbgtsgc & 3)):
        raise ValueError("invalid scaled EFC geometry")
    output_tile = (0, 5, 6, 8, 16)[_iwmvinv]
    if output_tile and (
        _isyazmo != ((_lrcrrpzmg + output_tile - 1) // output_tile) * 4
        or _dbgtsgc != ((_npwofh + output_tile - 1) // output_tile) * 4
    ):
        raise ValueError("fixed scale stage does not match geometry")
    _krckhli, _kyonerghc = (_isyazmo, _dbgtsgc) if _pazxzil else (_lrcrrpzmg, _npwofh)
    _ehvhaps = 2 if _bmboczbig & _bhbrejner else 1
    _foowyish = 20 + _nialijbw * 2 + _rygmly * 9
    if _foowyish > len(blob):
        raise ValueError("truncated EFC header")
    if _ehvhaps == 1:
        pal = np.frombuffer(blob[20:20 + _nialijbw * 2], dtype="<u2").copy()
    else:
        pal = np.empty(0, np.uint16)
    _lhpbwkwnl = []
    _ailkrkhbj = 20 + _nialijbw * 2
    for _qfotiyyv in range(_rygmly):
        _ihztaarjo = _ailkrkhbj + _qfotiyyv * 9
        _qwaanxhsj = int(np.frombuffer(blob[_ihztaarjo + 1:_ihztaarjo + 5], dtype="<u4")[0])
        _actxwdg = int(np.frombuffer(blob[_ihztaarjo + 5:_ihztaarjo + 9], dtype="<u4")[0])
        _lhpbwkwnl.append((_qwaanxhsj, _actxwdg))
    _lpwbrs = blob[_foowyish:]
    modes = lits = None
    if _bmboczbig & _qgbcnn:
        _zbmxrm, modes, lits = _sozuett(_lpwbrs, bool(_bmboczbig & _emubcrdl))
    elif _bmboczbig & _emubcrdl:
        if len(_lpwbrs) < 4:
            raise ValueError("truncated compressed stream")
        _zbmxrm = zlib.decompress(_lpwbrs[4:], -15)
    else:
        _zbmxrm = _lpwbrs
    _fhdihubdk = 0
    for _qwaanxhsj, _actxwdg in _lhpbwkwnl:
        _fhdihubdk = max(_fhdihubdk, _qwaanxhsj + _actxwdg)
    if len(_zbmxrm) < _fhdihubdk:
        raise ValueError("truncated EFC stream")
    frames, color_key = _yqjucw(
        _zbmxrm, _lhpbwkwnl, pal, _ehvhaps, _krckhli, _kyonerghc, S, modes, lits
    )
    if (blob[7] & 1) and _ehvhaps == 2:
        color_key = 0xF81F
    if _pazxzil:
        frames = _qorayc(frames, _lrcrrpzmg, _npwofh, color_key, output_tile)
    _urcufmw = {
        "width": _lrcrrpzmg,
        "height": _npwofh,
        "coded_width": _krckhli,
        "coded_height": _kyonerghc,
        "scaled": _pazxzil,
        "scale_output_tile": output_tile,
        "frame_count": _rygmly,
        "tile": S,
        "token_width": _ehvhaps,
        "palette_count": _nialijbw,
        "color_key": color_key,
        "compressed": bool(_bmboczbig & _emubcrdl),
    }
    return frames, _urcufmw
