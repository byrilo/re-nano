@ patch 21 0307ba30
#include "fw.inc"
#include "play_syms.inc"
    .irp id,3,0x58,0,1,0xef,0x85,0x87,0x83
    .space 6
    .short \id
    .endr
icons:
    .word 0x03072f63,0x03072f13,0x03072ec3,0x03072eeb,0x03072f3b,0x0307a86c,0x0307b884,0x0307ba90
#include "cat_icon.inc"
    .org 0x88
    push {r4, lr}
    .irp idx,6,7
    ldrsh.w r0, [r4, #2]
    adds r0, #(25*(\idx-2))
    ldrsh.w r1, [r4]
    movs r2, #\idx
    adr r3, icons
    fbl 0x03050a54
    .endr
    pop {r4, pc}
    .org 0xd0
    ldr r1, =0x0300e6f0
    ldrh r1, [r1]
    cmp r1, #7
    fbne 0x0307ae6e
    push {r4, lr}
    ldr r0, =gl_magic
    ldr r0, [r0]
    ldr r1, =0x35334c47
    cmp r0, r1
    beq 1f
    movs r0, #PLAY_MODULE
    movs r1, #5
    fbl load_module
    fbl gl_init
1:  fbl gl_cat_start
    movs r0, #0
    pop {r4, pc}
    .ltorg

    .macro check_game
    ldr r1, =0x0307bbf0
    ldrb r2, [r1]
    cbz r2, 2f
    ldr r2, =gl_magic
    ldr r2, [r2]
    ldr r3, =0x35334c47
    cmp r2, r3
    beq 1f
    movs r2, #0
    strb r2, [r1]
2:  bx lr
1:
    .endm
    .org 0x110
    push {r4, lr}
    fbl 0x03063322
    pop {r4, lr}
    check_game
    fb gl_cat_key
    .ltorg
    .org 0x150
    push {r4, lr}
    fbl 0x03050460
    pop {r4, lr}
    cmp r0, #0
    it ne
    bxne lr
    check_game
    fb gl_cat_frame
    .ltorg
    .org 0x1c0
    .word 0
