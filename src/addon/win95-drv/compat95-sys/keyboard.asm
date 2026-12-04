; Independently authored DOS7 VKD return-hook ABI adapter.
; Private original IO.SYS 325695...: file 3D90h returns ES:DI to file A3Dh
; (resident offset 043Dh). Original VKD checks 9C 2E FF 0E xx xx 75 01 90 9D.
; Wrap the actual installed BIOS INT16 chain; preserve its registers/flags.
; The k_counter starts at zero, as in the original IO.SYS data at file B0Bh.
; VKD owns any subsequent k_counter updates and return-site virtualization.



k_old16 dd 0
k_old2f dd 0
k_counter dw 0
k_calls dw 0
k_int16:
 ; Preserve the exact VKD return-hook instruction signature.
 jmp k_int16_entry
 times 6-($-k_int16) db 90h
k_return_hook:
 pushf
 dec word [cs:k_counter]
 jnz .done
 nop
.done:
 popf
 retf 2
k_int2f:
 cmp ax,0e798h
 jne .callout
 cmp bx,095abh
 jne .chain
 push cs
 pop es
 mov di,k_return_hook
 mov si,k_counter
 mov dx,k_old16
 xor ax,ax
 iret
.callout:
 cmp ax,1607h
 jne .chain
 cmp bx,000dh
 jne .chain
 inc word [cs:k_calls]
 push cs
 pop es
 mov di,k_return_hook
 iret
.chain:
 jmp far [cs:k_old2f]

k_int16_entry:
 ; The DOS7 wrapper saves IF=1 for an IRET-style BIOS return, then enters
 ; the BIOS with IF=0. A plain PUSHF here saves interrupt-entry IF=0 and
 ; lets an IRET return clear IF in the caller's polling loop.
 ; Preserve VKD's exact published return address while using this tail.
 sti
 pushf
 cli
 push cs
 push word k_return_hook
 jmp far [cs:k_old16]
