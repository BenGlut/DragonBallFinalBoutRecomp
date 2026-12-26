#!/usr/bin/env python3
"""selftest_hdpack.py: check dbfb_hdpack.py without any game data, on a made-up disc and made-up pictures. Used by the kit tests.
With --ai it also downloads Real-ESRGAN and runs pass 2; a computer without a usable graphics card must fall back to pass 1."""
import os, random, shutil, struct, subprocess, sys, tempfile, time, zlib
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here); sys.dont_write_bytecode = True
import dbfb_hdpack as hd
cpp = os.path.join(here, '..', '..', 'mods', 'plugins', 'dbfb_hd_textures.cpp')     # the launcher's copy of the version
if os.path.isfile(cpp):
    with open(cpp, encoding='utf-8') as f: v = int(f.read().split('kToolVersion = ')[1].split(';')[0])
    assert v == hd.VERSION, 'kToolVersion (%d) and VERSION (%d) differ: the launcher would make the pack at every start' % (v, hd.VERSION)

def colours():
    """a picture that came back from the AI pass a few levels off gets its average colour back"""
    w = h = 64; want = {(x, y): [96.0, 128.0, 200.0] for x in range(4) for y in range(4)}      # 64 x 64 texels, 16 x 16 per square
    planes = [bytearray([v + d]) * (w * 4 * h * 4) for v, d in ((96, 5), (128, -7), (200, 3))]
    hd.keep_colour(planes, w * 4, 0, w * 4, h * 4, want, None)
    assert [set(p) for p in planes] == [{96}, {128}, {200}], 'keep_colour() left a colour shift'

def damage():
    """a graphics card that returns noise or stripes for a part of a picture: the area keeps pass 1, a good one gets pass 2.
    The last case is a patch of 8 x 8 texels across four large squares: only the small squares see it"""
    rnd = random.Random(1); w = h = 32                                                      # texels, in two areas with a palette each
    pals = [tuple(0x8000 | (k * 2 + 1) * (1 << 5 * i) | 0x0c63 for k in range(16)) for i in (0, 1)]
    img = bytes((x // 4 + y // 8) % 8 * 17 for y in range(h) for x in range(w // 2)); cells = ({(0, 0), (0, 1)}, {(1, 0), (1, 1)})
    job = dict(crc=1, mode=0, w=w // 4, h=h, img=img, pals=pals, cells=dict(zip(pals, cells)), part={}, effect=False)
    names = [hd.area_name(job, *a) for a in hd.areas(job)]
    noise = lambda v, y: rnd.randrange(256)
    for spoil, box in ((None, None), (noise, (-99, 0, 999, 40)), (lambda v, y: 255 - 85 * (y % 4), (-99, 0, 999, 40)), (noise, (16, 16, 48, 48))):   # box: pixels of the area
        with tempfile.TemporaryDirectory() as t:
            src, dst, out = (os.path.join(t, d) for d in ('src', 'dst', 'out'))
            for d in (src, src + '-colours', dst, out): os.makedirs(d)
            assert hd.ai_before((job, src)) == 2
            for i, name in enumerate(names):                                               # the model: the same picture, twice as large
                W, H, _, b = hd.read_png(os.path.join(src, name)); o = hd.PAD * 4; rows = []
                for y in range(H * 2):
                    row = bytearray(b''.join(b[(y // 2 * W + x) * 4:(y // 2 * W + x) * 4 + 4] * 2 for x in range(W)))
                    if spoil and not i and o + box[1] <= y < o + box[3]:
                        for x in range(len(row)):
                            if x % 4 < 3 and box[0] <= x // 4 - o < box[2]: row[x] = spoil(row[x], y)
                    rows.append(bytes(row))
                hd.png(os.path.join(dst, name), W * 2, H * 2, b''.join(rows))
            bad = hd.ai_after((job, src, dst, out)); made = sorted(os.listdir(out)); good = sorted('%08x-%08x.png' % (1, hd.pal_crc(p)) for p, _, _ in hd.areas(job)[1 if spoil else 0:])
            assert (bad, made) == (1 if spoil else 0, good), 'damaged areas: %d, pictures: %s' % (bad, made)
            if not spoil:
                names2, most = hd.check_old((job, out, src)); assert sorted(names2) == good and most < .4, 'a good pack is refused: %r' % most

def outline():
    """a round drawing: its outline grows over empty texels when the drawing is solid, never beside a see-through colour (bit 15), where
    the game would draw solid dark dots. A pack made before version 3 is corrected to the very same file"""
    w = h = 16; inside = [(x - 7.5) ** 2 + (y - 7.5) ** 2 < 30 for y in range(h) for x in range(w)]; v = [5 if d else 0 for d in inside]
    img = bytes(v[i] | v[i + 1] << 4 for i in range(0, w * h, 2)); cells = {(0, 0)}
    for bit in (0, 0x8000):
        pal = (0,) + (0x2529 | bit,) * 15; job = dict(crc=2, mode=0, w=w // 4, h=h, img=img, pals=[pal], cells={pal: cells}, part={}, effect=False)
        with tempfile.TemporaryDirectory() as t:
            src, dst, old, new, fixed = (os.path.join(t, d) for d in ('src', 'dst', 'old', 'new', 'fixed'))
            for d in (src, src + '-colours', dst, old, new, fixed): os.makedirs(d)
            name, = [hd.area_name(job, *a) for a in hd.areas(job)]; out = '%08x-%08x.png' % (job['crc'], hd.pal_crc(pal)); beside = hd.kept_empty
            for folder in (old, new):
                hd.ai_before((job, src)); W, H, c, b = hd.read_png(os.path.join(src, name))    # the model: the same picture, twice as large
                hd.png(os.path.join(dst, name), W * 2, H * 2, b''.join(b[(y // 2 * W + x // 2) * c:(y // 2 * W + x // 2) * c + 3] + b'\xff' for y in range(H * 2) for x in range(W * 2)))
                hd.kept_empty = beside if folder == new else lambda *a: []
                try: assert hd.ai_after((job, src, dst, folder)) == 0
                finally: hd.kept_empty = beside
            grown = [sum(1 for i, a in enumerate(hd.read_png(os.path.join(d, out))[3][3::4]) if a and not inside[i // (w * 4) // 4 * w + i % (w * 4) // 4]) for d in (old, new)]
            assert grown[0] and grown[1] == (0 if bit else grown[0]), 'outline: %r pixels over empty texels, bit 15 %x' % (grown, bit)
            names, most = hd.check_old((job, old, fixed)); assert names == [out] and most < .4 and os.listdir(fixed) == ([out] if bit else [])
            if bit: assert open(os.path.join(fixed, out), 'rb').read() == open(os.path.join(new, out), 'rb').read(), 'the corrected picture is not the new one'

def moves(t, source, out, name):
    """in 0.1.0 the pack was in the player's own folder. An unchanged one moves; one with an added or changed picture, or that this tool
    did not make, stays as it is and a new pack is made"""
    pic = lambda d, n=name: os.path.join(d, hd.IMAGES, n)
    def old_pack(folder):
        d = os.path.join(t, folder); shutil.copytree(out, d); os.makedirs(os.path.join(d, 'replacements')); ini = os.path.join(d, 'Hashes.ini')
        with open(ini) as f: text = f.read()
        with open(ini, 'w') as f: f.write(text.replace('version=%d' % hd.VERSION, 'version=1'))
        return d
    def move(old, new):
        subprocess.run([sys.executable, os.path.join(here, 'dbfb_hdpack.py'), source, '--out', os.path.join(t, new), '--jobs', '2', '--moved-from', old], check=True, stdout=subprocess.DEVNULL)
        assert os.listdir(pic(os.path.join(t, new), '')) == [name], 'the moved pack is not complete'
        assert hd.info(os.path.join(t, new))[0] == hd.VERSION; return os.stat(pic(os.path.join(t, new))).st_ino
    def content(d): return {f: open(pic(d, f), 'rb').read() for f in os.listdir(pic(d, ''))}
    same = old_pack('same'); inode = os.stat(pic(same)).st_ino
    assert move(same, 'new') == inode, 'the pack was made again instead of moved'
    assert os.listdir(same) == ['replacements'], 'the old pack is still there: %r' % os.listdir(same)
    changed = old_pack('changed'); added = old_pack('added'); other = old_pack('other'); theirs = old_pack('theirs')
    with open(pic(changed), 'ab') as f: f.write(b'mine')
    os.utime(pic(changed), (time.time() + 60,) * 2)
    for f in (pic(added, '12345678-index.png'), pic(other, 'mine.png'), os.path.join(theirs, 'Hashes.ini')): open(f, 'w').close()
    for k, d in enumerate((changed, added, other, theirs)):
        before = content(d); move(d, 'stay-%d' % k); assert before == content(d) and os.path.isfile(os.path.join(d, 'Hashes.ini')), 'the pack of the player was touched: ' + d
    move(changed, 'changed'); kept = [f for f in os.listdir(changed) if f.startswith('your-pictures-')]          # made again in the same folder
    assert len(kept) == 1, "the player's pictures were not kept aside"
    with open(os.path.join(changed, kept[0], name), 'rb') as f: assert f.read().endswith(b'mine')

def background():
    """tiles that touch only in the picture are two drawings; tiles that also touch on the screen are one"""
    d = bytearray(0x2000); d[0:2] = b'\x23\0'; d[0x1000] = 0x22; d[4:8] = bytes((3, 1, 16, 16))   # a 3 x 1 map of 16 x 16 tiles
    struct.pack_into('<3H', d, 8, 0, 1, 2); struct.pack_into('<H', d, 0x1004, 3)
    for i, (u, v) in enumerate(((0, 0), (16, 0), (0, 16))): struct.pack_into('<BBHHH', d, 0x1008 + i * 8, u, v, 0, 0, 10)
    k = hd.drawings(bytes(d)); assert k[10, 0, 0] == k[10, 16, 0] != k[10, 0, 16], 'drawings() joins the wrong tiles'

def sky():
    """a background whose tiles lie in the picture in another order than on the screen: the model gets it as the game shows it, going round,
    so a model that looks at the neighbours leaves no line at the borders of the tiles. Alone, each tile gets one"""
    n = 8; grey = tuple(0x8000 | k * 1057 for k in range(8, 24)); shade = lambda x: min(x, 127 - x) // 4                  # up, then down: goes round
    place = [(i * 5 + 3) % n for i in range(n)]; row = [0] * (n * 16)                                                    # where tile i is in the picture
    for i, c in enumerate(place): row[c * 16:c * 16 + 16] = [shade(i * 16 + x) for x in range(16)]
    img = bytes(row[x] | row[x + 1] << 4 for x in range(0, n * 16, 2)) * 32
    d = bytearray(0x2000); d[0:2] = b'\x23\0'; d[0x1000] = 0x22; d[4:8] = bytes((n, 2, 16, 16)); struct.pack_into('<16H', d, 8, *range(n), *range(n)); struct.pack_into('<H', d, 0x1004, n)
    for i, c in enumerate(place): struct.pack_into('<BBHHH', d, 0x1008 + i * 8, c * 16, 0, 480 << 6, 0, 10)
    s = hd.scene(bytes(d), dict(x=640, y=0, w=n * 4, h=32, cx=0, cy=480, cw=16, clut=grey)); assert s['put'] == [(i * 16, 0) for i in range(n)], 'scene(): %r' % s['put']
    cells = {grey: {(x, y) for x in range(n) for y in range(2)}}; worst = []
    for scenes in ([s], []):
        job = dict(crc=3, mode=0, w=n * 4, h=32, img=img, pals=[grey], cells=cells, part={(x, y): (x, y) for x, y in cells[grey]}, scenes=scenes, effect=False)
        with tempfile.TemporaryDirectory() as t:
            src, dst, out = (os.path.join(t, d) for d in ('src', 'dst', 'out'))
            for d in (src, src + '-colours', dst, out): os.makedirs(d)
            assert hd.ai_before((job, src)) == (1 + n if scenes else 2 * n)                                             # the row below is in no tile
            for name in os.listdir(src):                                                                                # the model: twice as large, and soft
                W, H, _, b = hd.read_png(os.path.join(src, name)); rows = []
                for y in range(H):
                    v = [b[(y * W + min(max(x + k, 0), W - 1)) * 4] for x in range(W) for k in range(-6, 7)]; v = [sum(v[x * 13:x * 13 + 13]) // 13 for x in range(W)]
                    rows += [b''.join(bytes((c, c, c, 255)) * 2 for c in v)] * 2
                hd.png(os.path.join(dst, name), W * 2, H * 2, b''.join(rows))
            assert hd.ai_after((job, src, dst, out)) == 0; W, _, _, b = hd.read_png(os.path.join(out, '%08x-%08x.png' % (3, hd.pal_crc(grey))))
        line = [b[(32 * W + c * 64 + x) * 4] for c in place for x in range(64)]; step = [abs(line[x] - line[x - 1]) for x in range(len(line))]
        worst.append((max(step[::64]), max(step[x] for x in range(len(step)) if x % 64)))
    assert worst[0][0] <= worst[0][1] < worst[1][0], 'lines at the borders of the tiles: %r' % worst

def disc(path, name, data):
    """a raw disc image with one file"""
    def entry(lba, size, flags, n): return struct.pack('<BBIIII7sBBBHHB', 33 + len(n) + (len(n) + 1) % 2, 0, lba, 0, size, 0, bytes(7), flags, 0, 0, 1, 0, len(n)) + n + bytes((len(n) + 1) % 2)
    root = entry(18, 2048, 2, b'\0') + entry(18, 2048, 2, b'\1') + entry(19, len(data), 0, name)
    pvd = bytearray(2048); pvd[0:6] = b'\1CD001'; r = entry(18, 2048, 2, b'\0'); pvd[156:156 + len(r)] = r
    sectors = [bytes(2048)] * 16 + [bytes(pvd), bytes(2048), root.ljust(2048, b'\0')] + [data[i:i + 2048].ljust(2048, b'\0') for i in range(0, len(data), 2048)]
    with open(path, 'wb') as f:
        for s in sectors: f.write(bytes(24) + s + bytes(280))

def launcher(source, out, reference):
    """called as the launcher does, with stdin held open: it must finish, and stop when stdin closes (test after Gregware-p's for Micro Machines V3)"""
    cmd = [sys.executable, os.path.join(here, 'dbfb_hdpack.py'), source, '--jobs', '2', '--launcher', '--out']
    with tempfile.TemporaryFile() as log, subprocess.Popen(cmd + [out], stdin=subprocess.PIPE, stdout=log) as p:
        try: p.wait(timeout=60)
        except subprocess.TimeoutExpired: p.kill(); raise AssertionError('stalled with stdin open, as the launcher holds it') from None
        log.seek(0); lines = log.read().splitlines()
        assert p.returncode == 0 and lines and lines[-1].startswith(b'@1.000 '), 'launcher mode failed: %r' % lines[-3:]
    a, b = (open(os.path.join(d, hd.IMAGES, reference), 'rb').read() for d in (out, os.path.join(os.path.dirname(out), 'pack')))
    assert a == b, 'the launcher and the command line give different pictures'
    say = subprocess.run([sys.executable, '-c', 'import sys, time; sys.path.insert(0, %r); import dbfb_hdpack as hd\n'
                          'r = hd.Report(True); print("ready", flush=True)\n'
                          'for i in range(100):\n time.sleep(.1)\n if r.stop: print("cancelled"); break' % here],
                         stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=30).stdout
    assert 'cancelled' in say, 'closing stdin does not cancel'

def main():
    colours(); background(); sky(); damage(); outline()
    with tempfile.TemporaryDirectory() as t:
        img = bytes((x * 7 + y * 3) & 255 for y in range(16) for x in range(8))                # 16 x 16, 4 bits per pixel
        pal = struct.pack('<16H', *[0] + [0x8000 | k * 2114 for k in range(1, 16)])
        tim = struct.pack('<II', 0x10, 8) + struct.pack('<IHHHH', 44, 0, 480, 16, 1) + pal + struct.pack('<IHHHH', 12 + len(img), 640, 0, 4, 16) + img
        disc(os.path.join(t, 'made-up.bin'), b'TEST.BIN;1', tim); out = os.path.join(t, 'pack')
        subprocess.run([sys.executable, os.path.join(here, 'dbfb_hdpack.py'), os.path.join(t, 'made-up.bin'), '--out', out, '--jobs', '2'] + sys.argv[1:], check=True)
        with open(os.path.join(out, hd.IMAGES, '%08x-index.png' % zlib.crc32(img)), 'rb') as f: b = f.read(24)
        assert struct.unpack('>II', b[16:24]) == (64, 64), 'the picture is not 4 times larger'
        assert hd.is_ours(out), 'Hashes.ini is missing or not marked'
        if '--ai' not in sys.argv: moves(t, os.path.join(t, 'made-up.bin'), out, '%08x-index.png' % zlib.crc32(img)); launcher(os.path.join(t, 'made-up.bin'), os.path.join(t, 'launcher-pack'), '%08x-index.png' % zlib.crc32(img))
        with open(os.path.join(out, 'status.txt')) as f: status = f.read().strip()
        print(status)
        if '--ai' in sys.argv: assert 'pass 2 (AI)' in status or 'Real-ESRGAN failed' in status, 'Real-ESRGAN was not downloaded'
    print('dbfb_hdpack self test: OK')

if __name__ == '__main__': main()
