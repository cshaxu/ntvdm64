%ifdef ORDERED_COMMAND
%define CUSTOM_COMMAND 1
%endif
%ifdef UNREAD_INPUT
%define CUSTOM_COMMAND 1
%endif
%ifdef WIN95_LFN_PAIR
%define DIRECTORY_PAIR 1
%endif
%ifdef DIRECTORY_PAIR
%define RETAIL_PAIR 1
%endif
%ifdef VISIBLE_RESIZE_ROUNDTRIP
%ifdef PRODUCTION_NATIVE_ONLY
%define RETAIL_PAIR 1
%endif
; BIOS observations from this VM, before the witness moves the cursor.
%macro read_grid 1
pushad
push es
mov ah, 0x0f
int 0x10
mov [grids+%1*8], ah
mov [grids+%1*8+1], bh
mov ah, 3
int 0x10
mov [grids+%1*8+2], dx
mov ax, 0x1130
xor bx, bx
int 0x10
mov [grids+%1*8+4], dl
mov [grids+%1*8+6], cx
pop es
popad
%endmacro
%endif
; Independently authored DOS witness; API results are written after an interval
; so the host can prove two actual VMs were simultaneously executing.
bits 16
org 0x100
%macro diagnostic_marker 0
%ifndef PRODUCTION_NATIVE_ONLY
db 0xc4,0xc4,0x54,254
%endif
%endmacro
%macro keyboard_ready 0
mov si, output
%%name:
cmp byte [si], 0
je %%ready
inc si
jmp %%name
%%ready:
mov word [si-3], 'RD'
mov byte [si-1], 'Y'
mov dx, output
xor cx, cx
mov ah, 0x3c
int 0x21
jc .fail
mov bx, ax
mov dx, vm
mov cx, 4
mov ah, 0x40
int 0x21
jc .fail
cmp ax,4
jne .fail
mov ah, 0x3e
int 0x21
jc .fail
mov word [si-3], 'BI'
mov byte [si-1], 'N'
%endmacro
push cs
pop ds
%ifdef VIDEO_FONT_EARLY_CONTROL
mov word [video_failure], 2
%ifdef VIDEO_FONT_CONTROL
call load_control_fonts
%endif
call check_video_fonts
jc .write
mov word [video_failure], 0
%endif
%ifdef CONTINUATION
diagnostic_marker
%endif
xor ax, ax
mov es, ax
xor di, di
mov ax, 0x1684
mov bx, 0x7f80
int 0x2f
mov [api], di
mov [api+2], es
mov ax, es
or ax, di
jz .write
xor ax, ax
call far [api]
pushf
pop word [status]
mov [signature], eax
mov [vm], ebx
mov [generation], edx
mov [generation+4], esi
mov ax, 0xffff
call far [api]
pushf
pop word [negative_status]
mov [negative_result], eax
mov ax, 1
call far [api]
jc .write
mov [callback], edx
test edx, edx
jz .write
push ebp
push edi
mov [before_sp], sp
.callback:
mov ebp, 0x12345678
mov edi, 0x76543210
xor ax, ax
std
call far [callback]
pushf
pop word [callback_flags]
cld
%ifdef GUEST_GRID_CONTROL
mov [grid_return], eax
mov word [grid_stage], 1
%endif
cmp sp, [before_sp]
jne .callback_error
cmp ebp, 0x12345678
jne .callback_error
cmp edi, 0x76543210
jne .callback_error
cmp eax, [signature]
jne .callback_error
cmp ebx, [vm]
jne .callback_error
cmp edx, [generation]
jne .callback_error
cmp esi, [generation+4]
jne .callback_error
test word [callback_flags], 1
jnz .callback_error
test word [callback_flags], 0x400
jz .callback_error
jmp .callback_next
.callback_error:
inc word [callback_errors]
.callback_next:
inc word [callback_count]
cmp word [callback_count], 160
jb .callback
pop edi
pop ebp
%ifdef CONTINUATION
diagnostic_marker
mov dx, test_directory
mov ah, 0x3b
int 0x21
diagnostic_marker
jc .write
mov dl, [test_directory]
sub dl, 'A'
mov ah, 0x0e
int 0x21
mov ah, 0x19
int 0x21
mov [default_drive], al
mov ax, 9
call far [api]
jc .write
mov [command_callback], edx
%ifdef VIDEO_SHORT_FONT
push es
mov ax, 0x1112
xor bx, bx
int 0x10
mov ax, 0x1130
xor bx, bx
int 0x10
mov [video_last_row], dl
pop es
%endif
%ifdef GUEST_GRID_CONTROL
%ifndef GUEST_GRID_SWITCH
call setup_guest_grid
%endif
%endif
%ifdef BLOCKED_KEYBOARD
cmp byte [role],'A'
jne .ordinary_keyboard
keyboard_ready
.ordinary_keyboard:
%endif
push ebp
push edi
push es
mov al, [role]
%ifdef REAL_COMMAND
%ifndef CUSTOM_COMMAND
sub al, 'A'
add al, '7'
mov [test_command+13], al
%endif
%else
mov [test_command+5], al
%endif
mov al, [role]
mov [test_environment+5], al
mov ax, cs
add ax, (test_environment-$$+0x100)/16
mov es, ax
%ifdef REAL_COMMAND
push dword -1
push dword -1
push dword -1
%else
push dword 0x33333333
push dword 0x22222222
push dword 0x11111111
%endif
mov [standard_offset], sp
mov di, test_command
mov cx, test_command_end - test_command
.find_tail_end:
cmp byte [di], 13
je .tail_ready
inc di
loop .find_tail_end
jmp .fail
.tail_ready:
mov [test_command_cr], di
%macro continuation_case 1-2 0
; cmdExec consumes the CR in place. Every call supplies a fresh DOS tail.
mov di, [test_command_cr]
mov byte [di], 13
%ifdef GUEST_CODEPAGE
mov word [codepage_stage], 1
mov ax, 0x6601
int 0x21
mov [codepage_actual], bx
mov [codepage_result], ax
jc %%error
cmp bx, GUEST_CODEPAGE
jne %%error
%endif
%ifdef GUEST_GRID_SWITCH
call setup_guest_grid
%endif
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 10
%endif
%ifdef CUSTOM_COMMAND
mov byte [test_environment+13], '0'+%2
%endif
%ifdef DIRECTORY_YIELD
; Diagnostic scheduling control: ordinary guest yielding, no deferred host
; completion. Retain the same directory assertion after other VMs can run.
xor ax, ax
int 0x1a
mov [directory_tick], dx
%%yield:
mov ax, 0x1680
int 0x2f
xor ax, ax
int 0x1a
sub dx, [directory_tick]
cmp dx, 18
jb %%yield
%endif
mov ah, 0x47
mov dl, [default_drive]
inc dl
mov si, direct_directory
int 0x21
jc %%error
push es
mov ah, 0x52
int 0x21
mov [directory_lol], bx
mov [directory_lol+2], es
mov eax, [es:bx+0x16]           ; original SysInitVars.SYSI_CDS
mov [directory_cds], eax
mov al, [es:bx+0x21]            ; original SysInitVars.SYSI_NCDS
mov [directory_cds_count], al
%ifdef DIRECTORY_NETCDS
; NTDOS.SYS/map identity is checked by the diagnostic runner. ES:BX is
; DOSDATA:SYSINITVAR; this map places NetCDS at DOSDATA:13f3.
cmp bx, 0x26
jne %%error
mov [directory_netcds_segment], es
push ds
push es
pop ds
mov si, 0x13f3
push cs
pop es
mov di, directory_netcds
mov cx, 64
cld
rep movsb
pop ds
pushad
movzx edx, word [directory_netcds_segment]
shl edx, 4
add edx, 0x13f3
mov eax, 0x4e430000
mov al, [role]
diagnostic_marker
popad
%endif
pop es
; Distinct real BIOS text per VM, with a nonzero cursor to prove restoration.
xor bx, bx
xor dx, dx
mov ah, 2
diagnostic_marker
int 0x10
diagnostic_marker
mov al, [role]
mov ah, 9
mov bx, 0x001e
mov cx, 1
diagnostic_marker
int 0x10
diagnostic_marker
mov dx, 0x0302
mov ah, 2
int 0x10
diagnostic_marker
mov [before_sp], sp
mov eax, 0x54320000 | (%2 << 8) | %1
mov al, [default_drive]
mov ebx, 0x10203040
mov ecx, 0x50607080
mov cl, [role]
mov [expected_ecx], ecx
mov edx, [command_callback]
mov esi, 0x11220000
mov si, test_command
mov [expected_esi], esi
mov edi, 0x55660000
mov di, direct_directory
mov [expected_edi], edi
mov ebp, 0x99aa0000
mov bp, [standard_offset]
mov [expected_ebp], ebp
std
clc
pushf
pop word [before_flags]
db 0xc4,0xc4,0x54,%1
pushf
pop word [callback_flags]
cld
%ifdef VISIBLE_RESIZE_ROUNDTRIP
%if %1 != 10
read_grid (%2+1)                ; capture rejected commands too
%endif
%endif
%ifdef GUEST_GRID_CONTROL
mov [grid_return], eax
mov word [grid_stage], 1
%endif
cmp sp, [before_sp]
jne %%error
%ifdef REAL_COMMAND
%if %1 == 10
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 20
%endif
%ifdef PRODUCTION_COMSPEC_ONLY
cmp eax, 0x5432002b
%elifdef NESTED_MAP_DIRECT
%ifdef NESTED_MAP_MISSING
cmp eax, 0x54320033
%else
cmp byte [role], 'A'
jne %%nested_b
cmp eax, 0x54320025
jmp %%nested_checked
%%nested_b:
cmp eax, 0x54320026
%%nested_checked:
%endif
%else
cmp eax, 0x54320000
%endif
jne %%error
%else
cmp byte [role], 'A'
jne %%native_b
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 21
%endif
cmp eax, 0x54320025 | (%2 << 8)
jne %%error
jmp %%native_result
%%native_b:
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 22
%endif
cmp eax, 0x54320026 | (%2 << 8)
jne %%error
%%native_result:
%endif
%else
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 21
%endif
cmp eax, 0x54320025 | (%2 << 8)
jne %%error
%endif
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 23
%endif
cmp ebx, 0x10203040
jne %%error
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 24
%endif
cmp ecx, [expected_ecx]
jne %%error
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 25
%endif
cmp edx, [command_callback]
jne %%error
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 26
%endif
cmp esi, [expected_esi]
jne %%error
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 27
%endif
cmp edi, [expected_edi]
jne %%error
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 28
%endif
cmp ebp, [expected_ebp]
jne %%error
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 29
%endif
mov ax, [callback_flags]
xor ax, [before_flags]
test ax, 0x0ed5                 ; arithmetic flags, DF, IF and result CF
jnz %%error
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 2
; BIOS1130 returns ES:BP; ES still owns the next command's environment.
push es
mov ax, 0x1130
xor bx, bx
int 0x10
pop es
mov [grid_actual_row], dx
mov [grid_actual_height], cx
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 30
%endif
cmp dl, [grid_last_row]
jne %%error
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 31
%endif
cmp cx, [grid_height]
jne %%error
cmp byte [grid_small], 0
je %%grid_b
cmp dl, 24
jbe %%error
%ifdef GUEST_SCANLINE_CONTROL
cmp dl, 49
jne %%error
%endif
cmp cx, 8
jne %%error
jmp %%grid_ok
%%grid_b:
cmp dl, 24
jne %%error
cmp cx, 16
jne %%error
%%grid_ok:
mov ax, 0x0f00
int 0x10
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 32
%endif
cmp ah, 80
jne %%error
mov word [grid_stage], 33
call check_video_fonts
jc %%error
inc word [font_checks]
mov word [grid_stage], 34
call check_guest_palette
jc %%error
inc word [palette_checks]
%endif
%ifdef GUEST_CODEPAGE
%if %1 != 10
mov word [codepage_stage], 2
mov ax, 0x6601
int 0x21
mov [codepage_actual], bx
mov [codepage_result], ax
jc %%error
cmp bx, GUEST_CODEPAGE
jne %%error
xor bx, bx
xor dx, dx
mov ah, 2
int 0x10
mov ah, 8
int 0x10
mov [codepage_cell], ax
%if GUEST_CODEPAGE == 850
cmp ax, 0x2fbd
%else
cmp ax, 0x2f9b
%endif
jne %%error
%endif
%endif
%ifdef RESIZED_COMMAND
%if %1 != 10
; Verify the applied guest-visible cell, not only native API success.
%ifdef VISIBLE_RESIZED_COMMAND
%ifndef VISIBLE_RESIZE_ROUNDTRIP
push es                         ; BIOS1130 returns ES:BP, not only dimensions
mov ax, 0x1130
xor bx, bx
int 0x10
pop es
cmp dl, 49
jne %%error
%endif
%endif
mov ah, 2
xor bx, bx
xor dx, dx
%ifdef VISIBLE_RESIZED_COMMAND
mov dh, 25
%ifdef VISIBLE_RESIZE_ROUNDTRIP
%if %2 == 1
mov dh, 12
%endif
%endif
%endif
int 0x10
mov ah, 8
int 0x10
cmp ah, 0x2f
jne %%error
mov bl, [role]
add bl, 'a'-'A'
cmp al, bl
jne %%error
%endif
%endif
%ifndef REAL_COMMAND
mov ah, 3
xor bx, bx
int 0x10
cmp dx, 0x0504
jne %%error
; Read back the independently applied host result in this actual guest VM.
mov ah, 2
xor bx, bx
xor dx, dx
int 0x10
mov ah, 8
int 0x10
cmp ah, 0x2f
jne %%error
mov bl, [role]
add bl, 'a'-'A'
cmp al, bl
jne %%error
%endif
%ifdef VIDEO_APPLICATION
%ifdef VIDEO_SHORT_FONT
mov word [video_failure], 3
push es
mov ax, 0x1130
xor bx, bx
int 0x10
pop es
mov [video_height], cx
cmp cx, 8
jne %%error
cmp dl, [video_last_row]
jne %%error
%endif
mov word [video_failure], 1
mov ax, 0x1015
mov bx, 7
int 0x10
cmp ch, 0
jne %%error
cmp byte [role], 'A'
jne %%blue
cmp dh, 63
jne %%error
cmp cl, 0
jne %%error
jmp %%palette_done
%%blue:
cmp dh, 0
jne %%error
cmp cl, 63
jne %%error
%%palette_done:
%ifdef VIDEO_FONT_CONTROL
; Independent ordinary DOS BIOS control, not evidence of driver font loading.
call load_control_fonts
%endif
mov word [video_failure], 2
call check_video_fonts
jc %%error
mov word [video_failure], 0
%endif
%ifdef UNREAD_INPUT
%if %1 == 8
; Actual BIOS consumer, after the production native command has returned.
; Repeated peek must preserve each word. Twenty words exceed the BIOS ring.
%ifidn UNREAD_MODE,sequence
mov cx,20
%elifidn UNREAD_MODE,repeat
mov cx,20
%else
mov cx,1
%endif
xor si,si
%%returned:
mov [unread_index],si
mov word [unread_stage],1
%ifidn UNREAD_MODE,function
mov ah,0x01
%else
mov ah,0x11
%endif
int 0x16
mov [unread_actual],ax
jz %%error
mov word [unread_stage],2
mov bx,ax
%ifidn UNREAD_MODE,function
mov ah,0x01
%else
mov ah,0x11
%endif
int 0x16
jz %%error
cmp ax,bx
jne %%error
mov word [unread_stage],3
%ifidn UNREAD_MODE,function
mov ah,0x00
%else
mov ah,0x10
%endif
int 0x16
mov [unread_actual],ax
cmp ax,bx
jne %%error
%ifidn UNREAD_MODE,sequence
mov dx,0x1e61
test si,1
jz %%role
mov dx,0x3062
%%role:
cmp byte [role],'A'
je %%compare
mov dx,0x2e63
test si,1
jz %%compare
mov dx,0x2064
%%compare:
%elifidn UNREAD_MODE,repeat
mov dx,0x2c7a
%elifidn UNREAD_MODE,function
mov dx,0x3b00
%elifidn UNREAD_MODE,extended
mov dx,0x8500
%elifidn UNREAD_MODE,oem
mov dx,0x1282                    ; U+00E9 -> CP437 82h, original physical scan
cmp byte [role],'A'
je %%oem_ready
mov dx,0x1e84                    ; U+00E4 -> CP437 84h in the other VM
%%oem_ready:
%endif
mov word [unread_stage],4
mov [unread_expected],dx
cmp ax,dx
jne %%error
inc si
loop %%returned
mov word [unread_stage],5
%ifidn UNREAD_MODE,function
mov ah,0x01
%else
mov ah,0x11
%endif
int 0x16
jnz %%error
mov word [unread_stage],0
%endif
%endif
%ifdef GUEST_GRID_CONTROL
mov word [grid_stage], 0
%endif
inc word [continuation_count]
jmp %%done
%%error:
%ifdef GUEST_GRID_CONTROL
push ax
mov ax, [grid_stage]
mov [grid_failure], ax
mov eax, [grid_return]
mov [grid_failure_return], eax
mov ax, [grid_actual_row]
mov [grid_failure_row], ax
mov ax, [grid_actual_height]
mov [grid_failure_height], ax
pop ax
%endif
inc word [continuation_errors]
%%done:
%endmacro
%ifndef PRODUCTION_COMSPEC_ONLY
%ifdef VISIBLE_RESIZE_ROUNDTRIP
read_grid 0
%endif
continuation_case 8
%ifdef GUEST_RESUME_ORDER
; Publish only after the macro checks the returned CPU frame and exit code.
cmp word [continuation_errors], 0
jne .resume_ack_done
mov dx, resume_ack
xor cx, cx
mov ah, 0x3c
int 0x21
jc .resume_ack_failed
mov bx, ax
mov dx, role
mov cx, 1
mov ah, 0x40
int 0x21
jc .resume_ack_close_failed
cmp ax, 1
jne .resume_ack_close_failed
mov ah, 0x3e
int 0x21
jnc .resume_ack_done
jmp .resume_ack_failed
.resume_ack_close_failed:
mov ah, 0x3e
int 0x21
.resume_ack_failed:
inc word [continuation_errors]
.resume_ack_done:
%endif
%ifndef DIRECT_IMAGE_ONLY
continuation_case 8, 1
%endif
%endif
%ifndef PRODUCTION_NATIVE_ONLY
continuation_case 10
%elifdef PRODUCTION_COMSPEC_ONLY
continuation_case 10
%endif
%ifdef NESTED_COMMAND
; Retain actual guest text after the nested command. Merely queueing MEM
; and observing EXIT is not proof that MEM executed or its output returned.
push ds
mov dx, nested_output
xor cx, cx
mov ah, 0x3c
int 0x21
jc .nested_failed
mov bx, ax
mov ax, 0xb800
mov ds, ax
xor dx, dx
mov cx, 4000
mov ah, 0x40
int 0x21
pushf
push ax
mov ah, 0x3e
int 0x21
pop ax
popf
jc .nested_failed
cmp ax, 4000
jne .nested_failed
pop ds
jmp .nested_done
.nested_failed:
pop ds
inc word [continuation_errors]
.nested_done:
%endif
add sp, 12
pop es
pop edi
pop ebp
%endif
; Counted completion must survive arriving before the wait. Two signals
; followed by two waits would hang if completion were only a boolean pulse.
mov ebx, [vm]
mov edx, [generation]
mov esi, [generation+4]
mov ax, 3
call far [api]
jc .semaphore_error
mov ax, 3
call far [api]
jc .semaphore_error
mov ax, 2
call far [api]
jc .semaphore_error
inc word [wait_count]
mov ax, 2
call far [api]
jc .semaphore_error
inc word [wait_count]
; A stale generation must not deposit a completion on a live reused handle.
mov edx, [generation]
xor edx, 0x80000000
mov ax, 3
call far [api]
jnc .semaphore_error
inc word [wait_count]
jmp .pair
.semaphore_error:
inc word [wait_errors]
.pair:
%ifdef CHAIN_EDITORS
; Measure the actual two-VM rendezvous, including the blocked peer.
xor ax, ax
int 0x1a
mov [start], dx
mov [start+2], cx
%endif
%ifdef DIRECTORY_PAIR
; A changes directory before publishing PAIR.KEY. B changes it only after
; reading the key, while A is blocked. Both read back after the second CD.
%macro change_directory 0
%ifdef WIN95_LFN_PAIR
mov dl,[test_directory]
and dl,0dfh
sub dl,'A'
mov ah,0eh
int 21h
%endif
mov dx, test_directory
mov ah, 0x3b
int 0x21
jc .pair_error
%endmacro
%endif
; Test-only file rendezvous. It is not the bridge's notification transport.
; A publishes its identity, then blocks. B must report A was waiting when it
; signals. The outer owned observer bounds failures; no product timeout exists.
cmp byte [role], 'A'
jne .peer
%ifdef DIRECTORY_PAIR
change_directory
%endif
%ifdef CHAIN_EDITORS
; Publish only a closed, complete identity. B can run between CREATE and WRITE.
push ds
pop es
mov si, pair_ready
mov di, pair_temp
cld
.copy_name:
lodsb
stosb
test al, al
jnz .copy_name
mov byte [di-2], 0x24 ; PAIR.KE$
mov dx, pair_temp
%else
mov dx, pair_ready
%endif
xor cx, cx
mov ah, 0x3c
int 0x21
jc .pair_error
mov bx, ax
mov dx, vm
mov cx, 12
mov ah, 0x40
int 0x21
jc .pair_error
cmp ax, 12
jne .pair_error
mov ah, 0x3e
int 0x21
jc .pair_error
%ifdef CHAIN_EDITORS
push ds
pop es
mov dx, pair_temp
mov di, pair_ready
mov ah, 0x56
int 0x21
jc .pair_error
%endif
mov ax, 2
call far [api]
jc .pair_error
inc word [pair_count]
jmp .notification
%ifdef CHAIN_EDITORS
; Win3.1 resumes idle (1680h) VMs on 128-tick boundaries. Let the
; timer preempt B for one full tick without declaring the VM idle.
.peer_slice:
xor ax, ax
int 0x1a
mov [peer_tick], dx
.tick:
xor ax, ax
int 0x1a
sub dx, [peer_tick]
cmp dx, 2
jb .tick
ret
%endif
.peer:
mov dx, pair_ready
mov ax, 0x3d00
int 0x21
jnc .peer_open
%ifdef CHAIN_EDITORS
call .peer_slice
%else
mov ax, 0x1680
int 0x2f
%endif
jmp .peer
.peer_open:
mov bx, ax
mov dx, peer_identity
mov cx, 12
mov ah, 0x3f
int 0x21
jc .pair_error
cmp ax, 12
jne .pair_error
mov ah, 0x3e
int 0x21
jc .pair_error
; Give A execution time to enter its wait; the returned waiting flag, not
; this delay, is the evidence that the signal woke a blocked VM.
%ifdef CHAIN_EDITORS
call .peer_slice
%else
xor ax, ax
int 0x1a
mov [peer_tick], dx
.peer_yield:
mov ax, 0x1680
int 0x2f
xor ax, ax
int 0x1a
sub dx, [peer_tick]
cmp dx, 9
jb .peer_yield
%endif
%ifdef DIRECTORY_PAIR
change_directory
%endif
%ifdef WIN95_ORDERED_PROOF
; This Win95 witness checks the observable order separately from the Win3.1
; VMStat_Blocked assertion: A must not finish before B signals.
mov dx, peer_result_path
mov ax, 0x3d00
int 0x21
jc .peer_not_completed
mov bx, ax
mov ah, 0x3e
int 0x21
jmp .pair_error
.peer_not_completed:
cmp ax, 2                         ; file not found
jne .pair_error
%endif
mov ebx, [peer_identity]
mov edx, [peer_identity+4]
mov esi, [peer_identity+8]
%ifdef RETAIL_PAIR
mov ax, 3                          ; retail semaphore signal to VM A
%else
mov ax, 8                          ; host queue + physical IRQ wakes VM A
%endif
call far [api]
jc .pair_error
%ifdef WIN95_ORDERED_PROOF
test ecx, 1                        ; driver wait entered
jz .pair_error
%else
cmp ecx, 0x401                     ; VMM blocked + driver wait entered
jne .pair_error
%endif
inc word [pair_count]
jmp .notification
.pair_error:
inc word [pair_errors]
.notification:
%ifdef DIRECTORY_PAIR
mov dl, [test_directory]
and dl, 0dfh
sub dl, 'A'-1
mov si, actual_directory
mov ah, 0x47
int 0x21
jnc .got_directory
inc word [pair_errors]
.got_directory:
; Exercise the DOS path resolver too. The host put a distinct byte in
; each directory before either VM started. Never supply an absolute path.
mov al, [test_directory]
mov [relative_name], al
%ifdef WIN95_LFN_PAIR
mov [lfn_missing], al
mov [lfn_long], al
mov [lfn_space], al
mov [lfn_chinese], al
%endif
mov dx, relative_name
mov ax, 0x3d00
int 0x21
jc .relative_error
mov bx, ax
mov cx, 1
mov dx, actual_owner
mov ah, 0x3f
int 0x21
pushf
push ax
mov ah, 0x3e
int 0x21
pop ax
popf
jc .relative_error
cmp ax, 1
je .timing                        ; AX=6 is diagnostic-only
.relative_error:
inc word [pair_errors]
jmp .timing
%elifdef RETAIL_PAIR
jmp .timing
%endif
mov ax,6
call far [api]
jc .notification_error
mov [notification_published],edx
mov [notification_published+4],esi
.notification_wait:
mov ax,0x1680
int 0x2f
mov ax,5
call far [api]
jc .notification_error
cmp esi,[notification_published+4]
jb .notification_wait
ja .notification_arrived
cmp edx,[notification_published]
jb .notification_wait
.notification_arrived:
test ecx,ecx
jz .notification_error
cmp ebx,15
ja .notification_error
mov [notification_irq],bx
mov [notification_seen],edx
mov [notification_seen+4],esi
jmp .timing
.notification_error:
inc word [notification_errors]
.timing:
%ifdef WIN95_LFN_PAIR
; Both VMs have changed directory and B has signalled A. Record the public
; INT 21h results even if one open fails. The original DOS control is separate.
mov ah,19h
int 21h
mov [lfn_drive],al
mov bp,lfn_reads
mov si,lfn_long+2
call lfn_read
call lfn_set
mov dl,2
mov ah,0eh
int 21h
mov ah,19h
int 21h
mov [lfn_drive+1],al
call lfn_set
; Append the same long basename to the bound absolute directory.
push ds
pop es
cld
mov di,test_directory
xor al,al
mov cx,64
repne scasb
mov byte [di-1],92
mov si,lfn_long+2
mov cx,lfn_space-lfn_long-2
rep movsb
mov si,test_directory
call lfn_read
mov ax,0e7a5h
mov bx,4c46h
mov cx,1
int 2fh
cmp ax,4c46h
jne .timed
mov [orig21],bx
mov [orig21+2],dx
or bx,dx
jz .timed
mov si,test_directory
call lfn_read
mov si,lfn_missing
call lfn_read
mov si,lfn_chinese
call lfn_read
.timed:
%endif
%ifndef CHAIN_EDITORS
xor ax, ax
int 0x1a
mov [start], dx
mov [start+2], cx
.yield:
mov ax, 0x1680
int 0x2f
%endif
xor ax, ax
int 0x1a
mov [finish], dx
mov [finish+2], cx
%ifndef CHAIN_EDITORS
sub dx, [start]
cmp dx, 54
jb .yield
%endif
.write:
%ifdef KEYBOARD
keyboard_ready
%ifdef CONSUME_KEYBOARD
cmp byte [role], 'A'
jne .read_keyboard
mov ah, 1
int 0x16
jnz .fail                         ; consumed scan must not also reach BIOS
mov word [keyboard_result], 0
jmp .keyboard_done
.read_keyboard:
%endif
mov ah, 0
int 0x16
mov [keyboard_result], ax
%ifdef CONSUME_KEYBOARD
.keyboard_done:
%endif
%endif
mov dx, output
xor cx, cx
mov ah, 0x3c
int 0x21
jc .fail
mov bx, ax
mov dx, result
mov cx, result_end-result
mov ah, 0x40
int 0x21
jc .fail
cmp ax, result_end-result
jne .fail
mov ah, 0x3e
int 0x21
jc .fail
mov ax, 0x4c00
int 0x21
.fail:
mov ax, 0x4c01
int 0x21
%ifdef WIN95_LFN_PAIR
lfn_set:
mov si,relative_name
call lfn_read
mov si,lfn_long
call lfn_read
mov si,lfn_space
call lfn_read
mov si,lfn_chinese
lfn_read:
mov ax,716ch
mov bx,40h
xor cx,cx
mov dx,1
xor di,di
cmp bp,lfn_control
je .control
cmp bp,lfn_update
jne .public
mov bl,42h
.public:
stc
int 21h
jmp .opened
.control:
stc
pushf
call far [cs:orig21]
.opened:
mov [ds:bp],ax
setc byte [ds:bp+2]
jc .done
mov bx,ax
lea dx,[bp+3]
mov cx,1
mov ah,3fh
cmp bp,lfn_update
jne .transfer
mov al,[role]
mov [ds:bp+3],al
mov ah,40h
.transfer:
int 21h
jc .bad
cmp ax,1
je .close
.bad:
mov byte [ds:bp+3],0
.close:
mov ah,3eh
int 21h
jnc .done
mov byte [ds:bp+3],0
.done:
add bp,4
ret
orig21: dd 0
lfn_missing: db '?:Filename Missing.txt',0
lfn_long: db '?:FilenameBeyond83.txt',0
lfn_space: db '?:Directory check.txt',0
lfn_chinese: db '?:',0d6h,0d0h,0ceh,0c4h,' filename.txt',0 ; CP936
%endif
api: dd 0
result:
db 'VMID'
signature: dd 0
vm: dd 0
generation: dq 0
status: dw 1
negative_status: dw 0
negative_result: dd 0
start: dd 0
finish: dd 0
callback: dd 0
callback_count: dw 0
callback_errors: dw 0
wait_count: dw 0
wait_errors: dw 0
pair_count: dw 0
pair_errors: dw 0
notification_published: dq 0
notification_seen: dq 0
notification_irq: dw 0xffff
notification_errors: dw 0
%ifdef DIRECTORY_PAIR
actual_directory: times 64 db 0
actual_owner: db 0
%ifdef WIN95_LFN_PAIR
lfn_drive: dw 0
lfn_reads: times 10*4 db 0ffh
lfn_control: times 4 db 0ffh
times 4 db 0ffh
lfn_update: times 4 db 0ffh
%endif
%endif
%ifdef CONTINUATION
continuation_count: dw 0
continuation_errors: dw 0
%endif
%ifdef VISIBLE_RESIZE_ROUNDTRIP
grids: times 3*8 db 0
%endif
%ifdef VIDEO_APPLICATION
video_failure: dw 0
video_sample0: dw 0
video_sample1: dw 0
video_height: dw 0
video_offset: dw 0
%endif
%ifdef KEYBOARD
keyboard_result: dw 0
%endif
%ifdef UNREAD_INPUT
unread_stage: dw 0
unread_index: dw 0
unread_actual: dw 0
unread_expected: dw 0
%endif
%ifdef GUEST_GRID_CONTROL
grid_failure: dw 0
grid_failure_return: dd 0
grid_failure_row: dw 0
grid_failure_height: dw 0
font_nonzero: dw 0
font_checks: dw 0
palette_checks: dw 0
%ifdef GUEST_GRID_SWITCH
grid_configurations: dw 0
%endif
%endif
%ifdef GUEST_CODEPAGE
codepage_stage: dw 0
codepage_actual: dw 0
codepage_result: dw 0
codepage_cell: dw 0
%endif
result_end:
%ifdef VIDEO_SHORT_FONT
video_last_row: db 0
%endif
%ifdef GUEST_GRID_CONTROL
; Diagnostic scratch is outside the fixed result record.
video_sample0: dw 0
video_sample1: dw 0
video_height: dw 0
video_offset: dw 0
font_capture: db 0
font_before: times 16384 db 0
palette_before: times 64 db 0
grid_stage: dw 0
grid_return: dd 0
grid_actual_row: dw 0
grid_actual_height: dw 0
%endif
%ifdef CONTINUATION
command_callback: dd 0
default_drive: db 0
before_flags: dw 0
standard_offset: dw 0
expected_ecx: dd 0
expected_esi: dd 0
expected_ebp: dd 0
expected_edi: dd 0
direct_directory: times 64 db 0
directory_lol: dd 0
directory_cds: dd 0
directory_cds_count: dd 0
directory_tick: dw 0
%ifdef DIRECTORY_NETCDS
directory_netcds: times 64 db 0
directory_netcds_segment: dw 0
%endif
%ifdef VIDEO_APPLICATION
%define READ_VIDEO_FONTS 1
%endif
%ifdef GUEST_GRID_CONTROL
%define READ_VIDEO_FONTS 1
%endif
%ifdef READ_VIDEO_FONTS
%ifdef VIDEO_FONT_CONTROL
load_control_fonts:
push ax
push bx
push cx
push dx
push di
push bp
push es
push ds
pop es
mov di, control_font
mov cx, 8192
mov al, 0x3c
cmp byte [role], 'A'
je .fill
mov al, 0x66
.fill:
cld
rep stosb
mov ax, 0x1130
xor bx, bx
int 0x10
mov [video_height], cx
push ds
pop es
mov bp, control_font
mov bh, cl
xor bl, bl
mov cx, 256
xor dx, dx
mov ax, 0x1100
int 0x10
push ds
pop es
mov bp, control_font
mov bh, [video_height]
mov bl, 1
mov cx, 256
xor dx, dx
mov ax, 0x1100
int 0x10
pop es
pop bp
pop di
pop dx
pop cx
pop bx
pop ax
ret
control_font: times 8192 db 0
%endif
; Read both actual VGA font banks through this VM's virtual plane mapping.
; Preserve every touched sequencer/graphics register and index latch, including
; the failure path. This is a guest device observation, not a host call trace.
check_video_fonts:
push ax
push bx
push cx
push dx
push si
push di
push bp
push es
mov ax, 0x1130
xor bx, bx
int 0x10
%ifndef VIDEO_FONT_CONTROL
; A control load owns its requested row count. The BIOS can change its
; reported character height while restoring mode registers after that load.
mov [video_height], cx
%endif
mov dx, 0x3c4
in al, dx
mov [video_seq_index], al
mov al, 2
call .read_index
mov [video_regs], al
mov al, 4
call .read_index
mov [video_regs+1], al
mov dx, 0x3ce
in al, dx
mov [video_gc_index], al
mov al, 4
call .read_index
mov [video_regs+2], al
mov al, 5
call .read_index
mov [video_regs+3], al
mov al, 6
call .read_index
mov [video_regs+4], al
mov dx, 0x3c4
mov ax, 0x0402
out dx, ax
mov ax, 0x0704
out dx, ax
mov dx, 0x3ce
mov ax, 0x0204
out dx, ax
mov ax, 0x0005
out dx, ax
mov ax, 0x0406
out dx, ax
mov ax, 0xa000
mov es, ax
mov bl, 0x3c
cmp byte [role], 'A'
je .expected
mov bl, 0x66
.expected:
%ifdef VIDEO_FONT_DIRECT_CONTROL
; Diagnostic control: actual guest MOV stores under the same virtual VGA
; plane selection, rather than the host BIOS's SAS write helper. This is not
; acceptance of the driver's earlier font application.
xor si, si
mov cx, 256
.write_glyph:
xor bp, bp
.write_row:
%ifdef VIDEO_FONT_LINEAR_CONTROL
; Match the original BIOS fallback's DS=0, 32-bit linear operand.
movzx edx, si
movzx eax, bp
add edx, eax
add edx, 0xa0000
push ds
xor ax, ax
mov ds, ax
mov al, bl
mov [edx], al
add edx, 0x4000
mov [edx], al
pop ds
%else
mov [es:si+bp], bl
mov [es:si+bp+0x4000], bl
%endif
inc bp
cmp bp, [video_height]
jb .write_row
add si, 32
loop .write_glyph
%endif
xor di, di
xor si, si
mov cx, 256
.glyph:
xor bp, bp
.row:
mov ax, si
add ax, bp
mov [video_offset], ax
mov al, [es:si+bp]
mov [video_sample0], al
mov al, [es:si+bp+0x4000]
mov [video_sample1], al
%ifdef GUEST_CUSTOM_FONT
; Prove the BIOS actually loaded our per-VM glyph, before comparing snapshots.
cmp si, 65*32
jne .custom_checked
cmp [es:si+bp], bl
jne .mismatch
.custom_checked:
%endif
%ifdef GUEST_GRID_CONTROL
cmp byte [font_capture], 0
je .compare_saved
mov al, [es:si+bp]
mov [font_before+si+bp], al
test al, al
jz .capture_second
inc word [font_nonzero]
.capture_second:
mov al, [es:si+bp+0x4000]
mov [font_before+si+bp+8192], al
test al, al
jz .next_row
inc word [font_nonzero]
jmp .next_row
.compare_saved:
mov al, [font_before+si+bp]
cmp [es:si+bp], al
jne .mismatch
mov al, [font_before+si+bp+8192]
cmp [es:si+bp+0x4000], al
jne .mismatch
.next_row:
%else
cmp [es:si+bp], bl
jne .mismatch
%ifdef VIDEO_DISTINCT_FONTS
mov al, 0x5a
cmp byte [role], 'A'
je .distinct_expected
mov al, 0xa5
.distinct_expected:
cmp [es:si+bp+0x4000], al
%else
cmp [es:si+bp+0x4000], bl
%endif
jne .mismatch
%endif
inc bp
cmp bp, [video_height]
jb .row
add si, 32
loop .glyph
jmp .restore
.mismatch:
mov di, 1
.restore:
mov dx, 0x3ce
mov al, 6
mov ah, [video_regs+4]
out dx, ax
mov al, 5
mov ah, [video_regs+3]
out dx, ax
mov al, 4
mov ah, [video_regs+2]
out dx, ax
mov al, [video_gc_index]
out dx, al
mov dx, 0x3c4
mov al, 4
mov ah, [video_regs+1]
out dx, ax
mov al, 2
mov ah, [video_regs]
out dx, ax
mov al, [video_seq_index]
out dx, al
test di, di
jz .ok
stc
jmp .done
.ok:
clc
.done:
pop es
pop bp
pop di
pop si
pop dx
pop cx
pop bx
pop ax
ret
.read_index:
out dx, al
inc dx
in al, dx
dec dx
ret
video_regs: times 5 db 0
video_seq_index: db 0
video_gc_index: db 0
%endif
%ifdef GUEST_GRID_CONTROL
; Read attribute mapping and all16 text DAC entries from this VM's BIOS.
; ES:BP and the next command's environment remain untouched on return.
check_guest_palette:
push eax
push bx
push cx
push dx
push si
push bp
push es
xor bx, bx
xor si, si
.entry:
mov ax, 0x1007
int 0x10
mov [palette_actual], bh
xor bh, bh
mov ax, 0x1015
int 0x10
mov [palette_actual+1], dh
mov [palette_actual+2], cx
cmp bx, 7
jne .snapshot
cmp ch, 0
jne .bad
cmp byte [role], 'A'
jne .blue
cmp dh, 63
jne .bad
cmp cl, 0
jne .bad
jmp .snapshot
.blue:
cmp dh, 0
jne .bad
cmp cl, 63
jne .bad
.snapshot:
mov eax, [palette_actual]
cmp byte [font_capture], 0
je .compare
mov [palette_before+si], eax
jmp .next
.compare:
cmp [palette_before+si], eax
jne .bad
.next:
add si, 4
inc bx
cmp bx, 16
jb .entry
clc
jmp .done
.bad:
stc
.done:
pop es
pop bp
pop si
pop dx
pop cx
pop bx
pop eax
ret
palette_actual: dd 0
%endif
%ifdef REAL_COMMAND
%ifdef CUSTOM_COMMAND
test_command: db '@VM_ORDER_COMMAND@',0
times 256-($-test_command) db 0
%else
test_command: db 'cmd /c exit 37',13
%endif
%else
test_command: db 'echo X',13
%endif
test_command_end:
test_command_cr: dw 0
align 16, db 0
%ifdef REAL_COMMAND
test_environment: db '@VM_ENVIRONMENT@',0
times 512-($-test_environment) db 0
%else
test_environment: db 'ROLE=X',0,0
%endif
%endif
%ifdef DIRECTORY_PAIR
relative_name: db '?:OWN.TXT',0
%define BIND_DIRECTORY 1
%elifdef CONTINUATION
%define BIND_DIRECTORY 1
%endif
%ifdef BIND_DIRECTORY
test_directory: db '@VM_DIRECTORY@',0
times 128-($-test_directory) db 0
%endif
peer_identity: times 12 db 0
peer_tick: dw 0
role: db '@VM_ROLE@',0
%ifdef GUEST_RESUME_ORDER
resume_ack: db '@VM_RESUME_ACK@',0
times 128-($-resume_ack) db 0
%endif
before_sp: dw 0
callback_flags: dw 0
output: db '@VM_IDENTITY_RESULT@',0
times 128-($-output) db 0
pair_ready: db '@VM_PAIR_READY@',0
times 128-($-pair_ready) db 0
%ifdef CHAIN_EDITORS
pair_temp: times 128 db 0
%endif
%ifdef WIN95_ORDERED_PROOF
peer_result_path: db '@VM_A_RESULT@',0
times 128-($-peer_result_path) db 0
%endif
%ifdef NESTED_COMMAND
nested_output: db '@VM_NESTED_OUTPUT@',0
times 128-($-nested_output) db 0
%endif

%ifdef GUEST_GRID_CONTROL
setup_guest_grid:
pushad
push es
; The guest BIOS owns this change. A requests8-pixel glyphs; B retains16.
; Later host commands must inherit and preserve each VM's real geometry.
%ifdef GUEST_SCANLINE_CONTROL
mov ax, 0x1202
mov bl, 0x30
int 0x10
%endif
mov ax, 3
int 0x10
mov byte [grid_small], 0
cmp byte [role], 'A'
jne .size_selected
mov byte [grid_small], 1
.size_selected:
%ifdef GUEST_GRID_SWITCH
cmp word [continuation_count], 1
jne .size_ready
xor byte [grid_small], 1
.size_ready:
%endif
cmp byte [grid_small], 0
je .grid_ready
mov ax, 0x1112
xor bx, bx
int 0x10
.grid_ready:
mov ax, 0x1130
xor bx, bx
int 0x10
mov [grid_last_row], dl
mov [grid_height], cx
%ifdef GUEST_CUSTOM_FONT
; Original load_font restores mode registers. Use1110 to recalculate rows,
; then query the resulting BIOS geometry instead of assuming1100 preserves it.
push ds
pop es
mov bp, custom_glyph_a
cmp byte [role], 'A'
je .custom_ready
mov bp, custom_glyph_b
.custom_ready:
mov bh, [grid_height]
xor bl, bl
mov cx, 1
mov dx, 65
mov ax, 0x1110
int 0x10
mov ax, 0x1130
xor bx, bx
int 0x10
mov [grid_last_row], dl
mov [grid_height], cx
%endif
; Give the two real VMs distinct DAC7 values through their guest BIOS.
mov ax, 0x1010
mov bx, 7
xor cx, cx
mov dx, 0x3f00
cmp byte [role], 'A'
je .palette_ready
xor dx, dx
mov cl, 63
.palette_ready:
int 0x10
; Capture actual guest-owned glyph bytes before the first native handoff.
mov byte [font_capture], 1
call check_video_fonts
call check_guest_palette
mov byte [font_capture], 0
%ifdef GUEST_GRID_SWITCH
inc word [grid_configurations]
%endif
pop es
popad
ret
grid_small: db 0
grid_last_row: db 0
grid_height: dw 0
%ifdef GUEST_CUSTOM_FONT
custom_glyph_a: times 32 db 0x3c
custom_glyph_b: times 32 db 0x66
%endif
%endif
