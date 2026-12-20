"""Check the actual image after all overlays and patches have been applied."""
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, 'tools')
import rknano_fw

im = rknano_fw.load(sys.argv[1])
menu, player = im.modules[21], im.modules[35]
# The resource table stores 36 boot frames and two static logos.
base = next(s["offset"] for s in im.sections if s["name"] == "images")
seen = set()
for kind, number, bits in rknano_fw.parse_patches(["@patches/daily_poweron.patch"]):
    if kind != "poweron":
        continue
    seen.add(number)
    for idx in ([239, 0] if number == 35 else [1] if number == 36 else [204 + number]):
        start = base + struct.unpack_from("<I", im.d, base + 44 + 16 * idx)[0]
        words = struct.unpack_from("<4096H", im.d, start)
        assert all(v == (0 if bits[i // 8] & (128 >> (i % 8)) else 65535)
                   for i, v in enumerate(words))
assert seen == set(range(37))
print("Boot and shutdown frames passed")

assert player['code_load'] + player['code_len'] <= menu['code_load']
assert player['bss_exec'] + player['bss_len'] <= (0x0309a000 if '--mp3' in sys.argv else 0x03098400)


def read(mod, address, count):
    m = im.modules[mod]
    rel = address - m['code_exec']
    assert 0 <= rel <= m['code_len'] - count
    start = im.l2f(m['code_load']) + rel
    return im.d[start:start + count]


icon = bytes(int(x, 16) for x in re.findall(r'0x[0-9a-f]{2}',
             Path('patches/daily_icon.inc').read_text()))
assert len(icon) == 40 and read(21, 0x0307b884, 40) == icon
assert read(21, 0x0307b828, 4) == struct.pack('<I', 0x0307ba70)
assert read(21, 0x0307ba88, 8) == struct.pack('<II', 0x0307b884, 0x0307ba90)
# Long Next enters the new handler. The overlay and long Select retain
# the original instructions, and short Next still increments the cursor.
assert read(21, 0x0307b15c, 4) == bytes.fromhex("00f0f8bb")
assert read(21, 0x0307b2cc, 4) == bytes.fromhex("a87870b1")
assert read(21, 0x0307b2b8, 4) == bytes.fromhex("a878c0b9")
for start, size in [(0x0307b8d0, 0x80), (0x0307b950, 48)]:
    handler = read(21, start, size)
    assert struct.pack('<I', 0x20000004) in handler
    assert struct.pack('<I', 0x20000040) not in handler
assert read(21, 0x0307b2c0, 2) == bytes.fromhex('0728')
assert read(21, 0x0307ae89, 2) == bytes.fromhex('0b0b')
assert read(23, 0x0307b15e, 2) == bytes.fromhex('5a22')
assert read(23, 0x0307b200, 2) == bytes.fromhex('852a')
symbols = {name: int(addr, 16) for addr, kind, name in
           (line.split() for line in Path('out/gen/play.nm').read_text().splitlines())}
# Positive Thumb BL, within 4 MiB.
hi, lo = struct.unpack('<HH', read(33, 0x0308238a, 4))
assert hi & 0xfc00 == 0xf000 and lo & 0xf800 == 0xf800
assert 0x0308238e + ((hi & 1023) << 12) + ((lo & 2047) << 1) == symbols['gl_mix_advance']
def branch(mod, site, link=True):
    hi, lo = struct.unpack('<HH', read(mod, site, 4))
    assert hi & 0xfc00 == 0xf000
    assert lo & 0xf800 == (0xf800 if link else 0xb800)
    return site + 4 + ((hi & 1023) << 12) + ((lo & 2047) << 1)


assert branch(23, 0x0307aac6, False) == 0x0307b270
assert read(23, 0x0307b290, 4) == bytes.fromhex('2de9f04f')
assert branch(23, 0x0307b20e) == symbols['gl_folder_key']
assert branch(23, 0x0307b24e) == symbols['gl_folder_count']
# Conditional BEQ.W to the resident title mapper (positive, below 256 KiB).
hi, lo = struct.unpack('<HH', read(23, 0x0307b276, 4))
assert hi & 0xffc0 == 0xf000 and lo & 0xf800 == 0x8000
assert 0x0307b27a + ((hi & 63) << 12) + ((lo & 2047) << 1) == symbols['gl_folder_name']
for site in (0x0307d4ba, 0x0307d824, 0x0307d84e):
    hi, lo = struct.unpack('<HH', read(31, site, 4))
    assert hi & 0xfc00 == 0xf400 and lo & 0xf800 == 0xf800
    assert site + 4 - 0x400000 + ((hi & 1023) << 12) + ((lo & 2047) << 1) == 0x0307c798
assert read(23, 0x0307b24c, 2) == bytes.fromhex("039a")  # caller of the stock list refill
assert read(31, 0x0307e000, 512).find("Shuffle Folder".encode("utf-16le")) >= 0
for site, dest, link in [(0x0307d75c, 0x0307e160, True),
                         (0x0307cc08, 0x0307e200, True), (0x0307cc2a, 0x0307e260, True),
                         (0x0307ccbc, 0x0307e260, True), (0x0307cce8, 0x0307e260, True),
                         (0x0307cd32, 0x0307e0a0, True), (0x0307ca34, 0x0307cb72, False),
                         (0x0307dc96, 0x0307e000, True), (0x0307dc54, 0x0307e080, True),
                         (0x0307db54, 0x0307e000, True), (0x0307db64, 0x0307e080, True),
                         (0x0307caf2, 0x0307e0a0, True), (0x0307ccda, 0x0307e0a0, True),
                         (0x0307d32a, 0x0307e0e0, False), (0x0307d778, 0x0307e110, False),
                         (0x0307dde0, 0x0307e150, True)]:
    assert branch(31, site, link) == dest
assert read(31, 0x0307e1f0, 8) == bytes(8)
assert b'DMIXQUA.DAT' in im.d and b'DMIXFVA.DAT' in im.d
assert b'DMIXSTA.DAT' not in im.d
print('Daily Mix folder and Shuffle image layout passed')

if '--mp3' in sys.argv:
    for site, name in [(0x03081b40, 'gl_mp_size'), (0x03082914, 'gl_mp_read'),
                       (0x03082930, 'gl_mp_tell')]:
        hi, lo = struct.unpack('<HH', read(33, site, 4))
        assert hi & 0xfc00 == 0xf000 and lo & 0xf800 == 0xf800
        assert site + 4 + ((hi & 1023) << 12) + ((lo & 2047) << 1) == symbols[name]
    print('MP3 hooks passed')
