"""Run the compiled mod39 record builder and mod40 comparator with a mock DB."""
import sys
import struct
from pathlib import Path
from functools import cmp_to_key
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_HOOK_CODE
from unicorn.arm_const import (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2,
                               UC_ARM_REG_R3, UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_PC)
sys.path.insert(0, 'tools')
import rknano_fw as fw

image = fw.load(sys.argv[1])
symbols = {n:int(a,16) for a,t,n in (s.split() for s in Path(sys.argv[2]).read_text().splitlines())}
cpu = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
cpu.mem_map(0x03000000, 0x100000)
for idx in (0,40):
    m = image.modules[idx]
    pos = image.l2f(m['code_load'])
    cpu.mem_write(m['code_exec'],bytes(image.d[pos:pos+m['code_len']]))
start = symbols['__blob_start']
cpu.mem_write(start,bytes(cpu.mem_read(symbols['__blob_load'],symbols['__blob_end']-start)))
m = image.modules[39]
pos = image.l2f(m['code_load'])
cpu.mem_write(m['code_exec'],bytes(image.d[pos:pos+m['code_len']]))
cpu.mem_write(symbols['now_us'],bytes.fromhex('00207047'))
cpu.mem_write(0x0300e708,struct.pack('<I',20))
db, src, left, right = 0x3030000,0x3040000,0x3041000,0x3041100

def read(cpu,pc,size,user):
    addr = cpu.reg_read(UC_ARM_REG_R1)
    n = cpu.reg_read(UC_ARM_REG_R2)
    cpu.mem_write(cpu.reg_read(UC_ARM_REG_R3),bytes(cpu.mem_read(db+addr,n)))
    cpu.reg_write(UC_ARM_REG_R0,0)
    cpu.reg_write(UC_ARM_REG_PC,cpu.reg_read(UC_ARM_REG_LR))

cpu.hook_add(UC_HOOK_CODE,read,begin=0x306bccc,end=0x306bccc)
def call(name,*args):
    for reg,value in zip((UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3),args):
        cpu.reg_write(reg,value)
    cpu.reg_write(UC_ARM_REG_SP,0x30ff000)
    cpu.reg_write(UC_ARM_REG_LR,0x30ef001)
    cpu.emu_start(symbols[name]|1,0x30ef000,count=100000)
    assert cpu.reg_read(UC_ARM_REG_PC)==0x30ef000,hex(cpu.reg_read(UC_ARM_REG_PC))
    return cpu.reg_read(UC_ARM_REG_R0)

keys=[]
for i,(disc,track,title) in enumerate([(2,1,'A10'),(1,2,'A2'),(0,1,'C'),(0,0,'B'),(1,2,'D'),(0,0,'A1')]):
    cpu.mem_write(src,bytes(1500))
    cpu.mem_write(src,(title+'.flac').encode('utf-16le'))
    cpu.mem_write(src+1288,f'{disc:04}{track:04}'.encode('utf-16le'))
    assert call('cfw_file_record',db+i*2048,src,1,i)
    keys.append(bytes(cpu.mem_read(0x309b400+8*i,8))+struct.pack('<H',i))

def compare(a,b):
    cpu.mem_write(left,keys[a])
    cpu.mem_write(right,keys[b])
    return call('cfw_cmp',left,right)-1

for mode,expected in enumerate([[2,1,4,3,5,0],[5,1,0,3,2,4],list(range(6))]):
    cpu.mem_write(0x300c3d1,bytes([mode<<2]))
    result=sorted(range(6),key=cmp_to_key(compare))
    assert result==expected,(mode,result,keys)
print('Album order passed: disc/track, missing tags, ties, filename, card order')
