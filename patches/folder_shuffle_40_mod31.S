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
    .org 0x40
    @ r5 points to browser config after a successful storage switch.
    push {r6,lr}
    mov r6,r5
    bl choose_volume
    pop {r6,lr}
    movs r0,#1
    fb 0x0307be0a
    .org 0x54
    @ Only File Browser relies on the sorted index.
    ldrb r0,[r5,#4]
    cmp r0,#6
    fbne 0x0307dd12
    fb 0x0307c7d8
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
    .org 0x7c
choose_volume:
    ldr r1,=0x0300c190
    ldrb r2,[r1,#14]
    ldrb r1,[r1,#15]
    cmp r1,r2
    beq _patch_start
    movs r0,#3
    b done
    .ltorg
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

    .org 0xd0
    @ audio_row: r0 points four characters back. Exclude .M3U and .M3U8.
    ldrh r2,[r0,#6]
    cmp r2,#56
    bne dot
    subs r0,#2
dot:
    ldrh r2,[r0]
    cmp r2,#46
    bne music
    ldrh r2,[r0,#2]
    orr r2,#32
    cmp r2,#109
    bne music
    ldrh r2,[r0,#4]
    cmp r2,#51
    bne music
    ldrh r2,[r0,#6]
    orr r2,#32
    cmp r2,#117
    bne music
    movs r2,#1
    bx lr
music:
    movs r2,#0
    bx lr
