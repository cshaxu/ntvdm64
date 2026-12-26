control:
 test eax,eax                   ; Sys_Critical_Init
 jz allocate_cwd_mask
 cmp eax,7                      ; Create_VM
 je init_cwd_mask
 cmp eax,2                       ; Init_Complete: reserve callback only
 je init_v86
 cmp eax,3                       ; Sys_VM_Init: system VM, before Win16 starts
 je setup_direct
 cmp eax,1
 je initialize
 jmp skip_direct
allocate_cwd_mask:
 pushad
 push dword 0
 push dword 4
 vmm_call 0a7h                  ; _Allocate_Device_CB_Area
 add esp,8
 mov [cwd_offset],eax
 popad
 cmp dword [cwd_offset],1
 ret
init_cwd_mask:
 push eax
 mov eax,[cwd_offset]
 mov dword [ebx+eax],0
 pop eax
 clc
 ret
allocate_direct:
 pushad
 mov esi,direct21
 xor edx,edx
 vmm_call 0ch                    ; Allocate_PM_Call_Back
 mov [callback21],eax
 popad
 jmp init_v86.hook
setup_direct:
 cmp dword [callback21],0
 je skip_direct
 pushad
 cmp word [old21cs],0
 jne .done
 mov eax,21h
 vmm_call 44h                    ; Get_PM_Int_Vector
 test cx,cx
 jz .done
 mov [old21cs],cx
 mov [old21ip],edx
 mov ecx,[callback21]
 movzx edx,cx
 shr ecx,16
 jz .done
 mov eax,21h
 vmm_call 45h                    ; Set_PM_Int_Vector
.done:
 popad
 clc
 ret
direct21:
 test dword [ebx],180h           ; VMStat_PM_Use32 | VMStat_VxD_Exec
 jnz .forward
 cmp byte [ebp+1dh],71h
 jne .classic
 call select_lfn
 jnc .forward
 vmm_call 47h                    ; Simulate_Iret before updating client AX/CX/CF
 mov eax,21h
 clc
 pushfd
 pushad
 push dword 1                    ; Keep the entry kind local until the mutex is held.
 jmp exec_pm.acquire
.classic:
 cmp dword [ready],0
 je .forward
%ifdef LFNCMP95_TEST_GATE
 cmp dword [test_armed],0
 je .forward
%endif
 push eax
 movzx eax,byte [ebp+1dh]
 cmp byte [classic_operations+eax],0
 pop eax
 je .forward
 cmp byte [ebp+1dh],43h
 jne .extended
 cmp byte [ebp+1ch],1
 ja .forward
.extended:
 cmp byte [ebp+1dh],6ch
 jne .inspect
 cmp byte [ebp+1ch],0
 jne .forward
.inspect:
 pushfd
 pushad
 push dword 2                    ; Original interrupt frame still live.
 jmp exec_pm.acquire
.forward:
 push eax
 mov ax,[old21cs]
 mov [ebp+28h],ax
 mov eax,[old21ip]
 mov [ebp+24h],eax
 pop eax
 ret
skip_direct:
 cmp eax,23h
 je ioctl
 clc
 ret
initialize:
 pushad
 sub esp,108
 mov edi,esp
 vmm_call 8dh
 vmm_call 1                 ; Get_Cur_VM_Handle, never use a Win32 task as a VM.
 call init_cwd_mask
 vmm_call 82h
 mov word [ebp+1ch],0e7a5h
 mov word [ebp+10h],4c46h
 mov word [ebp+18h],1       ; DOS entry saved by W9XCORE before IFSHLP.
 mov eax,2fh
 vmm_call 84h
 cmp word [ebp+1ch],4c46h
 jne .boot
 mov ax,[ebp+10h]
 mov [dos_original],ax
 mov ax,[ebp+14h]
 mov [dos_original+2],ax
 mov word [ebp+1ch],0e7a5h
 mov word [ebp+10h],4c46h
 mov word [ebp+18h],2
 mov eax,2fh
 vmm_call 84h
 cmp word [ebp+1ch],4c46h
 jne .restore
 cmp word [ebp+18h],2
 jne .restore
 mov ax,[ebp+10h]
 mov [dos_entry],ax
 mov ax,[ebp+14h]
 mov [dos_entry+2],ax
 mov word [ebp+1ch],0e7a5h
 mov word [ebp+10h],4c46h
 mov word [ebp+18h],3
 mov eax,2fh
 vmm_call 84h
 cmp word [ebp+1ch],4c46h
 jne .restore
 cmp word [ebp+18h],1
 jne .restore
 mov ax,[ebp+10h]
 mov [jft_entry],ax
 mov ax,[ebp+14h]
 mov [jft_entry+2],ax
 movzx eax,ax
 shl eax,4
 movzx edx,word [ebp+4]
 add eax,edx
 mov [jft_instance+8],eax
 movzx eax,word [ebp]
 mov [jft_instance+12],eax
 jmp .restore
.boot:
 mov word [ebp+1ch],0d74ch
 mov word [ebp+18h],1
 mov word [ebp+10h],4c46h
 mov eax,2fh
 vmm_call 84h
 cmp word [ebp+1ch],4c46h
 jne .restore
 mov ax,[ebp+10h]
 mov [v86_open],ax
 mov ax,[ebp+14h]
 mov [v86_open+2],ax
.restore:
 vmm_call 86h
 mov esi,esp
 vmm_call 8eh
 add esp,108
 cmp dword [dos_original],0
 jne .ntdos
 cmp word [v86_open+2],1
 jc .fail
 jmp .mutex
.ntdos:
 cmp word [dos_entry+2],0
 je .fail
 cmp word [jft_entry+2],0
 je .fail

 push dword 4
 push dword 4096
 vmm_call 0a8h
 add esp,8
 test eax,eax
 jz .fail
 cmp eax,0f0000h
 ja .fail
 mov [path_buffer],eax
.mutex:
 push dword 0
 push dword 0
 vmm_call VMM_CREATE_MUTEX
 add esp,8
 test eax,eax
 jz .fail
 mov [request_mutex],eax
 cmp dword [dos_entry],0
 je .loaded
 mov eax,10154h
 mov esi,exec_pm
 vmm_call 90h
 jc .unhooked
 mov [previous_pm],esi
 mov eax,10084h
 mov esi,jft_dos_exit
 vmm_call 90h
 jc .rollback_pm
 mov [jft_previous_int],esi
 ; VMM retains this descriptor until initialization completes.
 ; Register only after fallible hook installation; success stays resident.
 push dword 0
 push dword jft_instance
 vmm_call 0a6h
 add esp,8
 test eax,eax
 jz .rollback_int
 sub esp,16
 mov esi,esp
 mov dword [esi],0
 mov dword [esi+4],0
 mov eax,2
 call jft_call
 add esp,16
 mov dword [ready],1
.loaded:
 popad
 clc
 ret
.rollback_int:
 mov eax,10084h
 mov esi,jft_dos_exit
 vmm_call 11ch
 jc .keep_resident
.rollback_pm:
 mov eax,10154h
 mov esi,exec_pm
 vmm_call 11ch
 jc .keep_resident
 jmp .unhooked
.keep_resident:
 popad
 clc
 ret
.unhooked:
 push dword [request_mutex]
 vmm_call VMM_DESTROY_MUTEX
 add esp,4
.fail:
 popad
 stc
 ret
