@ patch 27 0307c580
#include "fw.inc"
#include "play_syms.inc"
    ldr r0, =gl_magic
    ldr r0, [r0]
    ldr r1, =0x35334c47
    cmp r0, r1
    fbeq gl_cat_scene
    bx lr
    .ltorg
    @ Preserve the original UI when the music overlay is absent.
    .org 0x18
    ldr r2, =gl_magic
    ldr r2, [r2]
    ldr r3, =0x35334c47
    cmp r2, r3
    fbeq gl_mix_counter
    fb 0x0307bc98
    .org 0x2c
    ldr r2, =gl_magic
    ldr r2, [r2]
    ldr r3, =0x35334c47
    cmp r2, r3
    fbeq gl_mix_back
    fb 0x0306bbca
    .ltorg
    .org 0x50
