"""Run with python tests/settings.py out/NANOV300.IMG (requires Unicorn 2)."""
import struct
import sys
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB
from unicorn.arm_const import (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R4,
                               UC_ARM_REG_R5, UC_ARM_REG_R6, UC_ARM_REG_R7,
                               UC_ARM_REG_R8, UC_ARM_REG_PC)
sys.path.insert(0, 'tools')
import rknano_fw as fw

im = fw.load(sys.argv[1])
for lang, name in enumerate(fw.LANGS):
    menu = im.lang_text(lang, 0xf0) - 58
    node = im.lang_text(lang, 0x84) - 58
    assert struct.unpack_from('<H', im.d, menu + 14)[0] == 11
    assert struct.unpack_from('<5H', im.d, menu + 28) == (0x86, 0x84, 0x94, 0x95, 0x96)
    for sid, prev, nxt in [(0x94,0x84,0x95),(0x95,0x94,0x96),(0x96,0x95,0xffff)]:
        slot = im.lang_text(lang,sid)
        assert struct.unpack_from('<HH', im.d, slot-50) == (prev,nxt)
    labels = [im.d[im.lang_text(lang,sid):im.lang_text(lang,sid)+200].decode('utf-16le').split(chr(0))[0]
              for sid in (0x88,0x89,0x94,0x95)]
    assert len(set(labels)) == 4, (name,labels)
    if name == 'en':
        assert labels == ['Artists','Album Artists','Visualizer','Track Order']
    assert struct.unpack_from('<HHH', im.d, node + 14) == (2, 0xf8, 0xf9)
    title = im.d[node+58:node+258].decode('utf-16le').split(chr(0))[0]
    assert title == ('Автозапуск' if name == 'ru' else 'Auto Resume'), (name, title)

cpu = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
cpu.mem_map(0x03000000, 0x100000)
switch = 0x0300c3d1
entry, state, header = 0x300e920, 0x300e8fc, 0x300f000

def overlay(index):
    m = im.modules[index]
    start = im.l2f(m['code_load'])
    cpu.mem_write(m['code_exec'], bytes(im.d[start:start+m['code_len']]))
    cpu.ctl_flush_tb()

def run(start, end):
    cpu.emu_start(start | 1, end, count=200)
    assert cpu.reg_read(UC_ARM_REG_PC) == end, (hex(cpu.reg_read(UC_ARM_REG_PC)), flags, node, cpu.mem_read(start,4).hex())

from unicorn.arm_const import UC_ARM_REG_SP
from pathlib import Path
overlay(35)
nm=Path(sys.argv[2] if len(sys.argv)>2 else "out/gen/play.nm")
magic=next(int(s.split()[0],16) for s in nm.read_text().splitlines() if s.endswith(" gl_magic"))
cpu.mem_write(magic,struct.pack("<I",0x35334c47))
cpu.reg_write(UC_ARM_REG_SP,0x30ff000)
overlay(32)
cpu.reg_write(UC_ARM_REG_R4, entry)
cpu.reg_write(UC_ARM_REG_R6, state)
cpu.reg_write(UC_ARM_REG_R8, entry)
cpu.mem_write(entry+20, struct.pack('<I', header))
for flags in range(256):
    for node, mask in [(0x84, 2), (0x86, 1), (0xf7, 0)]:
        cpu.reg_write(UC_ARM_REG_R5, node)
        cpu.mem_write(header, struct.pack('<H', node))
        cpu.mem_write(switch, bytes([flags]))
        cpu.mem_write(entry+12, bytes([7, 0]))
        run(0x307b490, 0x307b494)
        assert cpu.mem_read(entry+16, 2) == bytes([int(not flags & mask) if mask else 7, 0])
        for choice in (0, 1):
            cpu.mem_write(switch, bytes([flags]))
            cpu.reg_write(UC_ARM_REG_R0, 0xf8+choice)
            cpu.reg_write(UC_ARM_REG_R1, choice)
            run(0x307b53c, 0x307d090)
            assert cpu.mem_read(switch, 1)[0] == (flags & ~mask if choice else flags | mask)
            assert cpu.reg_read(UC_ARM_REG_R0) == (0 if mask else 0xf8+choice)

    for node, shift, maximum in [(0x94,4,flags>>6),(0x95,2,3)]:
        cpu.reg_write(UC_ARM_REG_R5,node)
        cpu.mem_write(header,struct.pack('<H',node))
        cpu.mem_write(switch,bytes([flags]))
        run(0x307b490,0x307b494)
        value = (flags>>shift)&3
        assert cpu.mem_read(entry+16,2)[0] == (value if value <= maximum else 0)
        for choice in range(4):
            cpu.mem_write(switch,bytes([flags]))
            cpu.reg_write(UC_ARM_REG_R1,choice)
            cpu.reg_write(UC_ARM_REG_R0,(0x8c if node == 0x94 else 0x90)+choice)
            run(0x307b53c,0x307d090)
            assert cpu.mem_read(switch,1)[0] == (((flags & ~(3<<shift)) | (choice<<shift)) if choice<=maximum else flags)
idle = switch+7
cpu.reg_write(UC_ARM_REG_R5,0x96)
cpu.mem_write(header, struct.pack('<H',0x96))
for marker in [0,255,1,0xa5]:
    cpu.mem_write(idle,bytes([marker]))
    run(0x307b490,0x307b494)
    assert cpu.mem_read(entry+16,2)==bytes([int(marker==0xa5),0])
for choice in [1,0]:
    cpu.reg_write(UC_ARM_REG_R0,0xf8+choice)
    cpu.reg_write(UC_ARM_REG_R1,choice)
    run(0x307b53c,0x307d090)
    assert cpu.mem_read(idle,1)[0] == 0xa5*choice
cpu.reg_write(UC_ARM_REG_R5,switch-0x241)
cpu.reg_write(UC_ARM_REG_R6,0)
cpu.mem_write(switch,bytes([255])*8)
run(0x307c6f6,0x307c6fe)
assert cpu.mem_read(switch,8)==bytes([0,0,255,255,255,255,255,0])
overlay(1)
assert cpu.mem_read(0x307aa3e, 4) == bytes.fromhex('aff30080')
cpu.reg_write(UC_ARM_REG_R4, entry)
cpu.reg_write(UC_ARM_REG_R6, 0)
cpu.reg_write(UC_ARM_REG_R7, switch-0x241)
for saved in range(256):
    cpu.mem_write(entry+0x241, bytes([saved]))
    cpu.mem_write(entry+0x248,bytes([saved]))
    run(0x307b192, 0x307b1a2)
    assert cpu.mem_read(idle,1)[0] == saved
    assert cpu.mem_read(switch, 1)[0] == saved
print("Music menu, both switches, stock Folder Jumping, update and boot checks passed")
