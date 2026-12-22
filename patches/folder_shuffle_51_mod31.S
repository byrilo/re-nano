@ patch 31 0307dcb8
#include "fw.inc"
    @ Only row 1 is TF Card. Never replace the SD index to browse flash.
    .equ mount, _patch_start+0x5a
    ldrh r0,[r8,#0x1ee]
    cmp r0,#1
    bne mount
    mov r1,sl
    ldrb r0,[r1,#15]
    cmp r0,#4
    bne ask
    ldrb r0,[r1,#0x42]
    cbnz r0,ask
    ldrh r0,[r1,#0x30]
    cbnz r0,mount
ask:
    fb 0x0307e454
    .org 0x1e
    @ Stock confirmation starts at 0307dcd6.
