@ Gapless Settings toggle (patches/gapless_menu.patch): value getter / setter
@ for menu node 0x86, stored in settings byte +0x241 (0x0300c3d1).
@ Stock keeps +0x241 unused: the boot loader (mod01 0x0307b192) restores it
@ (forcing 0 if > 1) and Reset All Settings (mod32 0x0307c6fa) clears it.
@ Stored inverted, 0 = gapless enabled, so fresh settings mean "Enabled".
@
@ Cave: mod32 0x0307b29e..0x0307b307, a function with no reference in the image
@ (tools/xrefs.py; the hit at 0x0307b25c is a literal-pool word).
@ patch 32 0307b29e
#include "fw.inc"
    .equ    GL_NODE, 0x86
    .equ    leaf_handler, 0x0307d090
    .equ    GL_SWITCH, 0x0300c3d1      @ settings 0x0300c190 + 0x241

@ 0x0307b29e, called from 0x0307b490 (FUN_0307b308, entering node r5): stock
@ there copies the current value index entry+0xc to the checked index +0x10.
@ r4 = new level entry, r6 = 0x0300e8fc (menu state); r2 live, r0 free.
#if GL_DAILY_MIX
    @ Inverted flags at +0x241: bit 0 Gapless, bit 1 Auto Resume.
    @ Older versions stored only 0/1, so resume defaults to enabled.
    .equ AUTO_NODE, 0x84
cave_get:
    cmp     r5, #AUTO_NODE
    beq     get_flag
    cmp     r5, #GL_NODE
    bne     displaced
get_flag:
    movw    r0, #:lower16:GL_SWITCH
    movt    r0, #:upper16:GL_SWITCH
    ldrb    r0, [r0]
    cmp     r5, #AUTO_NODE
    it      eq
    lsreq   r0, r0, #1
    mvns    r0, r0
    and     r0, r0, #1
    strh    r0, [r4, #0xc]
    movs    r0, #0xff
    strh    r0, [r6, #4]
displaced:
    ldrh    r0, [r4, #0xc]
    strh    r0, [r4, #0x10]
    bx      lr

    .org    0x2c
cave_set:
    ldr.w   r2, [r8, #0x14]
    ldrh    r2, [r2]
    cmp     r2, #AUTO_NODE
    beq     set_flag
    cmp     r2, #GL_NODE
    bne     stock
set_flag:
    movw    r3, #:lower16:GL_SWITCH
    movt    r3, #:upper16:GL_SWITCH
    ldrb    r0, [r3]
    cmp     r2, #AUTO_NODE
    ite     eq
    moveq   r2, #2
    movne   r2, #1
    cmp     r1, #0
    ite     eq
    orreq   r0, r2
    bicne   r0, r2
    strb    r0, [r3]
    movs    r0, #0
stock:
    fb      leaf_handler
    .org    0x6a
#else
cave_get:
    cmp     r5, #GL_NODE
    bne     1f
    movw    r0, #:lower16:GL_SWITCH
    movt    r0, #:upper16:GL_SWITCH
    ldrb    r0, [r0]
    rsb     r0, r0, #1          @ stored 0 (enabled) -> list index 1 "Enabled"
    strh    r0, [r4, #0xc]
    movs    r0, #0xff
    strh    r0, [r6, #4]        @ radio list: the leaf handler's tail moves the mark
1:  ldrh    r0, [r4, #0xc]      @ displaced instructions
    strh    r0, [r4, #0x10]
    bx      lr

    .org    0x20
@ 0x0307b2be, called from 0x0307b53c instead of bl leaf_handler(leaf id r0,
@ cursor index r1); r8 = parent level entry, [r8+0x14] -> parent's header.
@ r2 / r3 are free (call site); the settings address is not taken from r7.
cave_set:
    ldr.w   r2, [r8, #0x14]
    ldrh    r2, [r2]            @ parent node id
    cmp     r2, #GL_NODE
    bne     1f
    movw    r3, #:lower16:GL_SWITCH
    movt    r3, #:upper16:GL_SWITCH
    rsb     r2, r1, #1          @ index 1 "Enabled" -> stored 0
    strb    r2, [r3]
    movs    r0, #0              @ unknown leaf: the handler only runs its save / mark tail
1:  fb      leaf_handler
#endif
