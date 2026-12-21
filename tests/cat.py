# Exercise Nano Cat in the built image. Pass image, play.nm and optional GIF directory.
import struct
import sys
from pathlib import Path
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB
from unicorn.arm_const import UC_ARM_REG_R0, UC_ARM_REG_SP, UC_ARM_REG_PC
sys.path.insert(0, 'tools')
import rknano_fw as fw

im = fw.load(sys.argv[1])
cpu = Uc(UC_ARCH_ARM, UC_MODE_THUMB)
cpu.mem_map(0x03000000, 0x100000)
cpu.reg_write(UC_ARM_REG_SP, 0x30ff000)

def overlay(index):
    m = im.modules[index]
    start = im.l2f(m['code_load'])
    cpu.mem_write(m['code_exec'], bytes(im.d[start:start+m['code_len']]))
    cpu.ctl_flush_tb()

def word(addr, value):
    cpu.mem_write(addr, struct.pack('<I', value))

def call(pc, arg=0):
    cpu.reg_write(UC_ARM_REG_R0, arg)
    cpu.emu_start(pc | 1, pc+4, count=150000)
    assert cpu.reg_read(UC_ARM_REG_PC) == pc+4
    assert cpu.reg_read(UC_ARM_REG_SP) == 0x30ff000
    return cpu.reg_read(UC_ARM_REG_R0)

overlay(35)
overlay(21)
magic = next(int(s.split()[0],16) for s in Path(sys.argv[2]).read_text().splitlines()
             if s.endswith(' gl_magic'))
word(magic, 0x35334c47)
for fn in [0x3063322,0x30653f8,0x306b9a0,0x306b9e2]:
    cpu.mem_write(fn, b'\x70\x47')
cpu.mem_write(0x3050460, bytes.fromhex('00207047'))
cpu.mem_write(0x300e6f0, b'\x07\x00')
word(0x300c170,1000)
assert call(0x307b298) == 0
assert cpu.mem_read(0x307bbf0,1)[0]
frames = []
def grab():
    raw = cpu.mem_read(0x3007790,640)
    assert not any(raw[4::5])
    if len(sys.argv)>3:
        from PIL import Image
        im = Image.new('1',(128,32))
        im.putdata([255*((raw[5*x+y//8]>>(y%8))&1) for y in range(32) for x in range(128)])
        frames.append(im.resize((768,192),0))
    return raw

def save(name, ms):
    if frames:
        frames[0].save(Path(sys.argv[3])/name,save_all=True,append_images=frames[1:],duration=ms,loop=0)
        frames.clear()

def key(k):
    assert call(0x307aff2,k)==0

def frame(i):
    word(0x300c170,1000+i*4)
    assert call(0x307b428,20)==1
    return grab()

for i in range(1,151):
    if i == 45:
        key(0x40000004)
    if i == 117:
        key(0x40000008)
    raw = frame(i)
    if i==56:
        assert raw[24*5] != 0
save('nano-cat.gif',40)
key(0x40000040)
assert frame(151)==frame(152)
key(0x40000040)
for i in range(153,240):
    frame(i)
assert frame(240) == frame(241)
key(0x40000040)
assert frame(242) != frame(243)
frames.clear()
key(0x20000040)
assert not cpu.mem_read(0x307bbf0,1)[0]
assert call(0x307b428,20)==0

# Play through the thresholds using actual button events. Locate the
# freshly initialized game by its tick and seed, independent of link order.
flags = 0x300c3d1
cpu.mem_write(flags,bytes([7]))
word(0x300c170,3000)
call(0x307b298)
state = 0x3093400 + bytes(cpu.mem_read(0x3093400,0x6c00)).index(struct.pack('<IIII',3000,0,3000,127))
# Late jump at the first pipe used to freeze on a clear frame.
initial = bytes(cpu.mem_read(state,44))
for i in range(1,60):
    if i == 49:
        key(0x40000004)
    word(0x300c170,3000+4*i)
    call(0x307b428,20)
assert struct.unpack('<III',cpu.mem_read(state+24,12)) == (0,0,1)
cpu.mem_write(state,initial)
speeds = set()
for i in range(1,5100):
    x,jump,duck,mode,bird,score = struct.unpack('<iIIIII',cpu.mem_read(state+12,24))
    assert mode == 0, (i,x,jump,duck,bird,score)
    tier = sum(score >= n for n in (25,50,100))
    assert cpu.mem_read(flags,1)[0] == 7 | tier<<6
    if score == 100:
        break
    speed, = struct.unpack('<I',cpu.mem_read(state+40,4))
    speeds.add(speed)
    if x >= 128:
        assert speed == 2+(i-1>=350)+(i-1>=850)
    if 29+4*speed <= x < 29+5*speed:
        key(0x40000008 if bird else 0x40000004)
    word(0x300c170,3000+4*i)
    assert call(0x307b428,20)==1
    if i in (499,500,999,1000):
        sky = grab()
        assert bool(sky[4*5] & 2) == (500 <= i < 1000)
else:
    raise AssertionError("100 points not reached")
assert speeds == {2,3,4}
for j in range(55):
    word(0x300c170,3004+4*(i+j))
    call(0x307b428,20)
assert cpu.mem_read(state+24,1)[0]==2
notice = grab()
for y in (9,10,20,21,22):
    assert not any(notice[5*x+y//8] & (1<<(y%8)) for x in range(128))
save('unlocked.gif',1000)
key(0x20000040)
cpu.mem_write(flags,bytes([0]))
overlay(27)
for i in range(100):
    word(0x300c170,2000+i*5)
    cpu.mem_write(0x300b7c4,struct.pack('<12h',*[((i+j*3)%15)**3*9 for j in range(12)]))
    call(0x307cf3a)
    assert any(grab()[48*5:80*5])
save('nano-scene.gif',50)
for tier,name in enumerate(('tunnel','city','orbit'),1):
    cpu.mem_write(flags,bytes([tier*80]))
    for i in range(64):
        word(0x300c170,30000+tier*500+i*5)
        cpu.mem_write(0x300b7c4,struct.pack('<12h',*[((i+j*3)%15)**3*9 for j in range(12)]))
        call(0x307cf3a)
        assert any(grab())
    save(name+'.gif',50)
print('Nano Cat menu, controls and scene passed')