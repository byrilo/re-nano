"""Run with the patched image and arm-none-eabi-nm output (including local symbols)."""
import struct
import sys
from pathlib import Path
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_HOOK_CODE
from unicorn.arm_const import (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2,
                               UC_ARM_REG_R3, UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_PC)
sys.path.insert(0, 'tools')
import rknano_fw as fw

image = fw.load(sys.argv[1])
symbols = {n:int(a,16) for a,t,n in (s.split() for s in Path(sys.argv[2]).read_text().splitlines() if len(s.split()) == 3)}
cpu = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
cpu.mem_map(0x03000000, 0x100000)
start = symbols['__blob_start']
m = image.modules[40]
p = image.l2f(m['code_load']) + symbols['__blob_load'] - m['code_exec']
cpu.mem_write(start,bytes(image.d[p:p+symbols['__blob_end']-start]))
cpu.mem_write(0x3067090,bytes.fromhex('7047'))
cpu.mem_write(0x300c190+0x34,struct.pack('<H',2))
# st.base = 0, seven words precede st.songs.
cpu.mem_write(symbols['st']+28,struct.pack('<I',2))
groups, songs, dates = [n*512 for n in (0x52160,0x52140,0x52e80)]
entries = struct.pack('<4H',0,1,0,0)+struct.pack('<4H',1,1,0,0)
db = {groups:entries, songs:struct.pack('<HH',0,1), dates:struct.pack('<II',1,2),
      0x2f8:struct.pack('<I',1),0xaf8:struct.pack('<I',2)}

def io(cpu,pc,size,user):
    addr,n,ptr = (cpu.reg_read(r) for r in (UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3))
    err = 0
    if pc == 0x306bccc:
        reads.append((addr,n))
        if faults.get(addr,0):
            faults[addr]-=1
            cpu.mem_write(ptr,b'\xff'*n)
            err=1
        else:
            cpu.mem_write(ptr,db[addr].ljust(n,b'\0'))
    else:
        assert addr==0x52380 and n==1
        writes.append(bytes(cpu.mem_read(ptr,16)))
    cpu.reg_write(UC_ARM_REG_R0,err)
    cpu.reg_write(UC_ARM_REG_PC,cpu.reg_read(UC_ARM_REG_LR))

for addr in (0x306bccc,0x306c0be):
    cpu.hook_add(UC_HOOK_CODE,io,begin=addr,end=addr)
for failures,ok in [({},True),({groups:1},True),({groups:2},False),({songs:2},False),
                    ({dates:2},True),({dates:2,0xaf8:2},False)]:
    faults,reads,writes = failures.copy(),[],[]
    cpu.reg_write(UC_ARM_REG_SP,0x30ff000)
    cpu.reg_write(UC_ARM_REG_LR,0x30ef001)
    cpu.emu_start(symbols['build_recent']|1,0x30ef000,count=100000)
    assert cpu.reg_read(UC_ARM_REG_PC)==0x30ef000
    assert writes==([entries[8:]+entries[:8]] if ok else []),(failures,reads,writes)
    assert not any(faults.values())
    if not failures: assert reads==[(groups,512),(songs,512),(dates,512)]
print('Recent albums: normal order, retry, date fallback and failed reads passed')
