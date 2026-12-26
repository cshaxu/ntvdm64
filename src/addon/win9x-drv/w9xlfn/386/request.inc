; Only the owner can touch the DOS transfer buffer and conversion scratch.
; A Win95 thread may be rescheduled during nested DOS execution. Let VMM
; block a competing thread without running VM events on the waiting stack.
; VMM mutexes are recursive, but this transfer buffer is not.
acquire_request:
 push dword [request_mutex]
 vmm_call VMM_GET_MUTEX_OWNER
 add esp,4
 test eax,eax
 jz .enter
 inc dword [reentries]
 vmm_call VMM_GET_CURRENT_THREAD
 cmp eax,edi
 je .recursive
.enter:
 push dword 0
 push dword [request_mutex]
 vmm_call VMM_ENTER_MUTEX
 add esp,8
 mov dword [busy],1
 clc
 ret
.recursive:
 stc
 ret
release_request:
 mov dword [busy],0
 push dword [request_mutex]
 vmm_call VMM_LEAVE_MUTEX
 add esp,4
 ret

; Share the original nested frame and result transfer. DOS uses DS:0 for
; chdir and SUBST input/output. The SYS request stays intact at DS:1024.
dispatch_v86:
 push dword 2
 jmp nested_request
dispatch_dos:
 push dword 1
 jmp nested_request
dispatch_request:
 push dword 0
nested_request:
 sub esp,120
 mov edi,esp
 vmm_call 8dh
 vmm_call 82h
 mov eax,[path_buffer]
 shr eax,4
 cmp dword [esp+120],2
 jne .system
 or dword [ebp+2ch],1
 movzx ecx,word [v86_open+2]
 movzx edx,word [v86_open]
 jmp .call
.system:
 mov [ebp+3ch],ax
 cmp dword [esp+120],0
 je .vdd
 mov word [ebp+14h],0
 mov word [ebp+1ch],713bh
 cmp dword [operation],13
 je .dos
 mov word [ebp+1ch],71aah
 cmp dword [operation],7
 jne .dos
 mov edi,[path_buffer]
 mov al,[edi+1034]
 mov ah,2                       ; 7160 asks DOS whether the drive is SUBSTed.
 mov [ebp+10h],ax
.dos:
 or dword [ebp+2ch],1
 movzx ecx,word [dos_original+2]
 movzx edx,word [dos_original]
 jmp .call
.vdd:
 mov word [ebp+4],1024
 movzx ecx,word [dos_entry+2]
 movzx edx,word [dos_entry]
.call:
 vmm_call 4ch
 vmm_call 85h
 mov ax,[ebp+1ch]
 mov [esp+108],ax
 mov ax,[ebp+18h]
 mov [esp+112],ax
 mov eax,[ebp+2ch]
 mov [esp+116],eax
 vmm_call 86h
 mov esi,esp
 vmm_call 8eh
 mov ax,[esp+108]
 cmp dword [esp+120],2
 jne .apply
 cmp ax,7100h
 jne .apply
 test byte [esp+116],1
 jz .apply
 ; The original provider must see the untouched registers on decline.
 add esp,124
 stc
 ret
.apply:
 mov [ebp+1ch],ax
 mov [last_ax],ax
 mov ax,[esp+112]
 mov [ebp+18h],ax
 mov eax,[esp+116]
 and eax,1
 and dword [ebp+2ch],0fffffffeh
 or [ebp+2ch],eax
 mov [last_cf],eax
 add esp,124
 clc
 ret
