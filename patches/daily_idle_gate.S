@ patch 27 0307c5e4
#include "fw.inc"
#include "play_syms.inc"
    @ Unused remainder of the replaced stock visualizer. The original
    @ Now Playing callback already filtered system dialogs and key events.
    ldr r0, =gl_magic
    ldr r0, [r0]
    ldr r1, =0x35334c47
    cmp r0, r1
    bne normal
    fbl gl_idle
    cmp r0, #0
    fbne 0x0307cf58
normal:
    ldr r0, =0x0300e6c8
    ldr r7, =0x0300c190
    fb 0x0307cd58
    .ltorg
