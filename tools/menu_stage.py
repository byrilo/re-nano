"""Stage the extended main-menu overlay after mod35 in the mod40 sort buffer."""
import sys
import rknano_fw

im = rknano_fw.load(sys.argv[1])
menu = im.modules[21].copy()
if (menu["code_exec"], menu["code_len"]) != (0x0307A768, 0x10C8):
    raise ValueError("unexpected module 21 layout")
start = im.l2f(menu["code_load"])
code = im.d[start:start + menu["code_len"]]
# The first 0x2000 bytes of this 0x8000-byte buffer are reserved for playback.
stage = 0x0308B148
base = im.modules[40]
menu["code_load"] = base["code_load"] + stage - base["code_exec"]
menu["code_len"] += 0x200
offset = im.l2f(menu["code_load"])
if stage + menu["code_len"] > 0x0308D148 or any(im.d[offset:offset + menu["code_len"]]):
    raise ValueError("menu staging area is occupied")
# Must precede *all* module 21 edits. The loader still copies code to the same
# address. The extended end (0307ba30) is below the end of the mod22 overlay.
print("40:%08x:%s" % (stage, code.hex()))
print("modtab:21:" + ",".join("%08x" % menu[k] for k in rknano_fw.ENTRY_FIELDS))

# Folder Navigation also needs space for a virtual command before the songs.
# Mod31 shares the UI overlay with mod21. The next independent module starts
# at 0307e6c4. Its flash copy is staged in the second sort buffer.
browser = im.modules[31].copy()
if (browser["code_exec"], browser["code_len"]) != (0x0307A768, 0x3898):
    raise ValueError("unexpected module 31 layout")
start = im.l2f(browser["code_load"])
code = im.d[start:start + browser["code_len"]]
stage = 0x03093400
browser["code_load"] = base["code_load"] + stage - base["code_exec"]
browser["code_len"] += 0x200
offset = im.l2f(browser["code_load"])
end = stage + browser["code_len"]
if not (base["code_exec"] <= stage < end <= base["code_exec"] + base["code_len"]
        and end <= 0x0309D148 and browser["code_exec"] + browser["code_len"] <= 0x0307E6C4):
    raise ValueError("folder browser exceeds the overlay or staging area")
if any(im.d[offset:offset + browser["code_len"]]):
    raise ValueError("browser staging area is occupied")
print("40:%08x:%s" % (stage, code.hex()))
print("modtab:31:" + ",".join("%08x" % browser[k] for k in rknano_fw.ENTRY_FIELDS))
