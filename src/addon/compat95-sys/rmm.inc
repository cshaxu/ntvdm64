; Private RMM capability query, paired with patch95's identity-bound RMM binding.
; This is NOT an INT 21h/52h list of lists or a replacement DOS CDS.
; NTDOS exports file-level drives, not DOS7 block-device strategy/interrupt
; entry points: demGetDPBList only initializes drive/unit/link fields, and
; demGetDpbI uses placeholder DriveAddr values. RMM must not dereference them.
; The 26 slots describe eligibility for RMM raw block mapping (none), not
; drive-letter existence. File access continues through the existing DOS path.
;
; AX=E79C -> DS:DI private empty DDT, ES:BX private RMM initialization view.
; AX=0; other registers and caller flags preserved. Ordinary queries chain.
; Keep this tail after all existing fixed IOS slots and keyboard entry points.
rmm_dispatch:
 cmp ax,0e79ch
 jne root_dispatch
 push cs
 pop ds
 mov di,rmm_ddt
 mov ax,cs
 mov [cs:rmm_view+18h],ax
 mov [cs:rmm_view+2],ax
 mov [cs:rmm_view+28h],ax
 add ax,(rmm_view-$$) / 16
 mov es,ax
 xor bx,bx
 xor ax,ax
 iret

; Only the first node's drive byte and terminal link can be read by RMM.
; FF cannot match a DOS drive index; FFFF terminates the private list.
rmm_ddt:
 dd 0ffffffffh
 db 0ffh,0ffh
rmm_dpb:
 db 0ffh
 times 18h db 0
 dd 0ffffffffh
align 16, db 0
rmm_view:
 dw rmm_dpb,0
 times 16h-($-rmm_view) db 0
 dw rmm_slots,0
 times 21h-($-rmm_view) db 0
 db 26
 times 26h-($-rmm_view) db 0
 dw rmm_dpb,0
rmm_slots:
 times 26*58h db 0
