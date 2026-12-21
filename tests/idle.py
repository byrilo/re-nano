"""Verify the assembled idle hook against the approved one-bit animation."""
from pathlib import Path
import struct
import sys
from PIL import Image, ImageSequence
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_HOOK_CODE
from unicorn.arm_const import UC_ARM_REG_PC, UC_ARM_REG_SP, UC_ARM_REG_R7
sys.path.insert(0,'tools')
import rknano_fw as fw

image=fw.load(sys.argv[1])
symbols={n:int(a,16) for a,t,n in (s.split() for s in Path(sys.argv[2]).read_text().splitlines())}
cpu=Uc(UC_ARCH_ARM,UC_MODE_THUMB)
cpu.mem_map(0x03000000,0x100000)
for i in [0,27,35]:
    m=image.modules[i]
    p=image.l2f(m['code_load'])
    cpu.mem_write(m['code_exec'],bytes(image.d[p:p+m['code_len']]))
for fn in [0x30653f8,0x306b9a0,0x3050444]:
    cpu.mem_write(fn,bytes.fromhex('7047'))
cpu.mem_write(0x306ba00,bytes.fromhex('00207047'))

def word(p,v):
    cpu.mem_write(p,struct.pack('<I',v))

def draw(t,active):
    word(0x300c170,t)
    cpu.reg_write(UC_ARM_REG_SP,0x30ff000)
    end=0x307cf58 if active else 0x307cd58
    cpu.emu_start(0x307cd55,end,count=40000)
    assert cpu.reg_read(UC_ARM_REG_PC)==end,hex(cpu.reg_read(UC_ARM_REG_PC))
    assert cpu.reg_read(UC_ARM_REG_SP)==0x30ff000
    if not active:
        assert cpu.reg_read(UC_ARM_REG_R7)==0x300c190
    return cpu.mem_read(0x3007790,640)

flushes=[]
cpu.hook_add(UC_HOOK_CODE,lambda c,pc,size,data: flushes.append(pc),
             begin=0x30653f8,end=0x30653f8)
original=bytes([0x42])*640
cpu.mem_write(0x3007790,original)
word(0x300c804,100)
assert draw(800,False)==original
word(symbols['gl_magic'],0x35334c47)
assert draw(800,False)==original
cpu.mem_write(0x300c3d8,bytes([0xa5]))
assert draw(599,False)==original
i=0
previous=None
changes=0
for f in ImageSequence.Iterator(Image.open('docs/media/idle-cat.gif')):
    pixels=f.convert('1')
    expected=bytes(sum((pixels.getpixel((x,y+j))>0)<<j for j in range(8))
                   for x in range(128) for y in range(0,32,8))
    for _ in range(f.info['duration']//100):
        changes += expected != previous
        previous = expected
        raw=draw(600+10*i,True)
        assert bytes(v for j,v in enumerate(raw) if j%5!=4)==expected,i
        assert raw[4::5]==original[4::5]
        i+=1
assert i==80 and len(flushes)==changes, (i,len(flushes))
word(0x300c804,1400)
assert draw(1400,False)==original
cpu.mem_write(0x306ba00,bytes.fromhex('01207047'))
cpu.ctl_flush_tb()
assert draw(2200,False)==original
print('Idle off, delay, 80 frames, input and timeout passed')
