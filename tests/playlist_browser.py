"""Run the Dev-36 picker and storage switches in the built Thumb image."""
import sys
import struct
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB
from unicorn.arm_const import (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2,
    UC_ARM_REG_R4, UC_ARM_REG_R5, UC_ARM_REG_R6, UC_ARM_REG_R7, UC_ARM_REG_R8,
    UC_ARM_REG_R10, UC_ARM_REG_R11, UC_ARM_REG_SP, UC_ARM_REG_PC, UC_ARM_REG_LR)
sys.path.insert(0, "tools")
import rknano_fw

image = rknano_fw.load(sys.argv[1])
cpu = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
cpu.mem_map(0x3000000, 0x100000)
sp = 0x30ff000
cfg = 0x30103c0
settings = 0x300c190
state = 0x3004e8c
title = 0x300c4ae
put = cpu.mem_write
get = cpu.mem_read
reg = cpu.reg_write
read = cpu.reg_read

def overlay(n):
    m = image.modules[n]
    for k in ('code','data'):
        if m[k+'_len']:
            p = image.l2f(m[k+'_load'])
            put(m[k+'_exec'],bytes(image.d[p:p+m[k+'_len']]))
    cpu.ctl_flush_tb()

def run(start,end):
    reg(UC_ARM_REG_SP,sp)
    cpu.emu_start(start|1,end,count=4000)
    assert read(UC_ARM_REG_PC)==end,hex(read(UC_ARM_REG_PC))

overlay(0)
overlay(22)
reg(UC_ARM_REG_R8,title)
reg(UC_ARM_REG_R4,14)
reg(UC_ARM_REG_R5,0)
put(sp,b'xxxx')
run(0x307aab4,0x306bbca)
assert read(UC_ARM_REG_R0)==9 and get(sp,4)==bytes([14,0,0,0])
overlay(31)
put(0x3077e74,b'\x02')
put(settings+0x30,b'\x10\0')
put(settings+0x42,bytes(2))
reg(UC_ARM_REG_R8,state)
reg(UC_ARM_REG_R10,settings)

def select_storage(kind,active,indexed,dirty,songs,ask=False):
    put(cfg+4,bytes([kind]))
    put(state+0x1ee,struct.pack('<H',int(active==4)))
    put(settings+15,bytes([indexed]))
    put(settings+0x42,bytes([dirty]))
    put(settings+0x30,struct.pack('<H',songs))
    reg(UC_ARM_REG_R5,cfg)
    run(0x307dcb8,0x307dcd6 if ask else 0x307c26e)

for indexed,dirty,songs in [(2,0,5),(4,1,1163),(4,0,0)]:
    overlay(31)
    select_storage(6,2,indexed,dirty,songs)
    select_storage(1,4,indexed,dirty,songs)
    select_storage(14,4,indexed,dirty,songs)
    select_storage(6,4,indexed,dirty,songs,True)
    select_storage(6,2,indexed,dirty,songs)
    select_storage(6,4,indexed,dirty,songs)
overlay(31)
for target in (4,2,4,2,4):
    select_storage(6,target,4,0,1163)
print('SD prompt, decline, valid index and flash switches passed')
for kind in (6,1,14):
    for indexed,active in [(4,4),(4,2),(4,4),(2,4),(2,2)]:
        put(settings+14,bytes([active,indexed]))
        put(cfg+4,bytes([kind]))
        reg(UC_ARM_REG_R5,cfg)
        reg(UC_ARM_REG_R6,0)
        run(0x307c372,0x307be0a)
        assert read(UC_ARM_REG_R6)==0
        assert read(UC_ARM_REG_R0)==1
        want=1 if kind==6 and indexed==active else 3
        assert get(cfg+8,2)==bytes([want,0])
        assert get(settings+15,1)==bytes([indexed])
reg(UC_ARM_REG_R6,cfg)
reg(UC_ARM_REG_R0,14)
run(0x307be2a,0x307be2e)
entry=read(UC_ARM_REG_R0)
ext=struct.unpack('<I',get(entry+4,4))[0]
assert get(ext,4)==b'M3U\0'
for name in (b'M3U',b'MP3',b'FLA',b'WAV'):
    put(sp+32,name)
    reg(UC_ARM_REG_R0,sp+32)
    reg(UC_ARM_REG_R1,ext)
    reg(UC_ARM_REG_R2,32)
    reg(UC_ARM_REG_LR,0x3001001)
    run(0x305d5c8,0x3001000)
    assert read(UC_ARM_REG_R0)==int(name==b'M3U')
run(0x307bf6e,0x307bf72)
put(cfg+12,b'\x01\0')
run(0x307bfd4,0x307bfd8)
assert get(cfg+12,2)==bytes(2)
reg(UC_ARM_REG_R11,cfg)
put(0x307065c,b'\x70\x47')  # stub persistent playlist write
cpu.ctl_flush_tb()
put(title,bytes(2))
run(0x307d680,0x306bbca)
assert get(title,2)==bytes([14,0])
assert read(UC_ARM_REG_R0)==2 and get(read(UC_ARM_REG_R1),4)==bytes([0,0,94,0])
reg(UC_ARM_REG_R8,state)
put(state+0x1cc,bytes([1,0]))
run(0x307dde0,0x307c1ce)
put(state+0x1cc,bytes(2))
run(0x307dde0,0x306bbca)
assert read(UC_ARM_REG_R0)==1 and get(sp-8,2)==bytes([14,0])
for kind in (1,6):
    put(cfg+4,bytes([kind]))
    run(0x307dde0,0x307c1ce)
    run(0x307d680,0x3059f58)
    run(0x307bf6e,0x307bcd0)
    run(0x307bfd4,0x307ba66)
print('M3U picker, list, Back and storage switches passed')
