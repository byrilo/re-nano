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
