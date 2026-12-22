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
    mov r3, r1
    push {lr}
    bl audio_row
    pop {lr}
    bne prev_stock
    ldr r0, =0x0307e1f0
    str r1, [r0]
    movw r0, #0x14f
    fb msg_post
prev_stock:
    fb 0x0307d85e
    .ltorg

    .org 0x6c
picker_back:
    ldrb r0,[r5,#4]
    cmp r0,#14
    bne normal_back
    ldrh r1,[r8,#0x1cc]
    cmp r1,#0
    beq picker_exit
normal_back:
    fb 0x0307c1ce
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

    .org 0xd2
    @ Enter the playlist picker directly at the active root.
    ldrb r0,[r6,#4]
    cmp r0,#14
    fbne 0x0307ba66
    movs r0,#0
    strh r0,[r6,#12]
    bx lr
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

    .org 0x134
    @ Complete a successful import with the stock list header and cursor.
    strb r1,[r0,#0x110]  @ clear stock list flag at 0300c5be
    strh r1,[sp,#8]
    movs r0,#0x5e
    strh r0,[sp,#10]
    add r1,sp,#8
    movs r0,#2
    fbl 0x0306bbca
    fb 0x0307d4f6
    .org 0x150
back:
    ldr r0, =0x0307e1f0
    movs r1, #0
    str r1, [r0]
    b picker_back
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
    .org 0x180
    @ Nonzero return parameter. Keep the existing indexed directory stack
    @ only if the requested song belongs to the previously displayed folder.
restore_folder:
    push {r4-r7}
    ldrh r1, [r6,#8]
    cmp r1,#1
    bne rebuild
    ldr r4,=0x03004e8c
    ldrh r2,[r4,#0x1cc]
    subs r2,#1
    cmp r2,#6
    bhi rebuild
    adds r2,#1
    rsb r3,r2,r2,lsl #3
    add r5,r4,r3,lsl #3
    ldr r1,[r5,#20]
    cbz r1,rebuild
    ldr r2,[r4,#0x1f4]
    cbz r2,rebuild
    ldr r3,=0x030103c0
    ldrb r0,[r3,#4]
    fbl 0x0307a826
    ldr r2,[r4,#0x1f4]
    cmp r0,r2
    bne rebuild
    ldr r2,[r0,#4]
    ldr r1,[r5,#20]
    movs r3,#1
    movs r0,#1
    fbl 0x0305e73c
    cbz r0,rebuild
    ldrh r1,[r6,#6]
    subs r1,r1,r0
    ldrh r2,[r5,#14]
    cmp r1,r2
    bhs rebuild
    b keep_folder
rebuild:
    pop {r4-r7}
    movs r0,#1
    fbl 0x0307be0a
    fb 0x0307bf50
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
    cmp r2, #1
    bhi normal
    mov ip, r2
    ldrh r2, [r7, #0x1cc]
    cmp r2, #7
    bhi normal
    add r3, r7, r2, lsl #1
    ldrh r3, [r3, #0x1ce]
    rsb r2, r2, r2, lsl #3
    add r2, r7, r2, lsl #3
    ldrh r2, [r2, #16]
    add r3, ip
    cmp r2, r3
    bne normal
    mov r3, r5
    cmp ip, #0
    it ne
    ldrne r3, [r3, #4]
    cbz r3, normal
    bl audio_row
    bne normal
    mov r5, r3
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

    .org 0x290
    @ Fresh picker: be0a already selected the FAT root. Song ordinal zero
    @ would underflow the cursor in a directory with no subfolders.
    ldrb r2,[r6,#4]
    cmp r2,#14
    fbne 0x0307bcd0
    bx lr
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
    .org 0x2e4
picker_exit:
    push {r0,lr}
    mov r1,sp
    movs r0,#1
    fbl 0x0306bbca
    pop {r0,pc}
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

    .org 0x390
keep_folder:
    @ Recreate the two visible nodes without resetting directory IDs.
    ldrh r7,[r4,#0x1ee]
    movs r0,#0
    fbl 0x0307be0a
    strh r7,[r4,#0x1ee]
    strh r7,[r4,#0x1f0]
    pop {r4-r7}
    fb 0x0307bf72
    .org 0x3b0
    @ Retry an empty indexed root once using the stock FAT browser.
    push {r4,lr}
    mov r4,r1
    fbl 0x0307bc8a
    ldrh r0,[r4]
    cbnz r0,finish
    ldrh r0,[r6,#8]
    cmp r0,#1
    bne finish
    ldr r0,=0x03004e98
    cmp r4,r0
    bne finish
    movs r0,#3
    strh r0,[r6,#8]
    movs r0,#0
    fbl 0x0307bcd0
finish:
    pop {r4,pc}
    .ltorg

    .org 0x3d8
    @ Type 1 includes M3U. Read only the node's 256 UTF-16 name units.
    @ r3=node, preserve r1 and r3. Z set iff eligible for Shuffle.
audio_row:
    ldrb r2,[r3,#78]
    cmp r2,#1
    bne ineligible
    add r0,r3,#112
    movs r2,#255
scan_name:
    ldrh ip,[r0],#2
    cmp ip,#0
    beq name_end
    subs r2,#1
    bpl scan_name
ineligible:
    bx lr
name_end:
    cmp r2,#250
    bhi ineligible
    subs r0,#10
    fb 0x0307e4d0
