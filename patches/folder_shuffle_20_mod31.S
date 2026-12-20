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
    fb 0x0307e2a0
    .org 0xb0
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
    .org 0x160
    @ r0 = 1-based position, r1 = directory, r2 = audio filter, r3 = FS.
    @ Use the stock media counter with the audio filter rather than the
    @ visible count, which can include subdirectories and playlists.
random_start:
    ldr ip, =0x0307e1f4
    ldr ip, [ip]
    cmp ip, #1
    fbne 0x0305e73c
    push {r0-r4,lr}
    b.w cached_count
    .ltorg
    .org 0x1f0
    .word 0,0

    .org 0x200
    @ Render a virtual first row without mutating directory nodes.
    @ r9 counts lines remaining, r5 is the first visible file.
page:
    movs r4, #0
    ldr r1, =header
    str r4, [r1]
    cmp r9, #0
    beq normal
    cmp r0, #0                @ alternate listing mode
    bne normal
    cbz r5, normal
    ldrh r2, [r7, #0x1ee]
    cbnz r2, normal
    ldrh r2, [r7, #0x1cc]
    cmp r2, #7
    bhi normal
    add r3, r7, r2, lsl #1
    ldrh r3, [r3, #0x1ce]
    rsb r2, r2, r2, lsl #3
    add r2, r7, r2, lsl #3
    ldrh r2, [r2, #16]
    cmp r2, r3
    bne normal
    ldrb r2, [r5, #0x4e]
    cmp r2, #1
    bne normal
    str r5, [r1]
    movs r9, #2
normal:
    fb 0x0307cd46
    .ltorg

    .org 0x260
line:
    push {r1}
    mrs r1, APSR
    ldr r0, =header
    ldr r0, [r0]
    cbz r0, ordinary
    mov r5, r0
    ldr r0, =0x0307e1f0
    ldr r0, [r0]
    cmp r0, r5
    ite eq
    moveq r0, #0
    movne r0, #1
    b done
ordinary:
    ldrh r0, [r7, #0x1ee]
done:
    msr APSR_nzcvq, r1
    pop {r1}
    bx lr
    .ltorg

    .org 0x2a0
name:
    ldr ip, =header
    ldr ip, [ip]
    cmp ip, #0
    beq fallback
    cmp r4, #0
    it eq
    adreq r1, short_title
    fb 0x03052bc0
fallback:
    ldr ip, =0x0307e1f0
    ldr ip, [ip]
    cmp ip, r5
    it eq
    adreq r1, title
    fb 0x03052bc0
    .align 2
short_title:
    .short 83,104,117,102,102,108,101,0
    .ltorg
    .org 0x2f0
header:
    .word 0

    .org 0x300
cached_count:
    @ Browser 0307bc8a caches the filtered count at depth*56+14.
    @ Reuse only for the same directory and filter as the playback request.
    ldr r4, =0x03004e8c
    ldrh r0, [r4, #0x1cc]
    cmp r0, #7
    bhi recount
    ldr ip, [r4, #0x1f4]
    cmp ip, #0
    beq recount
    ldr ip, [ip, #4]
    cmp ip, r2
    bne recount
    rsb r0, r0, r0, lsl #3
    add r0, r4, r0, lsl #3
    ldr r4, [r0, #20]
    cmp r4, r1
    bne recount
    ldrh r0, [r0, #14]
    cbnz r0, counted
recount:
    mov r0, r1
    mov r1, r2
    mov r2, r3
    ldr r3, =0x03077e74
    ldrb r3, [r3]
    cmp r3, #3
    beq extended
    fbl 0x0305df6e
    b counted
extended:
    ldr r0, =0x03004e8c
    ldrh r3, [r0, #0x1cc]
    rsb r3, r3, r3, lsl #3
    add r0, r0, r3, lsl #3
    adds r0, #24
    fbl 0x0305e0f6
counted:
    cmp r0, #2
    blo original
    lsrs r1, r0, #16
    bne original
    ldr r1, =0x0300c170
    ldr r1, [r1]
    ldr r2, =0xe000e018
    ldr r2, [r2]
    eors r1, r2
    udiv r2, r1, r0
    mls r1, r2, r0, r1
    adds r1, #1
    str r1, [sp]
original:
    pop {r0-r4,lr}
    fb 0x0305e73c
    .ltorg
