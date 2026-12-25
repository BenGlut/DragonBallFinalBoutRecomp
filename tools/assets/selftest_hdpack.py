#!/usr/bin/env python3
"""selftest_hdpack.py: check dbfb_hdpack.py without any game data, on a made-up disc and made-up pictures. Used by the kit tests.
With --ai it also downloads Real-ESRGAN and runs pass 2; a computer without a usable graphics card must fall back to pass 1."""
import os, struct, subprocess, sys, tempfile, zlib
here = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, here)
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

def background():
    """tiles that touch only in the picture are two drawings; tiles that also touch on the screen are one"""
    d = bytearray(0x2000); d[0:2] = b'\x23\0'; d[0x1000] = 0x22; d[4:8] = bytes((3, 1, 16, 16))   # a 3 x 1 map of 16 x 16 tiles
    struct.pack_into('<3H', d, 8, 0, 1, 2); struct.pack_into('<H', d, 0x1004, 3)
    for i, (u, v) in enumerate(((0, 0), (16, 0), (0, 16))): struct.pack_into('<BBHHH', d, 0x1008 + i * 8, u, v, 0, 0, 10)
    k = hd.drawings(bytes(d)); assert k[10, 0, 0] == k[10, 16, 0] != k[10, 0, 16], 'drawings() joins the wrong tiles'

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
    colours(); background()
    with tempfile.TemporaryDirectory() as t:
        img = bytes((x * 7 + y * 3) & 255 for y in range(16) for x in range(8))                # 16 x 16, 4 bits per pixel
        pal = struct.pack('<16H', *[0] + [0x8000 | k * 2114 for k in range(1, 16)])
        tim = struct.pack('<II', 0x10, 8) + struct.pack('<IHHHH', 44, 0, 480, 16, 1) + pal + struct.pack('<IHHHH', 12 + len(img), 640, 0, 4, 16) + img
        disc(os.path.join(t, 'made-up.bin'), b'TEST.BIN;1', tim); out = os.path.join(t, 'pack')
        subprocess.run([sys.executable, os.path.join(here, 'dbfb_hdpack.py'), os.path.join(t, 'made-up.bin'), '--out', out, '--jobs', '2'] + sys.argv[1:], check=True)
        with open(os.path.join(out, hd.IMAGES, '%08x-index.png' % zlib.crc32(img)), 'rb') as f: b = f.read(24)
        assert struct.unpack('>II', b[16:24]) == (64, 64), 'the picture is not 4 times larger'
        assert hd.is_ours(out), 'Hashes.ini is missing or not marked'
        if '--ai' not in sys.argv: launcher(os.path.join(t, 'made-up.bin'), os.path.join(t, 'launcher-pack'), '%08x-index.png' % zlib.crc32(img))
        with open(os.path.join(out, 'status.txt')) as f: status = f.read().strip()
        print(status)
        if '--ai' in sys.argv: assert 'pass 2 (AI)' in status or 'Real-ESRGAN failed' in status, 'Real-ESRGAN was not downloaded'
    print('dbfb_hdpack self test: OK')

if __name__ == '__main__': main()
