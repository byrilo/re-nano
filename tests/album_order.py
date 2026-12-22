"""Run mod39, mod40 and the indexed directory open paths with a mock DB."""
import sys
import struct
from pathlib import Path
from functools import cmp_to_key
from unicorn.arm_const import UC_ARM_REG_R10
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
db, src, left, right = 0x30a0000,0x3040000,0x3041000,0x3041100

tree=False
def read(cpu,pc,size,user):
    addr = cpu.reg_read(UC_ARM_REG_R1)
    n = cpu.reg_read(UC_ARM_REG_R2)
    if tree and addr >= 0xa600000:
        data=bytes(2)
    elif tree and addr >= 0x8400000:
        data=struct.pack('<I',1+(addr-0x8400000)//4)
    elif tree and addr >= 0x8000000:
        data=struct.pack('<IIII',0xffffffff,(addr-0x8000000)//16,0,0)
    elif addr >= 0xa600000:
        data = cpu.mem_read(0x302ac24+addr-0xa600000,n)
    elif 0x52a00*512 < addr < 0xa600000:
        data=bytes(n)
    elif addr == 0x52a00*512:
        assert addr in (0x52a00*512,0x52a80*512,0x52b00*512)
        data = packed.ljust(n,bytes(1)) if addr==0x52a00*512 else bytes(n)
    elif addr >= 0x8000000:
        idx=(addr-0x8000000)//16
        data=struct.pack('<IIII',0 if idx+1<count else 0xffffffff,0,idx,1)
    else:
        data = cpu.mem_read(db+addr,n)
    cpu.mem_write(cpu.reg_read(UC_ARM_REG_R3),bytes(data))
    cpu.reg_write(UC_ARM_REG_R0,0)
    cpu.reg_write(UC_ARM_REG_PC,cpu.reg_read(UC_ARM_REG_LR))

cpu.hook_add(UC_HOOK_CODE,read,begin=0x306bccc,end=0x306bccc)
def call(name,*args):
    for reg,value in zip((UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3),args):
        cpu.reg_write(reg,value)
    cpu.reg_write(UC_ARM_REG_SP,0x30ff000)
    cpu.reg_write(UC_ARM_REG_LR,0x30ef001)
    if len(args)>4:
        cpu.mem_write(0x30ff000,struct.pack('<'+'I'*(len(args)-4),*args[4:]))
    addr = symbols[name] if isinstance(name,str) else name
    cpu.emu_start(addr|1,0x30ef000,count=3000000)
    assert cpu.reg_read(UC_ARM_REG_PC)==0x30ef000,hex(cpu.reg_read(UC_ARM_REG_PC))
    return cpu.reg_read(UC_ARM_REG_R0)

def compare(a,b):
    cpu.mem_write(left,keys[a])
    cpu.mem_write(right,keys[b])
    return call('cfw_cmp',left,right)-1

def refresh(rows,mode):
    global keys, packed, count
    cpu.mem_write(m["code_exec"],bytes(image.d[pos:pos+m["code_len"]]))
    cpu.ctl_flush_tb()
    cpu.mem_write(symbols['__bss_start'],bytes(symbols['__bss_end']-symbols['__bss_start']))
    cpu.mem_write(0x300c3d1,bytes([mode<<2]))
    cpu.mem_write(0x300e708,struct.pack('<II',20,0))
    cpu.mem_write(0x3093400,bytes(0x9d00))
    count=len(rows)
    for i,(disc,track,title,time,fraction) in enumerate(rows):
        cpu.mem_write(src,bytes(1500))
        cpu.mem_write(src,(title+'.flac').encode('utf-16le'))
        cpu.mem_write(src+1280,struct.pack('<II',100,50+i))
        cpu.mem_write(src+1288,f'{disc:04}{track:04}'.encode('utf-16le'))
        cpu.mem_write(0x30ff000+0x5b8+13,struct.pack('<BI',fraction,time))
        cpu.reg_write(UC_ARM_REG_R10,i)
        assert call('cfw_hook_file',db+i*2048,src,1)
    # Enter the following directory to finalize the previous run.
    cpu.mem_write(src+1280,struct.pack('<II',101,0))
    cpu.reg_write(UC_ARM_REG_R10,count)
    assert call('cfw_hook_file',db+count*2048,src,1)
    packed=bytes(cpu.mem_read(0x309b400,8*count))
    keys=[packed[8*i:8*i+8]+struct.pack('<H',i) for i in range(count)]
    return sorted(range(count),key=cmp_to_key(compare))

def folder():
    cpu.mem_write(0x3067090,bytes.fromhex("7047"))
    # Simulate the two previous passes replacing the zeroed cache tags.
    for field in [0x400,0x500]:
        call('cfw_keyread',0x30001,field,8,left)
    # Run the two stock grouping passes and read the resulting directory index.
    cpu.mem_write(0x306c01c,bytes.fromhex('00207047'))
    cpu.mem_write(0x309d158,struct.pack('<II',0x300,0x2c))
    cpu.mem_write(0x300e710,bytes(4))
    cpu.mem_write(0x302ac24,bytes(8192))
    cpu.mem_write(0x3044000,bytes(64))
    call(0x307c9b2,0x309d158,0x3044000,2,0x3044020,1,0x308d148,0x307d148,0,0,1)
    return list(struct.unpack('<'+'H'*count,cpu.mem_read(0x302ac24,count*2)))

base=0x5d665000
sample=[(2,1,'A10',base+3,0),(1,2,'A2',base+2,0),(0,1,'C',base+1,0),
        (0,0,'B',base,80),(1,2,'D',base+2,0),(0,0,'A1',base,10)]
for mode,expected in enumerate([[2,1,4,0,5,3],[5,1,0,3,2,4],list(range(6)),[5,3,2,1,4,0]]):
    result=refresh(sample,mode)
    assert result==expected,(mode,result,keys)
    result=folder()
    assert result==expected,('folder',mode,result,expected)
def verify_selection(expected):
    # Stock listing and open-by-index callbacks share the folder permutation.
    # Stop before long filename reconstruction and FAT device access.
    for i,rec in enumerate(expected):
        for start,end,regs,offset,delta in [
            (0x305e478,0x305e52a,[0,i,1,left],56,96),
            (0x305beba,0x305bf3e,[left,0,i,1],404,448),
        ]:
            for reg,value in zip((UC_ARM_REG_R0,UC_ARM_REG_R1,UC_ARM_REG_R2,UC_ARM_REG_R3),regs):
                cpu.reg_write(reg,value)
            cpu.reg_write(UC_ARM_REG_SP,0x30ff000)
            cpu.emu_start(start|1,end,count=500)
            assert cpu.reg_read(UC_ARM_REG_PC)==end
            sp=cpu.reg_read(UC_ARM_REG_SP)
            assert sp==0x30ff000-delta
            actual=struct.unpack('<I',cpu.mem_read(sp+offset,4))[0]
            assert actual==50+rec,(start,i,actual,rec)

# Non-numeric filenames in card order. Track 1 is at directory position 10.
sequence=[16,10,14,5,8,15,12,7,2,1,9,4,6,3,13,11]
rows=[(1,n,chr(65+i),base+n,10) for i,n in enumerate(sequence)]
expected=sorted(range(len(rows)),key=lambda i: sequence[i])
for numbered in (True,False):
    sample=rows if numbered else [(d,0,name,stamp,frac) for d,n,name,stamp,frac in rows]
    assert refresh(sample,0)==expected
    assert folder()==expected
    verify_selection(expected)
def names(titles):
    return [(1,0,t,base+i,0) for i,t in enumerate(titles)]

for titles,order in [
    (['03. C','01. A','02. B'],[1,2,0]),
    (['02 - B','01 - A','21 Guns','03 - C','1979 - X'],[1,0,3,2,4]),
    (['1979 - X','21 Guns','01. A'],[0,1,2]),
    (['02. A','01. B','02. C'],[0,1,2]),
]:
    assert refresh(names(titles),0)==order,titles
    assert folder()==order
    assert refresh(names(titles),3)==list(range(len(order)))
assert refresh([(1,2,'01. A',base,0),(1,1,'02. B',base,0)],0)==[1,0]
mixed=[(1,0,'A',base,90),(1,0,'Z',base,5),(1,0,'X',base,5),
       (2,1,'B',base+3,0),(1,0,'C',0,0),(1,1,'D',base+8,0)]
expected=[5,3,1,2,0,4]
assert refresh(mixed,0)==expected
assert folder()==expected
verify_selection(expected)

output={}
def write(cpu,pc,size,user):
    sector=cpu.reg_read(UC_ARM_REG_R1)
    output[sector]=bytes(cpu.mem_read(cpu.reg_read(UC_ARM_REG_R3),32))
    cpu.reg_write(UC_ARM_REG_R0,0)
    cpu.reg_write(UC_ARM_REG_PC,cpu.reg_read(UC_ARM_REG_LR))
cpu.hook_add(UC_HOOK_CODE,write,begin=0x306c0be,end=0x306c0be)
for mode in range(4):
    expected=refresh(rows,mode)
    assert folder()==expected
    cpu.mem_write(0x309d148,struct.pack('<II',0x52140,0x52160))
    cpu.mem_write(0x309d158,struct.pack('<II',20,0x600))
    cpu.mem_write(0x3044000,struct.pack('<H',16)+bytes(62))
    output.clear()
    call(0x307c9b2,0x309d158,0x3044000,2,0x3044020,1,0x308d148,0x307d148,0,0,0)
    actual=list(struct.unpack('<16H',output[0x52140]))
    assert actual==expected,(mode,actual,expected)

browser=image.modules[31]
off=image.l2f(browser['code_load'])
cpu.mem_write(browser['code_exec'],bytes(image.d[off:off+browser['code_len']]))
cpu.ctl_flush_tb()
for stub in (0x3071f44,0x306b9e2):
    cpu.mem_write(stub,bytes.fromhex('7047'))
for fs,songs,dirty,want in [(2,16,0,1),(2,0,0,3),(2,16,1,3),(3,16,0,3)]:
    cpu.mem_write(0x3077e74,bytes([fs]))
    cpu.mem_write(0x300c1c0,struct.pack('<H',songs))
    cpu.mem_write(0x300c1d2,bytes([dirty]))
    cpu.mem_write(src,bytes([6,0,0,0]))
    cpu.reg_write(UC_ARM_REG_R0,src)
    cpu.reg_write(UC_ARM_REG_SP,0x30ff000)
    cpu.emu_start(0x307bf01,0x307bf3c,count=150)
    assert cpu.reg_read(UC_ARM_REG_PC)==0x307bf3c,hex(cpu.reg_read(UC_ARM_REG_PC))
    assert cpu.mem_read(0x30103c8,2)==struct.pack('<H',want)
from unicorn.arm_const import UC_ARM_REG_R4
tree=True
state=0x3004e8c
cpu.mem_write(state,bytes(600))
cpu.mem_write(0x30103c8,bytes([1,0]))
cpu.mem_write(0x3077e74,bytes([2]))
for depth in range(3):
    cpu.mem_write(state+depth*56+12,bytes([1,0]))
    cpu.mem_write(src,bytes(128))
    cpu.mem_write(src+8,struct.pack('<II',depth,0))
    cpu.reg_write(UC_ARM_REG_R4,src)
    cpu.reg_write(UC_ARM_REG_R10,state)
    cpu.reg_write(UC_ARM_REG_R1,0)
    cpu.emu_start(0x307d32b,0x307d412,count=300)
    assert cpu.reg_read(UC_ARM_REG_PC)==0x307d412,hex(cpu.reg_read(UC_ARM_REG_PC))
    assert cpu.mem_read(state+(depth+1)*56+20,8)==struct.pack('<II',depth+1,depth+1)
print('Album index, File Browser entry and nested directories passed')


# Exercise the patched browser on the actual two-row display.
from unicorn.arm_const import UC_ARM_REG_R5, UC_ARM_REG_R6, UC_ARM_REG_R7, UC_ARM_REG_R9

def half(addr, value):
    cpu.mem_write(addr, struct.pack('<H', value))

def run_browser(pc, end):
    cpu.reg_write(UC_ARM_REG_SP, 0x30ff000)
    cpu.emu_start(pc | 1, end, count=5000)
    assert cpu.reg_read(UC_ARM_REG_PC) == end, hex(cpu.reg_read(UC_ARM_REG_PC))

def word(addr, value):
    cpu.mem_write(addr, struct.pack('<I', value))

node = 0x30d0000
word(state, node)
word(node+4, node+624)
word(node+624+4, node)
half(state+0x1cc, 3)
folder_state = state+3*56
half(folder_state+12, 12)
for dirs in range(5):
    row = dirs % 2
    half(folder_state+16, dirs)
    half(state+0x1ce+6, dirs-row)
    half(state+0x1ee, row)
    selected = node+row*624
    cpu.mem_write(selected+112, 'track.flac'.encode('utf-16le')+bytes(2))
    cpu.mem_write(selected+78, b'\x01')
    cpu.reg_write(UC_ARM_REG_R7, state)
    cpu.reg_write(UC_ARM_REG_R5, node)
    cpu.reg_write(UC_ARM_REG_R9, 2)
    cpu.reg_write(UC_ARM_REG_R0, 0)
    run_browser(0x307cc08, 0x307cd46)
    assert cpu.mem_read(0x307e2f0,4) == struct.pack('<I',selected)
    word(0x307e1f0,0)
    cpu.reg_write(UC_ARM_REG_LR,0x307dc9b)
    run_browser(0x307dc96,0x307dc9a)
    assert cpu.mem_read(0x307e1f0,4) == struct.pack('<I',selected)
    run_browser(0x307dc54,0x307dc58)
    assert cpu.mem_read(0x307e1f0,4) == bytes(4)

    for filename in ('TEST.M3U', 'mix.m3u', 'mix.M3u8', 'a.m3u'):
        cpu.mem_write(selected+112, filename.encode('utf-16le')+bytes(2))
        cpu.reg_write(UC_ARM_REG_R5, node)
        cpu.reg_write(UC_ARM_REG_R9, 2)
        cpu.reg_write(UC_ARM_REG_R0, 0)
        run_browser(0x307cc08,0x307cd46)
        assert cpu.mem_read(0x307e2f0,4)==bytes(4), filename
        run_browser(0x307dc96,0x307d85e)
        assert cpu.mem_read(0x307e1f0,4)==bytes(4), filename

# Stub the filter lookup and global song offset, retaining stock node init.
config = 0x30103c0
cpu.reg_write(UC_ARM_REG_R6,config)
word(state+0x1f4,config)
cpu.mem_write(0x307a826,bytes.fromhex('30467047'))
cpu.mem_write(0x305e73c,bytes.fromhex('15207047'))
half(folder_state+14,8)
half(state+0x1ee,1)
half(config+8,1)
cpu.ctl_flush_tb()
for song in (21,25,28):
    half(config+6,song)
    run_browser(0x307bf4c,0x307bf72)
    assert cpu.mem_read(folder_state+20,4)==struct.pack('<I',3)
    assert cpu.mem_read(state+0x1ee,2)==bytes([1,0])
cpu.mem_write(0x306ba00,bytes.fromhex('01207047'))
cpu.ctl_flush_tb()
half(config+6,29)
run_browser(0x307bf4c,0x307bf50)

# Only a zero count in the indexed root may switch to direct enumeration.
cpu.mem_write(0x307bc8a,bytes.fromhex('7047'))
cpu.mem_write(0x307bcd0,bytes.fromhex('7047'))
cpu.ctl_flush_tb()
for mode,depth,count,want in [(1,0,0,3),(1,3,0,1),(1,0,2,1),(3,0,0,3)]:
    address = state+56*depth+12
    half(address,count)
    half(config+8,mode)
    cpu.reg_write(UC_ARM_REG_R1,address)
    run_browser(0x307bf8c,0x307bf90)
    assert cpu.mem_read(config+8,2)==struct.pack('<H',want)
print('Shuffle rows, nested return and empty root fallback passed')

# Run the playback overlay, including both stock Back dispatchers, up to
# the folder ordinal conversion. Mod27 replaces mod31 in this address range.
from unicorn.arm_const import UC_ARM_REG_R11
player = image.modules[27]
off = image.l2f(player['code_load'])
cpu.mem_write(player['code_exec'], bytes(image.d[off:off+player['code_len']]))
cpu.ctl_flush_tb()
fi, track = 0x300c834, 0x30d4000
word(0x30394f4, track)
word(fi+0x34, 123)
half(fi+2, 4)
cpu.reg_write(UC_ARM_REG_R11, fi)
cpu.reg_write(UC_ARM_REG_R5, 0)
cpu.reg_write(UC_ARM_REG_R7, 1)
for entry in (0x307d376, 0x307d78e):
    for kind, browser_type, mode in ((10,6,1),(99,1,3)):
        half(fi+0xf2, kind)
        for loop in (0, 2, 3, 6):
            word(track+28, loop)
            run_browser(entry, 0x305e73c if loop < 4 else 0x307d82e)
            assert cpu.mem_read(0x30ff000,4)==bytes([browser_type,4,0,0])
            if loop < 4:
                assert cpu.reg_read(UC_ARM_REG_R3)==mode
                assert cpu.reg_read(UC_ARM_REG_R1)==123
                assert cpu.reg_read(UC_ARM_REG_R2)==0x300498c
                assert cpu.reg_read(UC_ARM_REG_R0)==4
print('Playback Back: indexed and direct paths passed')
