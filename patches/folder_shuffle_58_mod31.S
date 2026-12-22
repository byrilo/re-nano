@ patch 31 0307de80
#include "fw.inc"
    @ Former MemUpdata debug string, no longer referenced by the gate.
    cmp r0,#14
    fbne 0x0307a826
    adr r0,playlist
    bx lr
    .align 2
playlist:
    .word 14, 0x0307de94
    .asciz "M3U"
    @ Reset with the mod31 overlay. Not written to settings or SD.
    .word 0
