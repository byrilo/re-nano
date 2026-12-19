@ patch 0 03064e58
#include "fw.inc"
#include "play_syms.inc"
    push {r4, lr}
    ldr r0, =0x0300cbf4
    ldr r0, [r0]
    ldr r1, =0x03023084
    fbl 0x03059f9c
    cmp r0, #1
    bne 1f
    fbl gl_resume_shutdown
1:  pop {r4, pc}
    .ltorg
    .org 36
