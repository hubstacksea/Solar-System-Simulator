#!/usr/bin/env python3
# Solar System Voyager — Copyright (c) 2026 hubstacksea
# MIT License (LICENSE を参照) — https://github.com/hubstacksea/Solar-System-Simulator
"""assets/probes.bin の圧縮（情報を落とさない）。tools/make_probe_assets.py が書き、src/app/bodies.h（LoadProbeTracks）が戻す。

中身（元のバイト列。形式は make_probe_assets.py）は、点（時刻・位置 8 バイト × 4、速度 4 バイト × 3）が大半で、そのままでは
DEFLATE でほとんど縮まない。点を列ごとに分け、各列の値のビット列を前の点との差（整数の引き算。桁あふれは折り返す）にして、
1 バイト目だけ・2 バイト目だけ…と並べ替えてから DEFLATE で縮める（隣の点はほとんど同じ値なので、上の桁は 0 が並ぶ）。
戻すと元のバイト列と 1 ビットも違わない（CRC-32 で確かめる）。

ファイル: "PRB2", 元の大きさ (uint32), 元の CRC-32 (uint32), DEFLATE（zlib の枠なし）。DEFLATE を戻した中身:
  点を除いた残り（名前・区間の頭）の大きさ (uint32), その残り, 点の 7 列（それぞれ、差のビット列の 1 バイト目 × 点の数,
  2 バイト目 × 点の数, …）
"""
import struct
import zlib

MAGIC = b"PRB2"
WIDTHS = (8, 8, 8, 8, 4, 4, 4)   # 時刻, x, y, z（double）, vx, vy, vz（float）


def split(raw):
    """元のバイト列 → (点を除いた残り, 点のバイト列)"""
    head, pts = bytearray(), bytearray()
    o = 4
    head += raw[:4]
    for _ in range(struct.unpack_from("<I", raw, 0)[0]):
        head += raw[o:o + 36]
        ns = struct.unpack_from("<32sI", raw, o)[1]
        o += 36
        for _ in range(ns):
            body = struct.unpack_from("<i", raw, o)[0]
            hl = 4 + 48 + (8 if body & 0x10000 else 0) + 4
            head += raw[o:o + hl]
            n = struct.unpack_from("<I", raw, o + hl - 4)[0]
            o += hl
            pts += raw[o:o + 44 * n]
            o += 44 * n
    assert o == len(raw), (o, len(raw))
    return bytes(head), bytes(pts)


def encode(raw):
    import numpy as np
    head, pts = split(raw)
    n = len(pts) // 44
    a = np.frombuffer(pts, np.uint8).reshape(n, 44)
    cols, at = [], 0
    for w in WIDTHS:
        u = a[:, at:at + w].copy().view("<u8" if w == 8 else "<u4").reshape(n)
        d = u.copy()
        d[1:] = u[1:] - u[:-1]
        cols.append(np.ascontiguousarray(d.view(np.uint8).reshape(n, w).T).tobytes())
        at += w
    body = struct.pack("<I", len(head)) + head + b"".join(cols)
    c = zlib.compressobj(9, zlib.DEFLATED, -15, 9)
    comp = c.compress(body) + c.flush()
    out = MAGIC + struct.pack("<II", len(raw), zlib.crc32(raw)) + comp
    assert decode(out) == raw
    return out


def decode(blob):
    """ファイルの中身 → 元のバイト列（圧縮していない古い形式はそのまま）"""
    import numpy as np
    if blob[:4] != MAGIC:
        return blob
    size, crc = struct.unpack_from("<II", blob, 4)
    body = zlib.decompress(blob[12:], -15)
    hl = struct.unpack_from("<I", body, 0)[0]
    head = body[4:4 + hl]
    rest = body[4 + hl:]
    n = len(rest) // 44
    a = np.empty((n, 44), np.uint8)
    at = 0
    for w in WIDTHS:
        d = np.frombuffer(rest[at * n:(at + w) * n], np.uint8).reshape(w, n).T.copy().view("<u8" if w == 8 else "<u4").reshape(n)
        u = np.cumsum(d, dtype=d.dtype)
        a[:, at:at + w] = u.view(np.uint8).reshape(n, w)
        at += w
    pts = a.tobytes()
    raw, o, p = bytearray(head[:4]), 4, 0
    for _ in range(struct.unpack_from("<I", head, 0)[0]):
        raw += head[o:o + 36]
        ns = struct.unpack_from("<32sI", head, o)[1]
        o += 36
        for _ in range(ns):
            body_id = struct.unpack_from("<i", head, o)[0]
            hl2 = 4 + 48 + (8 if body_id & 0x10000 else 0) + 4
            raw += head[o:o + hl2]
            k = struct.unpack_from("<I", head, o + hl2 - 4)[0]
            o += hl2
            raw += pts[p:p + 44 * k]
            p += 44 * k
    raw = bytes(raw)
    assert len(raw) == size and zlib.crc32(raw) == crc and o == len(head) and p == len(pts), "probes.bin is broken"
    return raw


def read(path):
    with open(path, "rb") as f:
        return decode(f.read())
