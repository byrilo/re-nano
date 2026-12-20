@ patch 31 0307e400
#include "fw.inc"
    @ Use the library permutation only for an indexed FAT32 card.
    movs r0,#3
    ldrb r1,[r6,#4]
    cmp r1,#6
    bne done
    ldr r1,=0x03077e74
    ldrb r1,[r1]
    cmp r1,#2
    bne done
    ldr r1,=0x0300c190
    ldrb r2,[r1,#0x42]
    cbnz r2,done
    ldrh r1,[r1,#0x30]
    cbz r1,done
    movs r0,#1
done:
    strh r0,[r6,#8]
    bx lr
    .ltorg
    .org 0x30
    @ Indexed root is row zero, not the FAT root cluster.
    ldrh r2,[fp,#8]
    cmp r2,#1
    ite eq
    moveq r0,#0
    ldrne r0,[r0,#13]
    bx lr
    .org 0x60
    @ Indexed enumeration only supplies the directory attribute.
    ldrb r0,[sp,#83]
    cmp fp,#1
    bne raw
    and r0,r0,#16
    movs r2,#0
    str r2,[sp,#72]
    str r2,[sp,#76]
    str r2,[sp,#80]
    strb r0,[sp,#83]
raw:
    bx lr
    .org 0x90
    ldrh r1,[fp,#8]
    cmp r1,#1
    bne cluster
    push {r0,r2,r4,lr}
    ldr r0,[r4,#8]
    ldr r1,[r4,#12]
    movs r2,#1
    fbl 0x0305d2ce
    strh r0,[r4,#105]
    lsrs r1,r0,#16
    strh r1,[r4,#99]
    pop {r0,r2,r4,pc}
cluster:
    ldrh r1,[r4,#99]
    bx lr
    .org 0xc0
    @ Use the displayed ordinal for playback.
    ldrh r0,[fp,#8]
    cmp r0,#1
    it ne
    ldrbne r0,[sl,#584]
    bx lr
