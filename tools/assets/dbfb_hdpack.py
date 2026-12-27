#!/usr/bin/env python3
"""dbfb_hdpack.py - make an HD texture pack for Dragon Ball - Final Bout (PS1, PAL, SLES-03735) from your own disc.
Python 3, standard library only.

  dbfb_hdpack.py <disc.cue | disc.bin> --out <pack dir> [--ai [<Real-ESRGAN dir>]] [--jobs N]

DualPass HD: every texture is made 4 times larger. The pack goes into the game's texture pack folder
(mods/texture-packs/SLES-03735-dualpass). Keep it on your machine: it is made from the game's artwork. This tool contains no game data.

Pass 1 (always): Scale2x with a colour tolerance. It rounds the outlines and only moves existing colours.
Pass 2 (--ai):   pass 1 at x2, then the x2 model of Real-ESRGAN on that clean picture. Starting from the clean picture keeps
                 small letters and faint patterns that the model destroys when it is given the raw pixels.
                 <Real-ESRGAN dir> is the unzipped realesrgan-ncnn-vulkan download (it holds a "models" folder). Without a
                 folder the tool downloads it once from github.com (about 50 MB) and checks its SHA-256.

The disc holds its pictures as TIM files, most of them inside "Psdp" blocks (LZSS). The game uploads them unchanged, so the
CRC-32 of the TIM image data finds them again.
Files read by psxrecomp: Hashes.ini + dbfb-texture-replacements/TTTTTTTT-*.png, T = CRC-32 of the image data the game uploads.
  T-index.png   red = palette index: one picture follows every palette. Pass 1 only.
  T-PPPPPPPP.png  colours, for one palette (P = CRC-32 of the palette). It wins over T-index.
"""
import sys, os, re, json, math, struct, zlib, argparse, hashlib, multiprocessing, operator, platform, shutil, subprocess, tempfile, threading, time, zipfile
PAD = 8          # border repeated around a picture for the AI stage, cut off afterwards
MODEL = 'realesr-animevideov3'
VERSION = 6      # raise it when the pictures change: the launcher then makes the pack again
IMAGES = 'dbfb-texture-replacements'
AI_URL = 'https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.5.0/'
AI_ZIP = {       # size, SHA-256
    'macos': (51817124, 'e0ad05580abfeb25f8d8fb55aaf7bedf552c375b5b4d9bd3c8d59764d2cc333a'),
    'ubuntu': (46931474, 'e5aa6eb131234b87c0c51f82b89390f5e3e642b7b70f2b9bbe95b6a285a40c96'),
    'windows': (45474481, 'abc02804e17982a3be33675e4d471e91ea374e65b70167abc09e31acb412802d')}
class NoAI(Exception): pass         # pass 2 cannot run on this computer
class NoDownload(NoAI): pass        # ... for now: worth another try later


def png(path, w, h, rgba):
    raw = b''.join([b'\0' + rgba[y * w * 4:(y + 1) * w * 4] for y in range(h)])
    chunk = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw, 6)) + chunk(b'IEND', b''))

def c16(v):
    """15 bit colour -> RGBA the way the console widens it; 0 is transparent"""
    e = lambda c: c << 3 | c >> 2
    return bytes((e(v & 31), e(v >> 5 & 31), e(v >> 10 & 31), 255 if v else 0))
def clear16(v):
    """the same for a picture of the pack, whose transparency also says what is see-through (bit 15): 127, see write_ini()"""
    c = c16(v); return c[:3] + b'\x7f' if v & 0x8000 else c

# ---- disc
def disc_files(path):
    """every file of the disc except the movies and voices: (name, bytes)"""
    if path.lower().endswith('.cue'):
        m = re.search(r'FILE\s+"([^"]+)"', open(path, encoding='utf-8', errors='replace').read())
        if not m: sys.exit('no FILE line in ' + path)
        path = os.path.join(os.path.dirname(os.path.abspath(path)), m.group(1))
    with open(path, 'rb') as f:
        def read(lba, size):
            n = (size + 2047) // 2048; f.seek(lba * 2352); raw = f.read(n * 2352)
            return b''.join(raw[i * 2352 + 24:i * 2352 + 2072] for i in range(n))[:size]
        root = read(16, 2048)
        if root[1:6] != b'CD001': sys.exit(path + ' is not a raw (2352 bytes per sector) disc image')
        todo = [struct.unpack_from('<I4xI', root, 158)]; seen = set()
        while todo:
            lba, size = todo.pop()
            if lba in seen: continue
            seen.add(lba); d = read(lba, size); p = 0
            while p < size:
                if not d[p]: p = (p // 2048 + 1) * 2048; continue
                at, n = struct.unpack_from('<I4xI', d, p + 2); name = d[p + 33:p + 33 + d[p + 32]]
                if d[p + 25] & 2:
                    if d[p + 32] > 1: todo.append((at, n))
                elif not name.split(b';')[0].endswith(b'.STR'): yield name.decode('ascii', 'replace'), read(at, n)
                p += d[p]

def unpack_psdp(b, o):
    """one Psdp block: flag bits from the lowest, 1 = literal; else u16 = distance << 5 | length - 3. -> (data, end)"""
    n = struct.unpack_from('<I', b, o + 4)[0]; p = o + 8; out = bytearray(); f = 0
    while len(out) < n:
        f >>= 1
        if not f & 0x100: f = b[p] | 0xff00; p += 1
        if f & 1: out.append(b[p]); p += 1
        else:
            v = b[p] | b[p + 1] << 8; p += 2; k = (v & 31) + 3; s = len(out) - (v >> 5)
            for i in range(s, s + k): out.append(out[i] if i >= 0 else 0)
    return bytes(out[:n]), p

def blocks(b):
    yield b
    i = b.find(b'Psdp')
    while i >= 0: d, e = unpack_psdp(b, i); yield d; i = b.find(b'Psdp', e)

def tims(d):
    """every well formed TIM: dict(mode, clut words, cx, cy, cw, x, y, w (words), h, img)"""
    i = d.find(b'\x10\0\0\0')
    while i >= 0:
        fl = struct.unpack_from('<I', d, i + 4)[0] if i + 8 <= len(d) else 0; p = i + 8; r = []
        for _ in range(2 if fl in (8, 9) else 1 if fl == 2 else 0):
            if p + 12 > len(d): r = []; break
            n, x, y, w, h = struct.unpack_from('<IHHHH', d, p)
            if n != 12 + w * h * 2 or not w * h or x + w > 1024 or y + h > 512 or p + n > len(d): r = []; break
            r.append((x, y, w, h, d[p + 12:p + n])); p += n
        if r:
            cx, cy, cw, ch, c = r[0] if fl & 8 else (0, 0, 0, 0, b''); x, y, w, h, img = r[-1]
            yield dict(mode=fl & 7, clut=struct.unpack('<%dH' % (len(c) // 2), c), cx=cx, cy=cy, cw=cw, x=x, y=y, w=w, h=h, img=img)
        else: p = i + 4
        i = d.find(b'\x10\0\0\0', p)

def polygons(d):
    """textured polygons of a model block: uv0 clut uv1 page uv2 uv3 r g b code. -> (clut word, page word, corners)"""
    for i in range(15, len(d), 4):
        if d[i] & 0xf4 in (0x24, 0x34):
            u0, cl, u1, tp, u2, u3 = struct.unpack_from('<6H', d, i - 15)
            if 448 <= cl >> 6 < 512 and tp < 0x80 and (d[i] & 8 or not u3):
                yield cl, tp, [(u & 255, u >> 8) for u in ((u0, u1, u2, u3) if d[i] & 8 else (u0, u1, u2))]

def tiles(d):
    """background tiles (Sony BGD + CEL): same values as polygons()"""
    if d[:2] != b'\x23\0' or len(d) < 0x2000 or d[0x1000:0x1001] != b'\x22': return
    cw, ch = d[6], d[7]
    for i in range(struct.unpack_from('<H', d, 0x1004)[0]):
        u, v, cl, _, tp = struct.unpack_from('<BBHHH', d, 0x1008 + i * 8)
        if 448 <= cl >> 6 < 512 and tp < 0x80: yield cl, tp, [(u, v), (min(u + cw - 1, 255), min(v + ch - 1, 255))]

def drawings(d):
    """the tiles of a background that touch in the picture and on the screen are one drawing: (page word, u, v) -> number of the drawing"""
    if d[:2] != b'\x23\0' or len(d) < 0x2000 or d[0x1000:0x1001] != b'\x22': return {}
    mw, mh, cw, ch = d[4:8]; n = struct.unpack_from('<H', d, 0x1004)[0]
    if cw % 16 or ch % 16 or 8 + mw * mh * 2 > 0x1000: return {}
    at = [struct.unpack_from('<BBHHH', d, 0x1008 + i * 8) for i in range(n)]; up = list(range(n)); m = struct.unpack_from('<%dH' % (mw * mh), d, 8)
    def top(i):
        while up[i] != i: i = up[i]
        return i
    for i, a in enumerate(m):
        for b, du, dv in ((m[i + 1] if i % mw < mw - 1 else n, cw, 0), (m[i + mw] if i < mw * (mh - 1) else n, 0, ch)):
            if a < n and b < n and at[a][4] == at[b][4] and (at[a][0] + du, at[a][1] + dv) == at[b][:2]: up[top(b)] = top(a)
    return {(t[4], t[0] + x, t[1] + y): top(i) for i, t in enumerate(at) if not (t[0] | t[1]) & 15 for x in range(0, cw, 16) for y in range(0, ch, 16)}

def scene(d, t):
    """a background as the game shows it: its size and the tile of every place, for pass 2, which must see over the border of a tile:
    dict(w, h, cw, ch, at = {place: (u, v, palette)} in texels, put = the place each tile is taken from), or None"""
    mw, mh, cw, ch = d[4:8]; at = {}
    if d[:2] != b'\x23\0' or len(d) < 0x2000 or d[0x1000:0x1001] != b'\x22' or not cw * ch or 8 + mw * mh * 2 > 0x1000: return None
    n = struct.unpack_from('<H', d, 0x1004)[0]
    for i, k in enumerate(struct.unpack_from('<%dH' % (mw * mh), d, 8)):
        if k >= n: continue
        u, v, cl, _, tp = struct.unpack_from('<BBHHH', d, 0x1008 + k * 8); px, cx, cy = (tp & 15) * 64, (cl & 63) * 16, cl >> 6
        if tp & 0x180 or not (t['x'] <= px < t['x'] + t['w'] and t['y'] == (tp >> 4 & 1) * 256 and t['cx'] <= cx < t['cx'] + t['cw']): continue
        q = (cy - t['cy']) * t['cw'] + cx - t['cx']; pal = t['clut'][q:q + 16] if q >= 0 else (); u += (px - t['x']) * 4
        if len(pal) == 16 and any(pal) and u + cw <= t['w'] * 4 and v + ch <= t['h']: at[i % mw * cw, i // mw * ch] = u, v, pal
    # a tile that is shown in several places is taken from the one whose neighbours, each on its side, are the most frequent for this tile
    seen = {}
    for (x, y), k in at.items(): seen.setdefault(k, []).append(((x, y), [at.get(((x + dx) % (mw * cw), y + dy)) for dx in (-cw, 0, cw) for dy in (-ch, 0, ch)]))
    put = sorted(max(places, key=lambda s: sum(p[1][i] == s[1][i] for p in places for i in range(9)))[0] for places in seen.values())
    return dict(w=mw * cw, h=mh * ch, cw=cw, ch=ch, at=at, put=put) if put else None

def collect(path):
    """one job for each picture: its palettes, and for the 3D models the cells (16 x 16 texels) each palette is used in"""
    jobs = {}
    def use(polys, t, j):
        for cl, tp, uv in polys:
            px, py = (tp & 15) * 64, (tp >> 4 & 1) * 256; cx, cy = (cl & 63) * 16, cl >> 6
            if not (t['x'] <= px < t['x'] + t['w'] and t['y'] == py and t['cx'] <= cx < t['cx'] + t['cw']): continue
            q = (cy - t['cy']) * t['cw'] + cx - t['cx']; pal = t['clut'][q:q + 16]
            if len(pal) < 16 or not any(pal): continue
            o = (px - t['x']) * 4; us = [u + o for u, _ in uv]; vs = [v for _, v in uv]
            if max(us) < t['w'] * 4 and max(vs) < t['h']:
                j['cells'].setdefault(pal, set()).update((x, y) for x in range(min(us) >> 4, (max(us) >> 4) + 1) for y in range(min(vs) >> 4, (max(vs) >> 4) + 1))
    for name, b in disc_files(path):
        waiting = []; last = None                                # a model comes before its picture, background tiles after it
        for d in blocks(b):
            found = list(tims(d))
            for t in found:
                n = {0: 16, 1: 256, 2: 0}[t['mode']]; crc = zlib.crc32(t['img'])
                j = jobs.setdefault((crc, t['mode']), dict(crc=crc, mode=t['mode'], w=t['w'], h=t['h'], img=t['img'], pals=[], cells={}, part={}, scenes=[], effect=(t['x'], t['y'], t['h']) == (512, 0, 256)))
                for q in range(0, len(t['clut']) - n + 1, n) if n else ():
                    if t['clut'][q:q + n] not in j['pals'] and any(t['clut'][q:q + n]): j['pals'].append(t['clut'][q:q + n])
                if t['mode'] == 0 and t['x'] == 640 and d is not b:   # a character's skin or a stage
                    use(waiting, t, j); waiting = []; last = (t, j)
            if not found and d is not b:
                waiting += polygons(d)
                if last:
                    use(tiles(d), *last); t, j = last; s = scene(d, t)
                    if s and s not in j['scenes']: j['scenes'].append(s)
                    for (tp, u, v), k in drawings(d).items():
                        if t['x'] <= (tp & 15) * 64 < t['x'] + t['w'] and t['y'] == (tp >> 4 & 1) * 256: j['part'].setdefault((((tp & 15) * 64 - t['x']) // 4 + (u >> 4), v >> 4), k)
    return sorted((j for j in jobs.values() if j['pals'] or j['mode'] == 2), key=lambda j: -len(j['img']))

def areas(job):
    """what pass 2 works on, except the backgrounds, see scene(): (palette, rectangle in texels, its cells or None for the whole picture)"""
    w = job['w'] * (4 >> job['mode']); h = job['h']; out = []
    if job['effect']: return out                                 # sparks and auras: soft shapes, many palettes: pass 1 is enough
    if not job['cells']: return [(p, (0, 0, w, h), None) for p in job['pals'] or [None]]
    taken = {(p, x, y) for s in job.get('scenes', ()) for u, v, p in s['at'].values() for x in range((u + 15) >> 4, (u + s['cw']) >> 4) for y in range((v + 15) >> 4, (v + s['ch']) >> 4)}
    for pal, cells in job['cells'].items():
        left = {c for c in cells if (pal, *c) not in taken}
        while left:
            todo = [left.pop()]; group = set(todo)
            while todo:
                x, y = todo.pop()
                for c in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
                    if c in left and job['part'].get(c) == job['part'].get((x, y)): left.remove(c); group.add(c); todo.append(c)
            x0 = min(x for x, _ in group) * 16; y0 = min(y for _, y in group) * 16
            out.append((pal, (x0, y0, min(max(x for x, _ in group) * 16 + 16, w) - x0, min(max(y for _, y in group) * 16 + 16, h) - y0), group))
    return out

def unpack(job):
    """(width, height, palette indices or 15 bit colours)"""
    d = job['img']; w = job['w']; h = job['h']
    if job['mode'] == 0: return w * 4, h, [v for b in d for v in (b & 15, b >> 4)]
    if job['mode'] == 1: return w * 2, h, list(d)
    return w, h, list(struct.unpack('<%dH' % (len(d) // 2), d))

# ---- pass 1
def scale2x(px, w, h, near, zone=None, cell=16):
    """px: row-major values; near(a, b) true when two values look the same; zone(x, y): zone of a cell, zones do not mix.
    Where four texels meet with two equal ones on each diagonal, both pairs would cut the corner of the other: a mesh of single pixels. There only
    the pair that is over the other joins: what is drawn over what is empty, then the lighter one"""
    out = [0] * (w * h * 4); W = w * 2; over = getattr(near, 'over', lambda a, b: a > b)
    at = lambda x, y: px[min(max(y, 0), h - 1) * w + min(max(x, 0), w - 1)]
    joins = lambda a, e, x, y: not near(at(x, y), e) or over(a, e)          # may a take the corner of e towards the texel x, y
    if zone:                                                     # a texel on the edge of its zone sees itself on the other side
        cols = (w + cell - 1) // cell; z = [[zone(x, y) for x in range(cols)] for y in range((h + cell - 1) // cell)]
        plain = scale2x(px, w, h, near); edge = set()
        for cy, r in enumerate(z):
            for cx, v in enumerate(r):
                if cx and r[cx - 1] != v: edge.update((x, y) for y in range(cy * cell, min(cy * cell + cell, h)) for x in (cx * cell - 1, cx * cell))
                if cy and z[cy - 1][cx] != v: edge.update((x, y) for x in range(cx * cell, min(cx * cell + cell, w)) for y in (cy * cell - 1, cy * cell))
        for x, y in edge:
            v = z[y // cell][x // cell]; e = px[y * w + x]
            b, k, d, f = (px[q * w + p] if 0 <= p < w and 0 <= q < h and z[q // cell][p // cell] == v else e for p, q in ((x, y - 1), (x, y + 1), (x - 1, y), (x + 1, y)))
            c = [e] * 4
            if b != k and d != f and not near(b, k) and not near(d, f):
                c = [a if near(a, q) and joins(a, e, x + i, y + n) else e for a, q, i, n in ((d, b, -1, -1), (f, b, 1, -1), (d, k, -1, 1), (f, k, 1, 1))]
            i = y * 2 * W + x * 2; plain[i], plain[i + 1], plain[i + W], plain[i + W + 1] = c
        return plain
    for y in range(h):
        r = y * w; up = r - w if y else r; dn = r + w if y < h - 1 else r; o = y * 2 * W
        for x in range(w):
            e = px[r + x]; b = px[up + x]; k = px[dn + x]; d = px[r + x - 1] if x else e; f = px[r + x + 1] if x < w - 1 else e
            e0 = e1 = e2 = e3 = e
            if b != k and d != f and not near(b, k) and not near(d, f):
                if near(d, b) and joins(d, e, x - 1, y - 1): e0 = d
                if near(b, f) and joins(f, e, x + 1, y - 1): e1 = f
                if near(d, k) and joins(d, e, x - 1, y + 1): e2 = d
                if near(k, f) and joins(f, e, x + 1, y + 1): e3 = f
            i = o + x * 2; out[i] = e0; out[i + 1] = e1; out[i + W] = e2; out[i + W + 1] = e3
    return out

def nearness(colour, tol=3.0):
    """colour(value) -> 15 bit colour; 0 is transparent and only equal to itself"""
    memo = {}
    def lab(v): r, gg, b = v & 31, v >> 5 & 31, v >> 10 & 31; return 0.299 * r + 0.587 * gg + 0.114 * b, r - gg, b - gg
    def near(a, b):
        if a == b: return True
        k = (a, b) if a < b else (b, a); m = memo.get(k)
        if m is None:
            p, q = colour(a), colour(b)
            if (p == 0) != (q == 0): m = False
            else: p, q = lab(p), lab(q); m = abs(p[0] - q[0]) * 2 + (abs(p[1] - q[1]) + abs(p[2] - q[2])) / 2 <= tol
            memo[k] = m
        return m
    def light(v): c = colour(v); return (c != 0, lab(c)[0], v)
    near.over = lambda a, b: light(a) > light(b)
    return near

SOFT = .8                                             # how far the outline is smoothed, in texels (sigma)
_soft = [[math.exp(-((n - (k * .25 - .375)) / SOFT) ** 2 / 2) for n in (-2, -1, 0, 1, 2)] for k in range(4)]
_blocks = {}
def block(key):
    """the 4 x 4 pixels of the middle texel of 5 x 5 (25 bits, 1 = drawn): the outline as a smooth line. None: a line or a gap of one texel is near,
    which this would wipe out"""
    on = lambda x, y: key >> (y * 5 + x) & 1
    # a corner of two straight sides stays square: on a sheet it is where the box of another drawing ends, and one dot over it would show beside this one
    v = on(2, 2)
    for i in (-1, 1):
        for j in (-1, 1):
            if all(on(2 + i * m, 2 + j * n) == v for m in (0, 1, 2) for n in (0, 1, 2)) and \
               all(on(2 - i, 2 + j * n) != v for n in (-1, 0, 1, 2)) and all(on(2 + i * m, 2 - j) != v for m in (0, 1, 2)): return [bytes((v,)) * 4] * 4
    for y in (1, 2, 3):
        for x in (1, 2, 3):
            v = on(x, y)
            if on(x - 1, y) != v != on(x + 1, y) or on(x, y - 1) != v != on(x, y + 1): return None
    out = []
    for wy in _soft:
        row = [sum(wy[y] * on(x, y) for y in range(5)) for x in range(5)]
        out.append(bytes(2 * sum(a * b for a, b in zip(wx, row)) > sum(wx) * sum(wy) for wx in _soft))
    return out
def smooth(solid, big, w, h):
    """Scale2x only rounds corners: a line that is nearly upright keeps one step for each texel. Lay a smooth outline over it, in place"""
    g = [[solid[min(max(y, 0), h - 1) * w + min(max(x, 0), w - 1)] for x in range(-2, w + 2)] for y in range(-2, h + 2)]
    bits = [[sum(r[x + i] << i for i in range(5)) for x in range(w)] for r in g]; full = (1 << 25) - 1
    for y in range(h):
        five = bits[y:y + 5]
        for x in range(w):
            key = five[0][x] | five[1][x] << 5 | five[2][x] << 10 | five[3][x] << 15 | five[4][x] << 20
            if key == 0 or key == full: continue
            if key not in _blocks: _blocks[key] = block(key)
            b = _blocks[key]
            if b:
                for r in range(4): at = (y * 4 + r) * w * 4 + x * 4; big[at:at + 4] = b[r]

def outline(col, w, h):
    """one byte for each pixel at x4: 0 empty, 1 drawn, 2 drawn and see-through (bit 15), or None when all of it is 1. The line between a see-through
    and an opaque part is as smooth as the one round the drawing: the pack tells the framework to read both from our transparency"""
    eq = lambda m, n: m == n; solid = [c != 0 for c in col]; firm = [c != 0 and not c & 0x8000 for c in col]
    if all(firm): return None
    def lines(on):
        if all(on): return bytearray(b'\1') * (w * h * 16)
        big = bytearray(scale2x(scale2x(on, w, h, eq), w * 2, h * 2, eq)); smooth(on, big, w, h); return big
    drawn = lines(solid)
    if firm == solid: return drawn
    if not all(solid):                                    # an empty texel is on the side of its nearest drawn neighbour: only the line between the two parts counts
        firm = spread(firm, [i for i, d in enumerate(solid) if not d], w, h)
    firm = lines(firm); return bytearray(d and 2 - f for d, f in zip(drawn, firm))

def spread(col, outside, w, h):
    """texels that belong to another drawing do as their nearest neighbour inside this one, so that no outline is drawn between the two"""
    todo = set(outside)
    for _ in range(4):
        new = {}
        for i in todo:
            for j, ok in ((i - 1, i % w), (i + 1, i % w < w - 1), (i - w, i >= w), (i + w, i < w * (h - 1))):
                if ok and j not in todo: new[i] = col[j]; break
        for i, c in new.items(): col[i] = c
        todo -= new.keys()
    return col

_drawn = {}; FULL = [bytearray(b'\1' * 4)] * 4
def outline_of(col, w, h, cells=None):
    """outline() of an area, of which only some cells count: (x, y) from its corner. Palettes with the same holes share it"""
    col = [1 | c & 0x8000 if c else 0 for c in col]
    if cells is not None: spread(col, [i for i in range(w * h) if (i % w >> 4, i // w >> 4) not in cells], w, h)
    key = w, struct.pack('<%dH' % len(col), *col)
    if key not in _drawn:
        if len(_drawn) > 40: _drawn.clear()
        _drawn[key] = outline(col, w, h)
    return _drawn[key]

def index_outline(job, px, low, w, h, used):
    """the same for a picture of palette indices, in place: a texel is empty when all the palettes of its place say so. Returns what is drawn, 255 or 0"""
    alpha = bytearray(b'\xff') * (w * h * 16); zones = {}
    if job['cells']:
        for c, pals in used.items(): zones.setdefault((frozenset(pals), job['part'].get(c)), set()).add(c)
    else: zones[frozenset(job['pals']), None] = None
    for (pals, _), cells in zones.items():
        empty = [all(p[v] == 0 for p in pals) for v in range(16 << job['mode'] * 4)]; x0 = y0 = 0; bw, bh = w, h
        if cells:
            x0, y0 = min(x for x, _ in cells) * 16, min(y for _, y in cells) * 16
            bw, bh = min(max(x for x, _ in cells) * 16 + 16, w) - x0, min(max(y for _, y in cells) * 16 + 16, h) - y0
        own = cells and {(x - x0 // 16, y - y0 // 16) for x, y in cells}
        big = outline_of([not empty[v] for y in range(y0, y0 + bh) for v in low[y * w + x0:y * w + x0 + bw]], bw, bh, own)
        if not big: continue
        for y in range(bh):
            for x in range(bw):
                if own and (x >> 4, y >> 4) not in own: continue
                at = (y0 + y) * w + x0 + x; void = empty[low[at]]; k = y * bw * 16 + x * 4; b = [big[i:i + 4] for i in range(k, k + bw * 16, bw * 4)]; near = None
                if not void and b == FULL: continue
                for r in range(4):
                    for q in range(4):
                        i = ((y0 + y) * 4 + r) * w * 4 + (x0 + x) * 4 + q
                        if not b[r][q]: alpha[i] = 0
                        elif empty[px[i]]:                       # drawn over an empty place: the index of the nearest texel that is drawn
                            if near is None:
                                near = [(u, v, low[(y0 + v) * w + x0 + u]) for v in range(max(y - 2, 0), min(y + 3, bh)) for u in range(max(x - 2, 0), min(x + 3, bw)) if not own or (u >> 4, v >> 4) in own]
                                near = [n for n in near if not empty[n[2]]]
                            if near: px[i] = min(near, key=lambda n: (n[0] - x + .375 - q / 4) ** 2 + (n[1] - y + .375 - r / 4) ** 2)[2]
    return alpha

def pass1(job):
    """pass 1 alone, x4: palette indices, or colours for a 16 bit picture. -> (width, height, values, 255 or 0: drawn or not, None for 16 bit)"""
    w, h, px = unpack(job); pal = job['pals'][0] if job['pals'] else None
    near = nearness((lambda v: v) if pal is None else (lambda v: pal[v]))
    zone = None; low = px; used = {}
    if job['cells']:                                             # parts of the picture with different palettes are different drawings, tiles too
        for p, cells in job['cells'].items():
            for c in cells: used.setdefault(c, set()).add(p)
        zone = lambda x, y: (used.get((x, y)), job['part'].get((x, y)))
    px = scale2x(scale2x(px, w, h, near, zone), w * 2, h * 2, near, zone, 32)
    return w, h, px, index_outline(job, px, low, w, h, used) if job['pals'] else None

def kept_empty(col, w, h):
    """the empty texels beside a see-through colour (bit 15). The rounded outline may grow over an empty texel, but not over these: the
    game reads that bit from the original texel, and an empty one would give a solid dark dot round smoke and shadows"""
    if all(col) or not any(c & 0x8000 for c in col): return []
    return [i for i, c in enumerate(col) if not c and any(col[r * w + q] & 0x8000 for r in range(max(i // w - 1, 0), min(i // w + 2, h)) for q in range(max(i % w - 1, 0), min(i % w + 2, w)))]

def clear(plane, w, texels, n=1):
    """empty these texels in a plane at x4, n values for each pixel; True when something was drawn there"""
    S = w * 4 * n; no = bytes(4 * n) if isinstance(plane, bytearray) else [0] * (4 * n); drawn = False
    for i in texels:
        for r in range(4):
            s = (i // w * 4 + r) * S + i % w * 4 * n
            if plane[s:s + 4 * n] != no: plane[s:s + 4 * n] = no; drawn = True
    return drawn

def make_plain(a):
    job, out = a; w, h, px, alpha = pass1(job)
    if not job['pals']: clear(px, w, kept_empty(unpack(job)[2], w, h))       # with a palette the game reads bit 15 from the enlarged picture
    # an index picture is opaque but for the outline: the live palette decides what else is transparent (colour 0x0000)
    tab = {v: (bytes((v, 0, 0, 255)) if job['pals'] else clear16(v)) for v in set(px)}
    png(os.path.join(out, '%08x-%s.png' % (job['crc'], 'index' if job['pals'] else '00000000')), w * 4, h * 4, b''.join([tab[v] for v in px] if alpha is None else [tab[v] if d else bytes(4) for v, d in zip(px, alpha)]))

# ---- pass 2
def read_png(path):
    """8 bit RGB / RGBA, not interlaced -> (w, h, channels, bytes)"""
    d = open(path, 'rb').read(); p = 8; z = b''
    while p < len(d):
        n = struct.unpack_from('>I', d, p)[0]; t = d[p + 4:p + 8]
        if t == b'IHDR': w, h, bits, kind, _, _, lace = struct.unpack_from('>IIBBBBB', d, p + 8)
        elif t == b'IDAT': z += d[p + 8:p + 8 + n]
        p += 12 + n
    if bits != 8 or kind not in (2, 6) or lace: raise ValueError('unexpected PNG format: ' + path)
    c = 3 if kind == 2 else 4; s = w * c; raw = zlib.decompress(z); out = bytearray(); prev = bytearray(s)
    for y in range(h):
        f = raw[y * (s + 1)]; r = bytearray(raw[y * (s + 1) + 1:(y + 1) * (s + 1)])
        if f == 1:
            for i in range(c, s): r[i] = (r[i] + r[i - c]) & 255
        elif f == 2: r = bytearray([(a + b) & 255 for a, b in zip(r, prev)])
        elif f == 3:
            for i in range(s): r[i] = (r[i] + ((r[i - c] if i >= c else 0) + prev[i]) // 2) & 255
        elif f == 4:
            for i in range(s):
                a = r[i - c] if i >= c else 0; b = prev[i]; q = prev[i - c] if i >= c else 0
                pa = abs(b - q); pb = abs(a - q); pc = abs(a + b - 2 * q)
                r[i] = (r[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else q)) & 255
        out += r; prev = r
    return w, h, c, bytes(out)

def pal_crc(p): return zlib.crc32(struct.pack('<%dH' % len(p), *p)) if p else 0

def fill(col, w, h):
    """give transparent texels the colour of the nearest opaque one, so that the model does not draw a dark outline"""
    have = [c != 0 for c in col]; todo = [i for i, a in enumerate(have) if not a]
    for _ in range(2 * PAD):
        new = []; rest = []
        for i in todo:
            x, y = i % w, i // w
            for j, ok in ((i - 1, x > 0), (i + 1, x < w - 1), (i - w, y > 0), (i + w, y < h - 1)):
                if ok and have[j]: new.append((i, col[j])); break
            else: rest.append(i)
        for i, c in new: col[i] = c; have[i] = True
        todo = rest
        if not new: break
    return col

def area_name(job, pal, box, cells): return '%08x-%08x-%d-%d-%d-%d-%d-%d.png' % (job['crc'], pal_crc(pal), *box, *(min(cells) if cells else (0, 0)))

def means(ch, stride, at, w, h, cell):
    """the average colour of every cell x cell square of a w x h picture, in three planes"""
    out = {}
    for y in range(0, h, cell):
        for x in range(0, w, cell):
            cw, n = min(cell, w - x), min(cell, h - y)
            out[x // cell, y // cell] = [sum([sum(p[at + r * stride + x:at + r * stride + x + cw]) for r in range(y, y + n)]) / (cw * n) for p in ch]
    return out

SHIFT = [bytes([min(max(v + d, 0), 255) for v in range(256)]) for d in range(-64, 65)]
def keep_colour(b, stride, at, w, h, want, own):
    """the model moves flat colours by a few levels, which shows where two parts of a sky meet: give every 16 x 16 texel square its
    average colour back. The correction changes smoothly from one square to the next (steps of 4 texels)."""
    have = means(b, stride, at, w, h, 64); off = {c: [a - v for a, v in zip(want[c], m)] for c, m in have.items() if own is None or c in own}
    for (cx, cy), o in off.items():
        for sy in range(4):
            for sx in range(4):
                x, y = cx * 64 + sx * 16, cy * 64 + sy * 16; cw, n = min(16, w - x), min(16, h - y)
                if cw <= 0 or n <= 0: continue
                fx, fy = (sx - 1.5) / 4, (sy - 1.5) / 4; dx, dy = (1 if fx > 0 else -1), (1 if fy > 0 else -1); fx, fy = abs(fx), abs(fy)
                p, q, r = off.get((cx + dx, cy), o), off.get((cx, cy + dy), o), off.get((cx + dx, cy + dy), o)
                for k in range(3):
                    d = round((o[k] * (1 - fx) + p[k] * fx) * (1 - fy) + (q[k] * (1 - fx) + r[k] * fx) * fy)
                    if not d: continue
                    t = SHIFT[min(max(d, -64), 64) + 64]; m = b[k]
                    for i in range(at + y * stride + x, at + (y + n) * stride + x, stride): m[i:i + cw] = m[i:i + cw].translate(t)

def area_colours(job, pal, box, cells, px):
    """the 15 bit colours of an area, 0 in the cells that are not its own; None: nothing is drawn there"""
    x0, y0, w, h = box; W0 = job['w'] * (4 >> job['mode']); col = [px[y * W0 + x] for y in range(y0, y0 + h) for x in range(x0, x0 + w)]
    if pal is not None: col = [pal[v] for v in col]
    if cells: col = [c if ((x0 + i % w) >> 4, (y0 + i // w) >> 4) in cells else 0 for i, c in enumerate(col)]
    return col if any(col) else None

def model_input(job, pal, box, cells, px):
    """an area as the model gets it: (its colours, pass 1 at x2 with a border: width, height, 15 bit colours), or None for an empty area"""
    _, _, w, h = box; col = area_colours(job, pal, box, cells, px)
    if not col: return None
    col = fill(col, w, h); W, H = w + 2 * PAD, h + 2 * PAD; xs = [min(max(x, 0), w - 1) for x in range(-PAD, w + PAD)]
    big = [col[min(max(y, 0), h - 1) * w + x] for y in range(-PAD, h + PAD) for x in xs]
    return col, W * 2, H * 2, scale2x(big, W, H, nearness(lambda v: v))

def scene_colours(job, s, px):
    w, h, cw = s['w'], s['h'], s['cw']; W0 = job['w'] * 4; col = [0] * (w * h)
    for (x, y), (u, v, pal) in s['at'].items():
        for r in range(s['ch']): col[(y + r) * w + x:(y + r) * w + x + cw] = [pal[c] for c in px[(v + r) * W0 + u:(v + r) * W0 + u + cw]]
    return col

def scene_input(job, s, px):
    """the same for a whole background. It goes round: its left border continues on the right"""
    w, h = s['w'], s['h']; col = fill(scene_colours(job, s, px), w, h); W, H = w + 2 * PAD, h + 2 * PAD; big = []
    for y in range(-PAD, h + PAD): r = min(max(y, 0), h - 1) * w; r = col[r:r + w]; big += r[-PAD:] + r + r[:PAD]
    return col, W * 2, H * 2, scale2x(big, W, H, nearness(lambda v: v))

def scene_outline(job, s, px):
    """outline() of a whole background, which goes round"""
    w, h = s['w'], s['h']; col = scene_colours(job, s, px); big = outline_of([c for y in range(h) for c in col[(y + 1) * w - 4:(y + 1) * w] + col[y * w:(y + 1) * w] + col[y * w:y * w + 4]], w + 8, h)
    return big and bytearray(b''.join(big[y * (w + 8) * 4 + 16:y * (w + 8) * 4 + 16 + w * 4] for y in range(h * 4)))

def scene_name(job, i): return '%08x-scene-%d.png' % (job['crc'], i)

def ai_before(a):
    """pass 1 at x2 on the padded colour picture, for every area and background of one picture"""
    job, src = a; _, _, px = unpack(job)
    todo = [(area_name(job, *z), z[1][2], z[1][3], model_input(job, *z, px)) for z in areas(job)]
    todo += [(scene_name(job, i), s['w'], s['h'], scene_input(job, s, px)) for i, s in enumerate(job.get('scenes', ()))]; todo = [z for z in todo if z[3]]
    for name, w, h, (col, W, H, big) in todo:
        look = {v: c16(v) for v in set(col)}
        with open(os.path.join(src + '-colours', name[:-4]), 'w') as f:
            json.dump([[list(k), v] for k, v in means([bytes([look[v][k] for v in col]) for k in range(3)], w, 0, w, h, 16).items()], f)
        tab = {v: c16(v)[:3] + b'\xff' for v in set(big)}
        png(os.path.join(src, name), W, H, b''.join([tab[v] for v in big]))
    return len(todo)

def shown(box, cells):
    """the rectangles of an area that end up in the picture, in texels from its corner"""
    x0, y0, w, h = box
    return [(0, 0, w, h)] if cells is None else [(x * 16 - x0, y * 16 - y0, min(16, w - x * 16 + x0), min(16, h - y * 16 + y0)) for x, y in cells]

DAMAGED = 55, 70     # levels out of 255, in the worst square of 8 x 8 texels and of 4 x 4, see worst()
def worst(b, stride, at, src, W, rows, seen=None):
    """how far the model's picture is from the picture it was given, over 1: damaged. Some graphics cards return noise or stripes for a
    part of a picture and report no error. The average difference is taken in squares of 8 x 8 and 4 x 4 texels, and the larger share of
    its limit counts. The good areas of this game reach 48 and 64.3 (thin lines weigh more in a small square), a square of noise gives 64
    or more. The small squares find a damaged patch that a large one hides in its average.
    b: three planes at x4, src: the same picture before the model, three planes at x2 with the border, seen: plane, 1 where b counts"""
    most = 0
    for x0, y0, w, h in rows:
        cols = (w + 3) // 4
        for y in range(0, h, 8):
            E = [0] * ((w + 7) // 8); N = [0] * len(E)
            for v in range(y, min(y + 8, h), 4):
                err = [0] * cols; n = [0] * cols if seen else [16 * min(4, w - k * 4) * min(4, h - v) for k in range(cols)]
                for r in range((y0 + v) * 4, (y0 + min(v + 4, h)) * 4):
                    i = at + r * stride + x0 * 4; q = (r // 2 + 2 * PAD) * W + (x0 + PAD) * 2
                    for p in (0, 1):                             # every pixel of src became two pixels in this row
                        see = seen and seen[i + p:i + w * 4:2]
                        if see: n = [m + sum(see[k * 8:k * 8 + 8]) for k, m in enumerate(n)]
                        for k in range(3):
                            d = list(map(abs, map(operator.sub, b[k][i + p:i + w * 4:2], src[k][q:q + w * 2])))
                            if see: d = list(map(operator.mul, d, see))
                            err = [e + sum(d[k * 8:k * 8 + 8]) for k, e in enumerate(err)]
                for k, (e, m) in enumerate(zip(err, n)):
                    E[k // 2] += e; N[k // 2] += m
                    if m >= 64: most = max(most, e / (3 * m * DAMAGED[1]))
            for e, m in zip(E, N):
                if m >= 256: most = max(most, e / (3 * m * DAMAGED[0]))
    return most

def from_model(src, dst, name, w, h, rows, own):
    """what the model made of one area or background: (its three planes with the border, their width), or None when it came back damaged"""
    W, H, c, b = read_png(os.path.join(dst, name)); o = PAD * 4
    if (W, H) != ((w + 2 * PAD) * 4, (h + 2 * PAD) * 4): raise ValueError('unexpected size: ' + name)
    sw, _, sc, sb = read_png(os.path.join(src, name)); os.remove(os.path.join(dst, name)); b = [b[k::c] for k in range(3)]
    if worst(b, W, o * W + o, [sb[k::sc] for k in range(3)], sw, rows) > 1: return None
    with open(os.path.join(src + '-colours', name[:-4])) as f: want = {tuple(k): v for k, v in json.load(f)}
    b = [bytearray(p) for p in b]; keep_colour(b, W, o * W + o, w * 4, h * 4, want, own); return b, W

def near_drawn(alpha, S):
    """a mask (one number, 0xff for each pixel) of what is drawn and of 15 pixels round it. An empty pixel there keeps its colour: a texture
    filter mixes it with the edge, and black gave a dark line round every hill and cloud. Further out black makes the files small"""
    m = int.from_bytes(alpha.translate(bytes(1) + b'\xff' * 255), 'little'); full = (1 << len(alpha) * 8) - 1
    for n in 1, 2, 4, 8:
        m |= m << 8 * n | m >> 8 * n; m |= m << 8 * n * S | m >> 8 * n * S; m &= full
    return m

ALPHA = bytes((0, 255, 127)) + bytes(253)      # see outline(), 127 as in clear16()
def ai_after(a):
    """one picture for each palette: pass 1 everywhere, pass 2 in the areas and tiles this palette is used in, with their outline. An
    area or a background that came back damaged keeps pass 1. Returns the number of damaged ones"""
    job, src, dst, out = a; todo = {}; bad = 0; low = unpack(job)[2]      # todo: palette -> [(planes, their width, outline, [(from x, y, to x, y, w, h)] in texels)]
    for pal, (x0, y0, bw, bh), cells in areas(job):
        name = area_name(job, pal, (x0, y0, bw, bh), cells)
        if not os.path.exists(os.path.join(dst, name)): continue
        own = cells and {(x - x0 // 16, y - y0 // 16) for x, y in cells}; rows = shown((x0, y0, bw, bh), cells); got = from_model(src, dst, name, bw, bh, rows, own)
        if got: todo.setdefault(pal, []).append((*got, outline_of(area_colours(job, pal, (x0, y0, bw, bh), cells, low), bw, bh, own), [(x, y, x0 + x, y0 + y, w, h) for x, y, w, h in rows]))
        else: bad += 1
    for i, s in enumerate(job.get('scenes', ())):
        if not os.path.exists(os.path.join(dst, scene_name(job, i))): continue
        got = from_model(src, dst, scene_name(job, i), s['w'], s['h'], [(x, y, s['cw'], s['ch']) for x, y in s['put']], None)
        if not got: bad += 1; continue
        edge = scene_outline(job, s, low)
        for x, y in s['put']: u, v, pal = s['at'][x, y]; todo.setdefault(pal, []).append((*got, edge, [(x, y, u, v, s['cw'], s['ch'])]))
    if not todo: return bad
    w, h, px, alpha = pass1(job); S = w * 4; o = PAD * 4
    for pal, parts in todo.items():
        look = clear16 if pal is None else (lambda v: clear16(pal[v])); tab = {v: look(v) for v in set(px)}
        if pal is None: q = b''.join([tab[v] for v in px]); ch = [bytearray(q[k::4]) for k in range(4)]
        else: raw = bytes(px); ch = [bytearray(raw.translate(bytes([tab[v][k] if v in tab else 0 for v in range(256)]))) for k in range(4)]
        if alpha: ch[3] = bytearray((int.from_bytes(ch[3], 'little') & int.from_bytes(alpha, 'little')).to_bytes(len(alpha), 'little'))
        clear(ch[3], w, kept_empty(low if pal is None else [pal[v] for v in low], w, h))
        for b, W, edge, rows in parts:
            for x, y, tx, ty, cw, chh in rows:
                for r in range(chh * 4):
                    s = (y * 4 + r + o) * W + o + x * 4; t = (ty * 4 + r) * S + tx * 4
                    for k in range(3): ch[k][t:t + cw * 4] = b[k][s:s + cw * 4]
                    s = ((y * 4 + r) * (W - 2 * o) + x * 4); ch[3][t:t + cw * 4] = edge[s:s + cw * 4].translate(ALPHA) if edge else b'\xff' * (cw * 4)
        solid = near_drawn(ch[3], S)
        rgba = bytearray(S * h * 16); rgba[3::4] = ch[3]
        for k in range(3): rgba[k::4] = (int.from_bytes(ch[k], 'little') & solid).to_bytes(len(ch[k]), 'little')
        png(os.path.join(out, '%08x-%08x.png' % (job['crc'], pal_crc(pal))), S, h * 4, bytes(rgba))
    return bad

class Report:
    """progress on the terminal, or one "@fraction text" line at a time for the launcher (--launcher), which closes our stdin to cancel"""
    def __init__(self, launcher):
        self.launcher, self.t0, self.last, self.stop = launcher, time.time(), 0, False
        if launcher:
            self.cancel_fd = 0
            if os.name == 'nt':
                # On Windows a pending read on the launcher's pipe blocks the workers of the pool when they start: keep the pipe
                # for the cancel, and let them inherit NUL. Found and fixed by Gregware-p (BenGlut/MicroMachinesV3Recomp#3).
                self.cancel_fd = os.dup(0)
                with open(os.devnull, 'rb') as nul: os.dup2(nul.fileno(), 0)
            threading.Thread(target=self.watch, daemon=True).start()
    def watch(self):
        while os.read(self.cancel_fd, 64): pass
        self.stop = True
    def __call__(self, part, text, first=False):
        if self.stop: raise KeyboardInterrupt
        if self.launcher and (first or time.time() - self.last > .25):
            self.last = time.time(); print('@%.3f %s' % (part, text), flush=True)
        elif first: print('%4d s  %s' % (time.time() - self.t0, text), flush=True)
    def pool(self, it, n, a, b, text):
        """results of an imap, with progress from a to b"""
        self(a, text, True); out = []
        while True:
            try: out.append(it.next(timeout=.3))
            except StopIteration: return out
            except multiprocessing.TimeoutError: pass
            self(a + (b - a) * len(out) / max(n, 1), '%s: %d of %d' % (text, len(out), n))
    def run(self, cmd, state, **kw):
        """run a program, calling state() while it works; it never outlives us"""
        with tempfile.TemporaryFile() as err:
            p = subprocess.Popen(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=err,
                                 creationflags=getattr(subprocess, 'CREATE_NO_WINDOW', 0), **kw)
            try:
                while p.poll() is None: state(); time.sleep(.2)
            finally:
                if p.poll() is None: p.kill(); p.wait()
            err.seek(0); return p.returncode, err.read().decode(errors='replace')[-600:]

def find_ai(folder):
    exe = next((os.path.join(os.path.abspath(folder), n) for n in ('realesrgan-ncnn-vulkan', 'realesrgan-ncnn-vulkan.exe') if os.path.isfile(os.path.join(folder, n))), None)
    return exe if exe and all(os.path.isfile(os.path.join(folder, 'models', MODEL + '-x2' + e)) for e in ('.bin', '.param')) else None

def get_ai(cache, say):
    """Real-ESRGAN from its own release page, checked, kept in cache for the next time"""
    folder = os.path.join(cache, 'realesrgan-ncnn-vulkan-20220424'); exe = find_ai(folder)
    if exe: return exe
    kind = {'Darwin': 'macos', 'Linux': 'ubuntu', 'Windows': 'windows'}.get(platform.system())
    if kind not in AI_ZIP or (kind == 'ubuntu' and platform.machine() not in ('x86_64', 'AMD64')): raise NoAI('Real-ESRGAN has no download for this system')
    size, digest = AI_ZIP[kind]; url = AI_URL + 'realesrgan-ncnn-vulkan-20220424-%s.zip' % kind; os.makedirs(cache, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='download-', dir=cache) as tmp:
        z = os.path.join(tmp, 'ai.zip'); text = 'Downloading Real-ESRGAN (%d MB, once)' % round(size / 1e6)
        have = lambda: os.path.getsize(z) if os.path.exists(z) else 0
        say(0, text, True)
        if not shutil.which('curl'): raise NoDownload('curl is needed to download Real-ESRGAN')
        code, err = say.run(['curl', '-fsSL', '--retry', '2', '--connect-timeout', '20', '--speed-limit', '1000', '--speed-time', '30', '-o', z, url], lambda: say(.1 * have() / size, text))
        if code: raise NoDownload('Real-ESRGAN could not be downloaded: ' + err.strip())
        with open(z, 'rb') as f: ok = hashlib.sha256(f.read()).hexdigest() == digest
        if not ok: raise NoDownload('the Real-ESRGAN download is damaged')
        new = os.path.join(tmp, 'new'); os.makedirs(os.path.join(new, 'models'))
        with zipfile.ZipFile(z) as a:
            for n in a.namelist():
                b = os.path.basename(n)
                if b.startswith(MODEL + '-x2.'): to = os.path.join(new, 'models', b)
                elif b.startswith(('realesrgan-ncnn-vulkan', 'README', 'LICENSE')) or b.lower().endswith('.dll'): to = os.path.join(new, b)
                else: continue
                with open(to, 'wb') as f: f.write(a.read(n))
        exe = find_ai(new)
        if not exe: raise NoAI('unexpected content in the Real-ESRGAN download')
        os.chmod(exe, 0o755); shutil.rmtree(folder, ignore_errors=True); os.rename(new, folder)
    return find_ai(folder)

def is_ours(out):
    try:
        with open(os.path.join(out, 'Hashes.ini'), encoding='utf-8', errors='replace') as f: return 'made by dbfb_hdpack.py' in f.read(400)
    except OSError: return False

def info(out):
    """(version, passes, pass 2 failed) of a pack that this tool made, else (0, 0, False)"""
    try:
        with open(os.path.join(out, 'Hashes.ini'), encoding='utf-8', errors='replace') as f: t = f.read(400)
    except OSError: return 0, 0, False
    m = re.search(r'version=(\d+) passes=(\d)', t); return (int(m[1]), int(m[2]), 'ai=failed' in t) if m and 'made by dbfb_hdpack.py' in t else (0, 0, False)

def untouched(folder):
    """true when the pack is as this tool left it: no other file and no picture newer than Hashes.ini, which is written last"""
    try:
        t = os.stat(os.path.join(folder, 'Hashes.ini')).st_mtime + 2
        return is_ours(folder) and all(re.fullmatch(r'[0-9a-f]{8}-([0-9a-f]{8}|index)\.png', e.name) and e.stat().st_mtime <= t for e in os.scandir(os.path.join(folder, IMAGES)))
    except OSError: return False

def write_ini(folder, passes, failed):
    with open(os.path.join(folder, 'Hashes.ini'), 'w') as f:
        f.write('; Dragon Ball - Final Bout HD textures, made by dbfb_hdpack.py from your own disc\n; version=%d passes=%d%s\n'
                '# the transparency of a picture says what is see-through; psxrecomp without this option reads it from the original dots\nblend = replacement\n' % (VERSION, passes, ' ai=failed' if failed else ''))

def ai_tool(a, say):
    """(Real-ESRGAN or None, why not, worth another try)"""
    try: exe = find_ai(a.ai) if a.ai != 'download' else get_ai(a.ai_cache or os.path.join(a.out, 'tools'), say)
    except NoAI as e: return None, str(e), isinstance(e, NoDownload)
    if not exe: sys.exit('no realesrgan-ncnn-vulkan with models/%s-x2.bin in %s' % (MODEL, a.ai))
    return exe, None, False

def pass2(exe, jobs, new, say, tmp, pool, start):
    """pass 2 for these jobs, into new; same result as build()"""
    src, dst, hd = (os.path.join(tmp, d) for d in ('src', 'dst', 'hd'))
    for d in (src, src + '-colours', dst, hd): os.makedirs(d)
    n = sum(say.pool(pool.imap_unordered(ai_before, [(j, src) for j in jobs]), len(jobs), start, .45, 'Preparing pass 2'))
    done = lambda: len(os.listdir(dst)); say(.45, 'Pass 2: AI', True)
    code, err = say.run([exe, '-i', os.path.abspath(src), '-o', os.path.abspath(dst), '-n', MODEL, '-s', '2', '-f', 'png'],
                        lambda: say(.45 + .4 * done() / n, 'Pass 2: AI: %d of %d' % (done(), n)), cwd=os.path.dirname(exe))
    if code or done() != n: return 1, 'Real-ESRGAN failed (%d of %d pictures); it needs a graphics card with Vulkan or Metal. %s' % (done(), n, err.strip()), False
    bad = sum(say.pool(pool.imap_unordered(ai_after, [(j, src, dst, hd) for j in jobs]), len(jobs), .85, .99, 'Finishing'))
    if bad * 20 > n: return 1, 'this graphics card returned damaged pictures (%d of %d)' % (bad, n), False
    for f in os.listdir(hd): os.replace(os.path.join(hd, f), os.path.join(new, f))
    return 2, '%d of %d drawings came back damaged from the graphics card and keep pass 1' % (bad, n) if bad else None, False

def build(a, say, tmp, pool):
    """make the pictures in tmp/new; returns (number of passes, why pass 2 is missing or not complete, or None, worth another try)"""
    new = os.path.join(tmp, 'new'); os.makedirs(new); exe, why, again = ai_tool(a, say) if a.ai else (None, None, False)
    if why and a.keep_if_no_ai and is_ours(a.out) and (again or info(a.out)[0] == VERSION): return 0, why, again   # keep the pack that is there
    end = .35 if exe else 1; say(.1, 'Reading the disc', True)
    jobs = collect(a.source); n = len(jobs)
    if not n: sys.exit('no texture found: is it Dragon Ball - Final Bout (Europe)?')
    say.pool(pool.imap_unordered(make_plain, [(j, new) for j in jobs]), n, .1, end, 'Pass 1: clean-up')
    return pass2(exe, jobs, new, say, tmp, pool, end) if exe else (1, why, again)

def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('source'); p.add_argument('--out', required=True); p.add_argument('--ai', nargs='?', const='download')
    p.add_argument('--ai-cache', help='where the downloaded Real-ESRGAN is kept (default: <pack dir>/tools)')
    p.add_argument('--launcher', action='store_true', help=argparse.SUPPRESS); p.add_argument('--moved-from', help=argparse.SUPPRESS)
    p.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 2) // 2)); a = p.parse_args(); a.keep_if_no_ai = a.launcher
    out = os.path.join(a.out, IMAGES); say = Report(a.launcher)
    if os.path.isdir(out) and os.listdir(out) and not is_ours(a.out): sys.exit(out + ' holds a pack that this tool did not make: choose another folder, or move it away')
    os.makedirs(a.out, exist_ok=True)
    for d in os.listdir(a.out):                       # left by a run that was cut short
        if d.startswith('dbfb-hd-') and not os.path.exists(out) and os.path.isdir(os.path.join(a.out, d, 'old')): os.rename(os.path.join(a.out, d, 'old'), out)
        if d.startswith('dbfb-hd-'): shutil.rmtree(os.path.join(a.out, d), ignore_errors=True)
    with tempfile.TemporaryDirectory(prefix='dbfb-hd-', dir=a.out) as tmp, multiprocessing.Pool(a.jobs) as pool:
        passes, why, again = build(a, say, tmp, pool)
        if why: why = ('Pass 2 left out: ' if passes < 2 else '') + ' '.join(why.split())
        if why and not a.launcher: print(why, file=sys.stderr)
        if passes:
            say(.99, 'Installing the pack', True); new = os.path.join(tmp, 'new')
            if os.path.isdir(out):                    # pictures that the player changed are kept aside
                os.rename(out, os.path.join(tmp, 'old') if untouched(a.out) else os.path.join(a.out, 'your-pictures-%d' % time.time()))
            os.rename(new, out); write_ini(a.out, passes, why and passes < 2 and not again)
    if a.moved_from and passes and os.path.realpath(a.moved_from) != os.path.realpath(a.out):    # in 0.1.0 the pack was in the player's folder
        old = os.path.join(a.moved_from, IMAGES)      # removed only when it is unchanged and holds nothing that the new pack does not have
        if untouched(a.moved_from) and set(os.listdir(old)) <= set(os.listdir(out)): shutil.rmtree(old, ignore_errors=True)
        if is_ours(a.moved_from) and not os.path.exists(old):
            for f in ('Hashes.ini', 'status.txt'):
                try: os.remove(os.path.join(a.moved_from, f))
                except OSError: pass
    n = len(os.listdir(out)); text = '%d HD pictures, %s' % (n, 'pass 1 and pass 2 (AI)' if passes == 2 else 'pass 1 only')
    if why: text += '. ' + why[:140]
    with open(os.path.join(a.out, 'status.txt'), 'w') as f: f.write(text + '\n')
    say(1, text, True)

if __name__ == '__main__':
    try: main()
    except KeyboardInterrupt: sys.exit('stopped')
