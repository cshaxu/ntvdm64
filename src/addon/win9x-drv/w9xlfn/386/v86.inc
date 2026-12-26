; Intercept DOS-box extended opens before Win95 reduces remote names to 8.3.
; NTDOS uses the existing Unicode request. VDMBOOT may decline a local drive.
init_v86:
 cmp dword [dos_entry],0
 jne allocate_direct
.hook:
 pushad
 mov eax,21h
 mov esi,v86_file
 vmm_call 41h
 popad
 ret

v86_file:
 cmp word [ebp+1ch],716ch
 jne .chain
 cmp dword [dos_entry],0
 je .boot
 clc
 pushfd
 pushad
 push dword 3
 jmp exec_pm.acquire
.boot:
 pushad
 call acquire_request
 jc .pass
 call dispatch_v86
 pushfd
 call release_request
 popfd
 popad
 ret
.pass:
 popad
.chain:
 stc
 ret
