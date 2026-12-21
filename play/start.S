#if GL_DAILY_MIX
    .syntax unified
    .thumb
    .text
    @ Mod33 chooses the advance implementation by TRACK[7]. Use the
    @ sequential route for this call only, without modifying global mode.
    .global gl_mix_route
    .type gl_mix_route, %function
gl_mix_route:
    push {r0,r1,r4,lr}
    bl gl_mix_active
    cmp r0,#0
    pop {r0,r1,r4,lr}
    ldr r1,[r1,#12]
    ite ne
    movne r2,#0
    ldreq r2,[r1,#28]
    bx lr
#endif

@ Resident playback module: register-level entry points (see play/hooks.txt).
    .syntax unified
    .thumb
    .text

@ mod33 0x030826e6, codec mailbox ISR after reading cmd (r5) and data (r4);
@ displaced: subs r0, r5, #2; cmp r0, #0x10 (the ISR then does pophs / tbb).
@ gl_ev1 returning nonzero swallows the event (r0 = 0x10, flags hs -> pophs).
    .global gl_mbox1
    .type gl_mbox1, %function
gl_mbox1:
    push    {r1, r2, r3, r4, ip, lr}
    mov     r0, r5
    mov     r1, r4
    bl      gl_ev1
    cmp     r0, #0
    pop     {r1, r2, r3, r4, ip, lr}
    bne     1f
    subs    r0, r5, #2
    cmp     r0, #0x10
    bx      lr
1:  movs    r0, #0x10
    cmp     r0, #0x10
    bx      lr

@ mod33 0x030828a4, file mailbox ISR; displaced: sub.w r0, r5, #0x66
    .global gl_mbox2
    .type gl_mbox2, %function
gl_mbox2:
    push    {r0, r1, r2, r3, ip, lr}
    mov     r0, r5
    mov     r1, r4
    bl      gl_ev2
    pop     {r0, r1, r2, r3, ip, lr}
    sub.w   r0, r5, #0x66
    bx      lr

@ mod33 0x0308378a: bl 0x0308304e at the start of every music service pass
    .global gl_svc
    .type gl_svc, %function
gl_svc:
    push    {r0, r1, r2, r3, ip, lr}
    bl      gl_service_pre
    pop     {r0, r1, r2, r3, ip, lr}
    ldr     ip, =0x0308304f
    bx      ip

@ mod33 0x0308178c: the command thunk (b.w 0x030830f0), lr = caller
    .global gl_cmd_shim
    .type gl_cmd_shim, %function
gl_cmd_shim:
    push    {r0, r1, r2, r3, ip, lr}
    bl      gl_cmd
    pop     {r0, r1, r2, r3, ip, lr}
    ldr     ip, =0x030830f1
    bx      ip

@ "wrap" probe sites: log, then the original call with untouched registers
@ and stack (stack arguments still reach it; reentrant).
    .global gl_wrap
    .type gl_wrap, %function
gl_wrap:
    push    {r0, r1, r2, r3, r4, lr}
    mov     r0, lr
    bl      gl_wrap_enter       @ -> original target | 1
    mov     ip, r0
    pop     {r0, r1, r2, r3, r4, lr}
    bx      ip

@ mod33 0x030822b6: AudioStart's final b.w dbg_printf("MusicService start ok")
    .global gl_probe_started
    .type gl_probe_started, %function
gl_probe_started:
    push    {r0, r1, r2, r3, r4, lr}
    bl      gl_started
    pop     {r0, r1, r2, r3, r4, lr}
    ldr     ip, =0x03071f45
    bx      ip
    .ltorg

#if GL_LOG_FILE == 4 || GL_LOG_FILE == 5
    .global gl_mp_size
    .type gl_mp_size, %function
gl_mp_size:
    push {r4, lr}
    bl gl_mp_prepare
    str r0, [r4, #4]
    pop {r4, pc}

    .global gl_mp_tell
    .type gl_mp_tell, %function
gl_mp_tell:
    push {r1, r2, r3, lr}
    bl gl_mp_position
    pop {r1, r2, r3, lr}
    str r0, [r2, #4]
    bx lr
#endif
