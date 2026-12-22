@ patch 31 0307c794
#include "fw.inc"
    @ Both browser printf sites now use the empty string at c794.
    .word 0
folder_start:
    push {r0-r3,r4,lr}
    strh r0, [r7, #0xf2]
    ldr r4, =0x0300c190
    ldr r1, =0x0307e1f4
    ldr r2, [r1]
    movs r0, #0
    str r0, [r1]
    movs r3, #3                @ shuffle stays in the current folder
    cmp r2, #1
    beq apply
    ldrb r3, [r4, #0x1a1]      @ restore user's Folder Jumping preference
    lsls r3, #2
    adds r3, #2                @ sequential
apply:
    strb r3, [r4, #0x6d]
    strb r2, [r4, #0x6f]
    movw r0, #0x113
    fbl msg_post
    movw r0, #0x114
    fbl msg_post
    pop {r0-r3,r4,pc}
    .ltorg
    .org 0x44
    @ One prompt per browser session, including after a decline.
    ldr r1,=0x0307de98
    ldrb r2,[r1]
    cbz r2,first
    fb 0x0307dd12
first:
    strb r0,[r1]              @ File Browser type 6, nonzero
    fb 0x0307dcd6
    .ltorg
    .org 0x58
