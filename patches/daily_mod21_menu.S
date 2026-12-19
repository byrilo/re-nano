@ patch 21 0307b830
#include "fw.inc"
    @ Only +6 is used by the label renderer at 0307b502.
    .irp id,3,0x58,0,1,0xef,0x85,0x87
    .space 6
    .short \id
    .endr
    .org 0x38
icons:
    .word 0x03072f63,0x03072f13,0x03072ec3,0x03072eeb,0x03072f3b,0x0307a86c,0x0307b884
#include "daily_icon.inc"
    .org 0x80
    @ 0307b8b0: called from strip_extra with r4 pointing at the strip.
    ldrsh.w r0, [r4, #2]
    adds r0, #100
    ldrsh.w r1, [r4]
    movs r2, #6
    adr r3, icons
    fb 0x03050a54
    .org 0xa0
    @ 0307b8d0: preserve the old library and Shuffle paths.
    ldr r1, =0x0300e6f0
    ldrh r2, [r1]
    cmp r2, #6
    fbne 0x0307a89c
    ldr r3, =0x0300c190
    ldrh r0, [r3, #0x30]
    cmp r0, #0
    fbeq 0x0307a89c
    ldr r1, =0x0300c4ae
    movs r0, #1
    strh r0, [r1]
    movs r0, #0
    strb r0, [r3, #0x6f]   @ sequential order
    strb r0, [r3, #0x6d]   @ repeat all
    movw r0, #0x113
    fbl msg_post
    movw r0, #0x114
    fbl msg_post
    ldr r1, =0x0300c5be
    movs r0, #0
    strb r0, [r1]
    strh r0, [sp]
    @ Dispatcher saved 48 bytes. Its caller saved the key at sp+32.
    ldr r0, [sp, #80]
    ldr r1, =0x20000004
    cmp r0, r1
    ite eq
    moveq r0, #0x8b
    movne r0, #0x87
    strh r0, [sp, #2]
    mov r1, sp
    movs r0, #2
    fb 0x0307aeea
    .ltorg
    .org 0x120
    @ The short Next event (0x40000004) stays on the stock path.
    @ Match hold and auto-repeat here, before the stock repeat moves right.
    bic r0, r1, #0x10000000
    ldr r3, =0x20000004
    cmp r0, r3
    bne 1f
    ldrb r0, [r5, #2]
    cbnz r0, 1f
    ldr r0, =0x0300e6f0
    ldrh r0, [r0]
    cmp r0, #6
    bne 1f
    str r3, [sp, #32]           @ normalized hold for the dispatcher
    fb 0x0307b298
1:  sub.w r0, r1, #0x20000000  @ displaced instruction
    fb 0x0307b160
    .ltorg
