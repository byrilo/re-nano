@ patch 22 0307aab4
#include "fw.inc"
    @ Open a direct M3U picker even before a playlist has been loaded.
    strh r4,[r8]
    str r4,[sp]
    ldr r0,=0x0300c6c1
    fb 0x0307abea
    .ltorg
