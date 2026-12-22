@ patch 27 0307d396
#include "fw.inc"
    @ Both Back handlers arrive with r0 = FI list type (10 or 99).
    @ Indexed playback stores an index, not a FAT cluster, in FI+0x34.
    @ Match mod31 filter 6 and use indexed traversal for the local-to-global
    @ conversion. Keep the original raw browser parameters for type 99.
    cmp r0,#10
    ite eq
    moveq r2,#6
    movne r2,r7
    ite eq
    moveq r3,#1
    movne r3,#3
    strb r2,[sp]
    strb r5,[sp,#3]
    ldrh r0,[fp,#2]
    strh r0,[sp,#1]
    movw r1,#0x94f4
    movt r1,#0x0303
    ldr r1,[r1]
    ldr r1,[r1,#28]
    @ Rejoin stock at the filter load. No literal pool at a halfword base.
    fb 0x0307d3c8
    .org 0x32
