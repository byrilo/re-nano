@ patch 31 0307c774
#include "fw.inc"
    @ Former screen-up debug string. Preserve stock autoplay outside picker.
    ldrb r1,[fp,#4]
    cmp r1,#14
    fbne 0x03059f58
    fbl 0x0307065c
    ldr r0,=0x0300c4ae
    movs r1,#14
    strh r1,[r0]
    movs r1,#0
    fb 0x0307e134
    .ltorg
    .org 0x20
