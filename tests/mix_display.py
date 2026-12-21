"""Exercise the V3.0.0 Now Playing and audio service call sites."""
from pathlib import Path
import struct
import sys
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS
from unicorn.arm_const import (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2,
                               UC_ARM_REG_PC, UC_ARM_REG_SP)
sys.path.insert(0, 'tools')
import rknano_fw as fw

image=fw.load(sys.argv[1])
symbols={n:int(a,16) for a,t,n in (s.split() for s in Path(sys.argv[2]).read_text().splitlines())}
cpu=Uc(UC_ARCH_ARM,UC_MODE_THUMB | UC_MODE_MCLASS)
cpu.mem_map(0x3000000,0x100000)
for i in [0,27,33,35]:
    m=image.modules[i]
    p=image.l2f(m['code_load'])
    cpu.mem_write(m['code_exec'],bytes(image.d[p:p+m['code_len']]))
def run(pc,end,a=0,b=0):
    cpu.reg_write(UC_ARM_REG_SP,0x30ff000)
    cpu.reg_write(UC_ARM_REG_R0,a)
    cpu.reg_write(UC_ARM_REG_R1,b)
    cpu.emu_start(pc|1,end,count=10000)
    assert cpu.reg_read(UC_ARM_REG_PC)==end,hex(cpu.reg_read(UC_ARM_REG_PC))
    assert cpu.reg_read(UC_ARM_REG_SP)==0x30ff000

def write(addr,fmt,*args):
    cpu.mem_write(addr,struct.pack('<'+fmt,*args))

session,fi,screen=0x3090c00,0x300c834,0x3007790
run(0x307ce94,0x307bc98,43,1000)
write(symbols['gl_magic'],'I',0x35334c47)
write(session,'HH',1000,1)
write(fi,'HH',1000,43)
write(fi+0xf2,'H',1)
ptr=0x3041000
write(ptr+12,'I',ptr+256)
write(ptr+256+28,'I',3)
for count,pos in [(15,2),(100,99),(1,0)]:
    write(session+206,'BB',count,pos)
    write(session+6+2*pos,'H',42)
    cpu.mem_write(screen,bytes([255])*640)
    run(0x307ce94,0x307ce98,43,1000)
    frame=cpu.mem_read(screen,640)
    assert all(v==255 for i,v in enumerate(frame) if i%5!=3 or not 40<=i//5<104)
    row=frame[3::5][40:104]
    assert all(v<64 for v in row)
    if count==15:
        assert bytes([42,42,62,0,48,8,6,0,36,62,32,0,46,42,58]) in row
    write(ptr,'HH',1,0x5a)
    run(0x307d7cc,0x306bbca,2,ptr)
    assert cpu.mem_read(ptr,4)==bytes([0,0,0x87,0])
    run(0x3082364,0x3082368,1,ptr)
    assert cpu.reg_read(UC_ARM_REG_R2)==0
    assert cpu.reg_read(UC_ARM_REG_R0)==1
    assert cpu.mem_read(ptr+256+28,4)==bytes([3,0,0,0])
write(fi+2,'H',57)
run(0x307ce94,0x307bc98,57,1000)
run(0x3082364,0x3082368,1,ptr)
assert cpu.reg_read(UC_ARM_REG_R2)==3
print('Mix counter, back navigation and mode routing passed')
