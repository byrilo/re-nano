"""Check the actual image after all overlays and patches have been applied."""
import re
import struct
import sys
from pathlib import Path

sys.path.insert(0, 'tools')
import rknano_fw

im = rknano_fw.load(sys.argv[1])
menu, player = im.modules[21], im.modules[35]
assert player['code_load'] + player['code_len'] <= menu['code_load']
assert player['bss_exec'] + player['bss_len'] <= (0x03097c00 if '--mp3' in sys.argv else 0x03096400)


def read(mod, address, count):
    m = im.modules[mod]
    rel = address - m['code_exec']
    assert 0 <= rel <= m['code_len'] - count
    start = im.l2f(m['code_load']) + rel
    return im.d[start:start + count]


icon = bytes(int(x, 16) for x in re.findall(r'0x[0-9a-f]{2}',
             Path('patches/daily_icon.inc').read_text()))
assert len(icon) == 40 and read(21, 0x0307b884, 40) == icon
assert read(21, 0x0307b828, 4) == struct.pack('<I', 0x0307b868)
assert read(21, 0x0307b880, 4) == struct.pack('<I', 0x0307b884)
# Long Next enters the new handler. The overlay and long Select retain
# the original instructions, and short Next still increments the cursor.
assert read(21, 0x0307b15c, 4) == bytes.fromhex("00f0f8bb")
assert read(21, 0x0307b2cc, 4) == bytes.fromhex("a87870b1")
assert read(21, 0x0307b2b8, 4) == bytes.fromhex("a878c0b9")
for start, size in [(0x0307b8d0, 0x80), (0x0307b950, 48)]:
    handler = read(21, start, size)
    assert struct.pack('<I', 0x20000004) in handler
    assert struct.pack('<I', 0x20000040) not in handler
assert read(21, 0x0307b2c0, 2) == bytes.fromhex('0628')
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
for start, stop, target in [(0x0307b220, 0x0307b270, 'gl_folder_count'),
                            (0x0307b270, 0x0307b290, 'gl_folder_name')]:
    # The name hook uses a conditional B.W, the count hook uses BL.
    assert start < symbols[target] < player['bss_exec']
    assert read(23, start, stop - start) != bytes(stop - start)
for site in (0x0307d4ba, 0x0307d824, 0x0307d84e):
    hi, lo = struct.unpack('<HH', read(31, site, 4))
    assert hi & 0xfc00 == 0xf400 and lo & 0xf800 == 0xf800
    assert site + 4 - 0x400000 + ((hi & 1023) << 12) + ((lo & 2047) << 1) == 0x0307c798
print('Daily Mix folder and Shuffle image layout passed')

if '--mp3' in sys.argv:
    for site, name in [(0x03081b40, 'gl_mp_size'), (0x03082914, 'gl_mp_read'),
                       (0x03082930, 'gl_mp_tell')]:
        hi, lo = struct.unpack('<HH', read(33, site, 4))
        assert hi & 0xfc00 == 0xf000 and lo & 0xf800 == 0xf800
        assert site + 4 + ((hi & 1023) << 12) + ((lo & 2047) << 1) == symbols[name]
    print('MP3 hooks passed')
