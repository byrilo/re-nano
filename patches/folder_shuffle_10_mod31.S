@ patch 31 0307c794
#include "fw.inc"
    @ Two browser debug strings end at c7ec. Both printf sites now use
    @ the empty string at c794. Never enter this hook on folder navigation.
    .word 0
folder_start:
    @ At all three sites r7 = FI, r0 = new list type (10 or 99).
    push {r0-r3,r4,lr}
    ldrh r1, [r7, #0xf2]
    strh r0, [r7, #0xf2]     @ displaced stock instruction
    cmp r1, #1                 @ previous source must be All Songs
    bne done
    ldr r4, =0x0300c190
    ldrb r2, [r4, #0x6f]
    cmp r2, #1
    bne done
    ldrb r2, [r4, #0x6d]
    and r2, r2, #4             @ keep Folder Jumping
    adds r2, #2                @ sequential
    strb r2, [r4, #0x6d]
    movs r2, #0
    strb r2, [r4, #0x6f]
    movw r0, #0x113
    fbl msg_post
    movw r0, #0x114
    fbl msg_post
done:
    pop {r0-r3,r4,pc}
    .ltorg
    .org 0x58
