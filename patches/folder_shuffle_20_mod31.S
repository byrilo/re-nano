@ patch 31 0307e000
#include "fw.inc"
    @ A virtual position before the first audio file. Keep the underlying
    @ directory offsets and the two-node page valid for all stock callbacks.
prev:
    ldr r0, =0x0307e1f0
    ldr r1, [r0]
    movs r2, #0
    str r2, [r0]
    cbnz r1, prev_stock
    ldr r3, =0x03004e8c
    ldrh r1, [r3, #0x1cc]       @ depth
    cmp r1, #7
    bhi prev_stock
    add r2, r3, r1, lsl #1
    ldrh r2, [r2, #0x1ce]       @ first visible index
    rsb r1, r1, r1, lsl #3
    add r1, r3, r1, lsl #3
    ldrh r0, [r1, #12]
    cbz r0, prev_stock
    ldrh r0, [r3, #0x1ee]       @ selected row
    cmp r0, #1
    bhi prev_stock
    adds r2, r0
    ldrh r1, [r1, #16]          @ subdirectory count
    cmp r2, r1
    bne prev_stock
    ldr r1, [r3]
    cbz r1, prev_stock
    cmp r0, #0
    it ne
    ldrne r1, [r1, #4]
    cbz r1, prev_stock
    ldrb r2, [r1, #0x4e]
    cmp r2, #1
    bne prev_stock
    ldr r0, =0x0307e1f0
    str r1, [r0]
    movw r0, #0x14f
    fb msg_post
prev_stock:
    fb 0x0307d85e
    .ltorg

    .org 0x80
next:
    ldr r0, =0x0307e1f0
    ldr r1, [r0]
    cmp r1, #0
    fbeq 0x0307d928
    movs r1, #0
    str r1, [r0]
    movw r0, #0x14f
    fb msg_post
    .ltorg

    .org 0xa0
draw:
    ldr ip, =0x0307e1f0
    ldr ip, [ip]
    cmp ip, r5
    it eq
    adreq r1, title
    fb 0x03052bc0
    .align 2
title:
    .short 83,104,117,102,102,108,101,32,70,111,108,100,101,114,0
    .ltorg

    .org 0xe0
    @ Entry to the existing selection function. Stock loads r4 from the
    @ selected node. Remember the choice until the actual file launch.
select_node:
    push {r0,r1}
    ldr r1, =0x0307e1f0
    ldr r0, [r1]
    cmp r0, r4
    ite eq
    moveq r0, #1
    movne r0, #0
    str r0, [r1, #4]
    movs r0, #0
    str r0, [r1]
    pop {r0,r1}
    ldrb r9, [r4, #0x4e]
    fb 0x0307d32e
    .ltorg

    .org 0x110
    @ The same-track resume path omits the mode change. Take the normal
    @ start path for a shuffle request or when leaving shuffle.
restart:
    cmp r0, #1
    fbne 0x0307d7fc
    ldr r0, =0x0307e1f0
    ldr r0, [r0, #4]
    cmp r0, #1
    fbeq 0x0307d7fc
    ldrb r0, [r10, #0x6f]
    cmp r0, #1
    fbeq 0x0307d7fc
    fb 0x0307d77c
    .ltorg

    .org 0x150
back:
    ldr r0, =0x0307e1f0
    movs r1, #0
    str r1, [r0]
    fb 0x0307c1ce
    .ltorg
    .org 0x1f0
    .word 0,0
