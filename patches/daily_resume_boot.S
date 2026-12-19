@ patch 21 0307b980
#include "fw.inc"
#include "play_syms.inc"
    push {r4, lr}
    fbl 0x0306b9bc
    cbnz r0, 2f
    ldr r1, =0x0300c170
    ldr r1, [r1]
    @ A 1000-song library refresh alone can take over 20 seconds.
    movw r2, #6000
    cmp r1, r2
    bhi 2f
    ldr r0, =0x0300cbf4
    ldr r0, [r0]
    ldr r1, =0x03023084
    fbl 0x03059f9c
    cmp r0, #1
    mov.w r0, #0
    beq 2f
    ldr r1, =attempted
    ldr r2, [r1]
    cbnz r2, 2f
    movs r2, #1
    str r2, [r1]
    ldr r0, =gl_magic
    ldr r0, [r0]
    ldr r1, =0x35334c47
    cmp r0, r1
    beq 1f
    movs r0, #PLAY_MODULE
    movs r1, #5
    fbl load_module
    fbl gl_init
1:  fbl gl_resume_boot
2:  pop {r4, pc}
    .ltorg
    .align 2
attempted:
    .word 0
