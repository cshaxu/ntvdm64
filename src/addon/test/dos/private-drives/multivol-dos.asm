; Independent two-volume DOS witness. Original guest binaries remain unchanged.
bits 16
org 100h
%include "src/addon/test/dos/private-drives/multivol-bpb.inc"
start:
    mov ax,cs
    mov ds,ax
    mov es,ax
    mov ss,ax
    mov sp,stack_top
    mov bx,(image_end-$$+100h+15)/16
    mov ah,4ah
    int 21h
    jc fail
    mov [params+4],cs
    mov [params+8],cs
    mov [params+12],cs
    ; CONFIG.NT must already have installed the driver; no child loader.
    mov ax,0d7a1h
    mov bx,134dh
    int 2fh
    cmp ax,4d13h
%ifdef EXPECT_NO_DRIVER
    jne fail
    cmp bx,0ffffh
    jne fail
    ; The disk vectors must belong to the resident unavailable provider.
    mov [provider_segment],es
    mov ax,3513h
    int 21h
    mov ax,es
    cmp ax,[provider_segment]
    jne fail
    mov ax,3525h
    int 21h
    mov ax,es
    cmp ax,[provider_segment]
    jne fail
    mov ax,3526h
    int 21h
    mov ax,es
    cmp ax,[provider_segment]
    jne fail
    push cs
    pop es
    mov bx,buffer
    mov word [buffer],0a55ah
    mov ax,0201h
    mov cx,1
    mov dx,80h
    int 13h
    jnc fail
    cmp ax,0aa00h
    jne fail
    mov ax,0301h
    int 13h
    jnc fail
    cmp ax,0aa00h
    jne fail
    mov ax,2
    xor dx,dx
    int 25h
    pop si
    jnc fail
    cmp ax,8002h
    jne fail
    mov ax,2
    int 26h
    pop si
    jnc fail
    cmp ax,8002h
    jne fail
    cmp word [buffer],0a55ah
    jne fail
    mov dx,absent_result
    xor cx,cx
    mov ah,3ch
    int 21h
    jc fail
    mov bx,ax
    mov dx,absent_text
    mov cx,absent_end-absent_text
    mov ah,40h
    int 21h
    jc fail
    mov ah,3eh
    int 21h
    mov ax,4c00h
    int 21h
%else
    jne fail
    cmp bx,0ffffh
    je fail
%endif
    push cs
    pop ds
    push cs
    pop es
    ; Unconfigured floppy requests must not reach a host disk handler.
    mov ax,0201h
    mov bx,buffer
    mov cx,1
    xor dx,dx
    int 13h
    jnc fail
    cmp ah,0aah
    jne fail
    mov byte [letter],2
    mov byte [disk],80h
.loop:
    mov al,[letter]
    add al,'A'
    mov [marker],al
    mov dx,marker
    mov ax,3d00h
    int 21h
    jc fail
    mov bx,ax
    mov dx,file_byte
    mov cx,1
    mov ah,3fh
    int 21h
    jc fail
    cmp ax,1
    jne fail
    mov ah,3eh
    int 21h
    mov al,[letter]
    add al,'A'
    cmp [file_byte],al
    jne fail
    ; DOS logical VBR and BIOS partition VBR must match all 512 bytes.
    mov al,[letter]
    xor ah,ah
    mov bx,logical
    mov cx,1
    xor dx,dx
    int 25h
    pop dx
    jc fail
    mov ax,0201h
    mov bx,buffer
    mov cx,1
    mov dh,1
    mov dl,[disk]
    int 13h
    jc fail
    mov si,logical
    mov di,buffer
    mov cx,256
    repe cmpsw
    jne fail
    mov al,[disk]
    cmp [buffer+36],al
    jne fail
    mov al,[letter]
    cmp [buffer+39],al
    jne fail
    ; Write distinct VBR OEM bytes through DOS, read through BIOS.
    add al,'A'
    mov [logical+3],al
    mov al,[letter]
    xor ah,ah
    mov bx,logical
    mov cx,1
    xor dx,dx
    int 26h
    pop dx
    jc fail
    mov ax,0201h
    mov bx,buffer
    mov cx,1
    mov dh,1
    mov dl,[disk]
    int 13h
    jc fail
    mov al,[letter]
    add al,'A'
    cmp [buffer+3],al
    jne fail
    ; MBR write goes to this disk's session memory.
    xor dh,dh
    mov ax,0201h
    int 13h
    jc fail
    mov al,[letter]
    add al,'A'
    mov [buffer],al
    mov ax,0301h
    int 13h
    jc fail
    mov byte [buffer],0
    mov ax,0201h
    int 13h
    jc fail
    mov al,[letter]
    add al,'A'
    cmp [buffer],al
    jne fail
    ; Find MARKER.TXT through BIOS root-directory sectors and read its data.
    multivol_geometry logical, fail
    mov [root_lba],ax
    mov [data_lba],bx
    mov [sectors_per_cluster],cx
.root:
    mov ax,[root_lba]
    call read_lba
    jc fail
    xor si,si
.entry:
    cmp byte [buffer+si],0
    je fail
    push si
    add si,buffer
    mov di,short_marker
    mov cx,11
    repe cmpsb
    pop si
    je .found
    add si,32
    cmp si,512
    jb .entry
    inc word [root_lba]
    mov ax,[data_lba]
    cmp [root_lba],ax
    jb .root
    jmp fail
.found:
    mov ax,[buffer+si+26]
    sub ax,2
    mul word [sectors_per_cluster]
    test dx,dx
    jnz fail
    add ax,[data_lba]
    jc fail
    call read_lba
    jc fail
    mov al,[file_byte]
    cmp [buffer],al
    jne fail
    inc byte [letter]
    inc byte [disk]
    cmp byte [letter],4
    jb .loop
    ; A disk outside the table must fail, never reach the underlying handler.
    mov ax,0301h
    mov bx,buffer
    mov cx,1
    mov dx,0feh
    int 13h
    jnc fail
    ; The released SYS must include the bounded request ring, not an older
    ; presence-only image paired with a newer source receipt.
    mov ax,0d7a1h
    mov bx,134dh
    int 2fh
    cmp ax,4d13h
    jne fail
    cmp dword [es:di],'I13A'
    jne fail
    cmp word [es:di+4],2
    jne fail
    cmp word [es:di+6],32
    jne fail
    cmp cx,12
    jbe fail
    cmp cx,12+32*32
    ja fail
    sub cx,12
    test cx,31
    jnz fail
    push cs
    pop es
    mov dx,result
    xor cx,cx
    mov ah,3ch
    int 21h
    jc fail
    mov bx,ax
    mov dx,success
    mov cx,success_end-success
    mov ah,40h
    int 21h
    jc fail
    mov ah,3eh
    int 21h
%ifdef LAUNCH_WINDOWS
    mov dx,win
    mov bx,params
    mov ax,4b00h
    int 21h
    jc fail
%endif
    mov ax,4c00h
    int 21h
read_lba:
    xor dx,dx
    mov cx,63
    div cx
    mov cl,dl
    inc cl
    xor dx,dx
    mov bx,16
    div bx
    mov dh,dl
    mov dl,[disk]
    mov ch,al
    mov ax,0201h
    mov bx,buffer
    int 13h
    ret
fail:
    mov ax,4c7fh
    int 21h
%ifdef EXPECT_NO_DRIVER
absent_result db 'C:\NOADDON.TXT',0
provider_segment dw 0
absent_text db 'RESIDENT BACKEND UNAVAILABLE INT13/25/26 DENIED',13,10
absent_end:
%endif
win db 'C:\W31\WIN.COM',0
marker db 'C:\MARKER.TXT',0
short_marker db 'MARKER  TXT'
result db 'C:\MULTIDOS.TXT',0
success db 'DOS C=80 D=81 FILE=FAT BOOT=PRIVATE UNKNOWN=DENIED',13,10
success_end:
letter db 0
disk db 0
file_byte db 0
root_lba dw 0
data_lba dw 0
sectors_per_cluster dw 0
params dw 0,tail,0,0,0,0,0
tail db 0,13
buffer times 512 db 0
logical times 512 db 0
times 1024 db 0
stack_top:
image_end:
