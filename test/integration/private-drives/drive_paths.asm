; Independently authored DOS acceptance probe. Original guest media unchanged.
bits 16
org 100h
    cld
    ; Read the optional batch argument before FindFirst reuses the PSP tail.
%ifdef OPEN_CREATE_ONLY
    cmp word [81h], ' B'
    jne .ready
    mov word [output_name], create_output
%elifdef LFN_FILE_CHECK
    cmp word [81h], ' B'
    jne .ready
    mov word [output_name], long_output
%endif
.ready:
%define ALIAS_DRIVE 'R'
    push ds
    pop es
    mov dx, marker
    mov ax, 3d00h
    int 21h
    jc failed
    mov bx, ax
    mov dx, buffer
    mov cx, 6
    mov ah, 3fh
    int 21h
    jc failed
    cmp ax, 6
    jne failed
    mov ah, 3eh
    int 21h
    mov si, buffer
    mov di, expected
    mov cx, 6
    repe cmpsb
    jne failed
%ifndef OPEN_CREATE_ONLY
    mov dx, host_windows
    mov ax, 4300h
    int 21h
    jnc failed
    mov dx, directory
    mov ah, 39h
    int 21h
    jc failed
    mov dl, 2
    mov ah, 0eh
    int 21h
    mov dx, directory
    mov ah, 3bh
    int 21h
    jc failed
%ifdef SUBST_CHECK
%include "test/integration/private-drives/subst_actions.inc"
%endif
%ifdef ADDED_DRIVE_CHECK
    ; Original NTDOS initializes this chain from demGetPhysicalDriveType.
    ; SYSI_DPB is at List-of-Lists offset 0; DPB_NEXT_DPB is offset 25.
    push es
    mov ah,52h
    int 21h
    les bx,[es:bx]
    mov cx,26
.dpb_next:
    cmp bx,0ffffh
    je added_type_failed
    cmp byte [es:bx],ALIAS_DRIVE-'A'
    je .dpb_found
    les bx,[es:bx+25]
    loop .dpb_next
    jmp added_type_failed
.dpb_found:
    pop es
    mov dl,ALIAS_DRIVE-'A'
    mov ah,0eh
    int 21h
    mov ah,19h
    int 21h
    cmp al,ALIAS_DRIVE-'A'
    jne added_drive_failed
    mov dx,added_marker
    mov ax,3d00h
    int 21h
    jc added_drive_failed
    mov bx,ax
    mov dx,buffer
    mov cx,6
    mov ah,3fh
    int 21h
    jc added_drive_failed
    cmp ax,6
    jne added_drive_failed
    mov ah,3eh
    int 21h
    mov si,buffer
    mov di,expected
    mov cx,6
    repe cmpsb
    jne added_drive_failed
    mov si,added_marker
    mov di,added_path
    xor cx,cx                   ; default full-path query expands real SUBST
    mov ax,7160h
    int 21h
    jc added_query_failed
    mov si,added_path
    mov di,added_marker
    mov cx,added_marker_end-added_marker
    repe cmpsb
    jne added_query_failed
    mov dl,ALIAS_DRIVE-'A'+1
    mov ah,36h
    int 21h
    cmp ax,0ffffh
    je added_drive_failed
    mov dl,2
    mov ah,0eh
    int 21h
%endif
%ifdef LFN_PATH_CHECK
    mov si, relative_file
    mov di, lfn_buffer
    mov cx, 8000h               ; 7160: full guest path, no SUBST expansion
    mov ax, 7160h
    stc
    int 21h
    jnc .lfn_compare
    cmp ax, 7100h
    je lfn_unavailable
    mov ax, 4c0bh
    int 21h
.lfn_compare:
    mov si, lfn_buffer
    mov di, lfn_expected
    mov cx, lfn_expected_end-lfn_expected
    repe cmpsb
    je .lfn_ok
    mov ax, 4c0dh
    int 21h
.lfn_ok:
%endif
%ifdef LFN_FILE_CHECK
%include "test/integration/private-drives/lfn_file_actions.inc"
%endif
    mov dx, relative_file
    xor cx, cx
    mov ah, 3ch
    int 21h
    jc failed
    mov bx, ax
    mov ah, 3eh
    int 21h
    mov dx, relative_file
    mov di, renamed_file
    mov ah, 56h
    int 21h
    jc failed
    mov dx, wildcard
    xor cx, cx
    mov ah, 4eh
    int 21h
    jc failed
    mov si, 9eh
    mov di, renamed_file
    mov cx, 12
    repe cmpsb
    jne failed
    mov dx, renamed_file
    mov ah, 41h
    int 21h
    jc failed
    mov dx, root
    mov ah, 3bh
    int 21h
    jc failed
    mov dx, directory
    mov ah, 3ah
    int 21h
    jc failed
    mov dl, 3
    mov ah, 36h
    int 21h
    cmp ax, 0ffffh
    je failed
%endif
    mov dx, [output_name]
    xor cx, cx
    mov ah, 3ch
    int 21h
    jc failed
    mov bx, ax
    mov dx, message
    mov cx, message_end-message
    mov ah, 40h
    int 21h
    jc failed
    cmp ax, message_end-message
    jne failed
    mov ah, 3eh
    int 21h
    mov bx, 1
    mov dx, message
    mov cx, message_end-message
    mov ah, 40h
    int 21h
    mov ax, 4c25h
    int 21h
%ifdef LFN_PATH_CHECK
lfn_unavailable:
    mov ax, 4c0ch
    int 21h
%endif
%ifdef LFN_FILE_CHECK
lfn_file_failed:
    mov al,[lfn_stage]
    mov ah,4ch
    int 21h
%endif
%ifdef ADDED_DRIVE_CHECK
added_type_failed:
    mov ax,4c21h
    int 21h
added_query_failed:
    mov ax,4c20h
    int 21h
added_drive_failed:
    mov ax,4c1fh
    int 21h
%endif
%ifdef SUBST_CHECK
subst_failed:
    mov al,[subst_stage]
    mov ah,4ch
    int 21h
%endif
failed:
    mov ax, 4c0ah
    int 21h
marker db 'C:\MARKER.TXT',0
output_name dw output
output db 'C:\RESULT.TXT',0
host_windows db 'C:\WINDOWS',0
directory db 'C:\DPROBE',0
root db 'C:\',0
relative_file db 'WRITE.TXT',0
renamed_file db 'RENAMED.TXT',0
wildcard db '*.TXT',0
expected db 'MAPPED'
%ifdef OPEN_CREATE_ONLY
create_output db 'C:\CREATE.TXT',0
message db 'DOS-OPEN-CREATE-OK',13,10
%else
message db 'DOS-MAP-OK',13,10
%endif
message_end:
buffer times 6 db 0
%ifdef LFN_PATH_CHECK
lfn_expected db 'C:\DPROBE\WRITE.TXT',0
lfn_expected_end:
lfn_buffer times 260 db 0
%endif

%ifdef LFN_FILE_CHECK
long_output db 'C:\LONG.TXT',0
lfn_stage db 20
lfn_directory db 'Long Directory',0
lfn_original db 'Long Directory\Original Long Name.txt',0
lfn_renamed db 'Long Directory\Renamed Long Name.txt',0
lfn_wildcard db 'Long Directory\*.txt',0
lfn_leaf db 'Renamed Long Name.txt',0
lfn_leaf_end:
lfn_find_data times 320 db 0
%endif

%ifdef ADDED_DRIVE_CHECK
added_marker db ALIAS_DRIVE,':\MARKER.TXT',0
added_marker_end:
added_path times 260 db 0
%endif

%ifdef SUBST_CHECK
subst_stage db 40
subst_file db ALIAS_DRIVE,':\ALIAS.TXT',0
subst_local db 'C:\DPROBE\ALIAS.TXT',0
subst_on db 'C:\SUBST.ON',0
subst_ack db 'C:\SUBST.ACK',0
subst_buffer times 260 db 0
%endif
