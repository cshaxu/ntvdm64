cpu 386
; Independently authored VTD clock adapter. See README.md for ABI/lifetime.
bits 32
%macro vmm 1
 int 20h
 dd 10000h+%1
%endmacro
segment _LTEXT public align=16 class=CODE use32
control:
 test eax,eax
 jz rtc_init
 cmp eax,1
 je initialize
 cmp eax,5
 je shutdown
 cmp eax,23h
 je ioctl
 clc
 ret
; Register before VTD so its later hook gets first refusal.
rtc_init:
 pushad
 mov eax,1ah
 vmm 42h                    ; Get_V86_Int_Vector
 cmp cx,0f000h
 jne .skip
 cmp dx,0fe6eh
 jne .skip
 mov eax,1ah
 mov esi,rtc_hook
 vmm 41h                    ; Hook_V86_Int_Chain
 jc .return
 mov byte [rtc_installed],1
.skip:
 clc
.return:
 popad
 ret
rtc_hook:
 cmp dword [phase],4
 jne .chain
 test byte [ebx],20h        ; VMStat_PM_Exec
 jnz .chain
 cmp byte [ebp+1dh],2       ; Client_AH, RTC time/date only
 jb .chain
 cmp byte [ebp+1dh],5
 ja .chain
 pushad
 mov eax,1ah
 vmm 42h
 ; HSFLOP overwrote only the segment. Leave other vectors alone.
 cmp cx,1dh
 jne .other
 cmp dx,0fe6eh
 jne .other
 mov ecx,0f000h
 movzx edx,dx
 vmm 4ch                    ; Build_Int_Stack_Frame, resume in SoftPC ROM
 popad
 clc
 ret
.other:
 popad
.chain:
 stc
 ret
release_rtc:
 cmp byte [rtc_installed],0
 je .done
 mov eax,1ah
 mov esi,rtc_hook
 vmm 118h                   ; Unhook_V86_Int_Chain
 mov byte [rtc_installed],0
.done:
 ret
initialize:
 cmp dword [phase],4
 je .ready
 pushad
 mov dword [phase],1
 ; Descriptor: byte-granular, ring0 readable code, 16-bit default size.
 mov eax,bridge16
 mov edx,eax
 shl eax,16
 or eax,bridge_end-bridge16-1
 and edx,0ff000000h
 mov ecx,bridge16
 shr ecx,16
 and ecx,0ffh
 or edx,ecx
 or edx,00009a00h
 push dword 0
 push eax
 push edx
 vmm 76h
 add esp,12
 test eax,eax
 jz .fail
 mov [register_ptr+4],ax
 mov [read_ptr+4],ax
 mov [unregister_ptr+4],ax
 mov dword [phase],2
 call far [register_ptr]
 jc .free
 test ax,ax
 jz .free
 mov [module_handle],ax
 mov dword [phase],3
 ; Verify the bridge before installing a hook.
 call far [read_ptr]
 jc .deregister
 mov [sample_low],eax
 mov [sample_high],edx
 int 20h
 dd 00050007h
 mov [anchor_low],eax
 mov [anchor_high],edx
 ; Anchor the sampled host epoch to the original VTD clock.
 mov eax,[sample_low]
 mov edx,[sample_high]
 sub [anchor_low],eax
 sbb [anchor_high],edx
 mov eax,00050007h
 mov esi,clock_hook
 vmm 90h
 jc .deregister
 mov [previous],esi
 mov dword [phase],4
 popad
.ready:
 clc
 ret
.deregister:
 mov ax,[module_handle]
 call far [unregister_ptr]
.free:
 push dword 0
 movzx eax,word [read_ptr+4]
 push eax
 vmm 77h
 add esp,8
.fail:
 call release_rtc
 popad
 stc
 ret
shutdown:
 pushad
 call release_rtc
 cmp dword [phase],4
 jne .done
 mov eax,00050007h
 mov esi,clock_hook
 vmm 11ch
 ; If unlinking fails, keep the provider alive for any remaining callers.
 jc .done
 mov dword [phase],0
 mov ax,[module_handle]
 call far [unregister_ptr]
 push dword 0
 movzx eax,word [read_ptr+4]
 push eax
 vmm 77h
 add esp,8
.done:
 popad
 clc
 ret
clock_hook:
 ; Win95/98 hook-chain header required by Unhook_Device_Service.
 jmp short .body
 jmp [previous]
.body:
 pushfd
 cli
 pushad
 inc dword [calls]
 mov ax,[module_handle]
 call far [read_ptr]
 jnc .good
 inc dword [failures]
.good:
 add eax,[anchor_low]
 adc edx,[anchor_high]
 mov [esp+28],eax
 mov [esp+20],edx
 popad
 popfd
 ret
ioctl:
 mov eax,[esi+12]
 test eax,eax
 jz .ok
 cmp eax,-1
 je .ok
 cmp eax,1
 jne .bad
 cmp dword [esi+28],24
 jb .bad
 cmp dword [esi+24],0
 je .bad
 cmp dword [esi+32],0
 je .bad
 pushfd
 pushad
 mov edi,[esi+24]
 mov esi,stats
 mov ecx,6
 cld
 rep movsd
 popad
 popfd
 mov edx,[esi+32]
 mov dword [edx],24
.ok:
 xor eax,eax
 clc
 ret
.bad:
 mov eax,87
 clc
 ret
align 16
bridge16:
bits 16
 ; Far call from USE32 puts a 32-bit return offset on the ring0 stack.
 push ds
 push es
 push si
 push di
 push bx
 push cs
 pop ds
 push cs
 pop es
 mov si,dll_name-bridge16
 mov di,init_name-bridge16
 mov bx,read_name-bridge16
 db 0c4h,0c4h,58h,0
 pop bx
 pop di
 pop si
 pop es
 pop ds
 o32 retf
bridge_read:
 db 0c4h,0c4h,58h,2
 o32 retf
bridge_unregister:
 db 0c4h,0c4h,58h,1
 o32 retf
dll_name db 'W9XTIMER.DLL',0
init_name db 'TmrInit',0
read_name db 'TmrRead',0
bridge_end:
bits 32
segment _LDATA public align=16 class=DATA use32
global w9xtimer_ddb
w9xtimer_ddb:
 dd 0
 dw 300h,7fe9h
 db 0,1
 dw 0
 db 'TMRCMP98'
 dd 010000000h
 dd control,0,0,0,0,0,0,0
register_ptr dd 0
 dw 0
read_ptr dd bridge_read-bridge16
 dw 0
unregister_ptr dd bridge_unregister-bridge16
 dw 0
module_handle dw 0
rtc_installed db 0
align 4
previous dd 0
stats:
 dd 38524d54h
phase dd 0
calls dd 0
failures dd 0
sample_low dd 0
sample_high dd 0
anchor_low dd 0
anchor_high dd 0
