cpu 386
; VDMBOOT.COM - DOS directory boot. Never return through reclaimed NTDOS.
bits 16
org 100h
    jmp start
res dw 0
start:
    mov si,81h
    xor cx,cx
    mov cl,[80h]
    jcxz .argbad
.skip:
    lodsb
    dec cx
    cmp al,' '
    jne .arg
    jcxz .argbad
    jmp .skip
.arg:
    dec si
    inc cx
    cmp al,47
    je bad
    cmp cx,126
    jbe .valid
.argbad:
    jmp bad
.valid:
    mov di,root
    cld
    rep movsb
; Before touching UMB policy, check the NTDOS session and root shell.
    db 0c4h,0c4h,54h,10h ; CMDSVC GETSTARTINFO
    cmp al,1
    jne .shared
    push ds
    mov ax,5501h
    int 2fh
    mov bx,ds
    pop ds
    test ax,ax
    jnz .shared
    cmp bx,[16h]
    je .exclusive
.shared:
    mov ax,4c20h
    int 21h
.exclusive:
    push ds
    pop es
    mov ax,5803h
    mov bx,1
    int 21h
    mov ax,5801h
    mov bx,40h
    int 21h
    mov ah,48h
    mov bx,400h
    int 21h
    jc .fail
    cmp ax,0c000h
    jb .fail
    mov [res],ax
    jmp .ok
.fail:
    mov ax,4c21h
    int 21h
.ok:
    ; This NTIO resident segment supplies the host callback table below.
    xor dx,dx
    mov es,dx
    cmp word [es:16h*4],spckbd_int16
    jne bad
    mov es,[es:16h*4+2]
    cmp dword [es:spckbd_irq1],0c4c03350h
    jne bad
    ; Query the lower DOS while its own policy service is still available.
    xor bp,bp
    xor si,si
    mov ax,5307h
    int 21h
    jc .restricted
    mov [dosonly],al
.restricted:
    call getpath
    mov si,lib
    mov di,init
    mov bx,dispatch
    clc
    db 0c4h,0c4h,58h,0
    jc .libfail
    mov [handle],ax
    call send
    cmp word [req+14],0
    je .ready
    mov ax,[handle]
    db 0c4h,0c4h,58h,1
    mov ax,4c12h
    int 21h
.libfail:
    add al,20h
    mov ah,4ch
    int 21h
.ready:
    mov eax,[req+2]
    and eax,03fffff8h
    mov [mask],eax
    mov eax,[req+6]
    add eax,63
    mov [capacity],eax
    xor edx,edx
    mov ecx,32*63
    div ecx
    mov [fixed_disk],ax
    mov eax,[req+10]
    mov [root_lba],eax
    mov ax,3
    int 10h
    mov ax,[res]
    mov es,ax
    mov si,100h
    mov di,si
    mov cx,spckbd-100h
    cld
    rep movsb
    mov si,100h
    mov di,si
    mov cx,spckbd-100h
    repe cmpsb
    jne bad
    push es
    push word go
    retf
bad:
    mov ax,4c07h
    int 21h
getpath:
    mov es,[2ch]
    xor di,di
    mov cx,7fffh
    xor ax,ax
.next:
    repne scasb
    jne bad
    cmp byte [es:di],0
    jne .next
    lea si,[di+3]
    mov di,lib
    mov bx,di
    push es
    pop ds
    push cs
    pop es
    mov cx,115
.path:
    lodsb
    stosb
    cmp al,'\'
    jne .check
    mov bx,di
.check:
    test al,al
    loopnz .path
    push cs
    pop ds
    jnz bad
    cmp bx,lib
    je bad
    mov di,bx
    mov si,libname
    mov cx,11
    rep movsb
    ret
libname db 'VDMFAT.DLL',0
lib times 128 db 0
init db 'Begin',0
dispatch db 'Serve',0
handle dw 0
req times 7 dw 0
    dw 1
root times 128 db 0
send:
    push cs
    pop ds
    mov si,req
send_packet:
    mov ax,[cs:handle]
    db 0c4h,0c4h,58h,2
    ret
go:
    cli
    mov ax,cs
    mov ss,ax
    mov sp,4000h
; Transfer the old HIMEM A20 notification byte before recycling DOS memory.
    mov bx,a20_state
    db 0c4h,0c4h,52h,06h
    xor ax,ax
    mov es,ax
    ; Retain the BIOS data and real interrupt callers from the live NTIO
    ; segment. Do not execute its virtual CLI/STI/IRET (NTDOS word 0714h).
    mov ds,[es:16h*4+2]
    push cs
    pop es
    xor si,si
    mov di,spckbd
    mov cx,spckbd_size
    cld
    rep movsb
    ; Relocate the nine drive-type offsets with the copied floppy table.
    mov di,spckbd+04a8h
    mov cx,9
.floppy:
    add word [es:di],spckbd
    add di,3
    loop .floppy
    xor ax,ax
    mov es,ax
    mov di,500h
    mov cx,3ec0h
    xor eax,eax
    cld
    rep stosd
    mov ax,1000h
.next:
    mov es,ax
    xor di,di
    push ax
    xor eax,eax
    mov cx,4000h
    rep stosd
    pop ax
    add ax,1000h
    cmp ax,0a000h
    jb .next
    push cs
    pop ds
    mov dx,hard
    mov bx,dev
    db 0c4h,0c4h,50h,32h
    mov [dta+2],cs
    mov ax,dta
    mov dx,pdb
    mov cx,err
    mov word [wow+8],netcds
    mov [wow+10],cs
    mov si,wow
    db 0c4h,0c4h,50h,1bh
    xor ax,ax
    mov ds,ax
    mov es,ax
    mov bx,0
.clear:
    cmp word [bx+2],0e000h
    jae .skip
    mov word [bx],empty
    mov [bx+2],cs
.skip:
    add bx,4
    cmp bx,400h
    jb .clear
    mov word [413h],640
    mov byte [475h],1
    mov di,400h
    mov cx,8
    xor ax,ax
    rep stosw
    mov word [410h],0020h
    mov word [450h],0
    ; Keep the SoftPC BIOS clock and midnight flag across DOS takeover.
    mov word [472h],0
    ; The AT reset path consults the warm vector before rebuilding the IVT.
    mov word [467h],reboot
    mov [469h],cs
    mov al,0fh
    out 70h,al
    mov al,0ah
    out 71h,al
    mov dword [41ah],001e001eh
    mov dword [480h],003e001eh
%macro vector 2
    mov word [%1*4],%2
    mov [%1*4+2],cs
%endmacro
    ; Restore BIOS4 entry points after retiring the DOS RAM vectors.
    ; Data vectors must never point to the fallback IRET. Mode 03h
    ; selects the VGA 8x16 font. The virtual disk owns its geometry.
    mov dword [1dh*4],0f000f0a4h
    mov dword [1eh*4],0f000efc7h
    mov dword [1fh*4],0c0003560h
    mov dword [43h*4],0c0003990h
    vector 41h,fixed_disk
    mov dword [46h*4],0
    mov dword [70h*4],0f0004b1bh
    mov dword [08h*4],0f000fea5h
    mov dword [0eh*4],0f000ef57h
    mov dword [40h*4],0f000ec49h
    mov dword [11h*4],0f000f84dh
    mov dword [12h*4],0f000f841h
    mov dword [1ah*4],0f000fe6eh
    vector 28h,empty
    vector 2ah,empty

    vector 0dh,irq5
    vector 76h,irq14
    vector 13h,disk
    vector 18h,abort
    vector 19h,reboot
    vector 14h,decline
    vector 17h,decline
    vector 15h,system
    vector 10h,video
    mov dword [71h*4],0f000ee00h
    vector 9,keyboard_irq
    vector 16h,kbd
    push cs
    pop ds
    mov si,kio_table
    db 0c4h,0c4h,5fh             ; kb_setup_vectors reads CS:SI and DS
    push es
    pop ds
    mov ax,0f00h
    db 0c4h,0c4h,10h
    mov bx,7c00h
    mov ax,201h
    mov cx,1
    mov dx,0180h
    int 13h
    jc abort
    mov bx,500h
    mov ax,201h
    mov dx,[cs:root_lba]
    call boot_read
    jc abort
    mov bx,700h
    mov ax,204h
    mov dx,[cs:data_lba]
    call boot_read
    jc abort
    xor ax,ax
    mov ss,ax
    cmp word [700h],'MZ'
    je .packed
    mov sp,7c00h
    mov bx,[cs:data_lba]
    cmp word [ss:7c13h],0
    je .lba
    sub bx,[ss:7c1ch]
.lba:
    mov cx,0f800h
    mov dx,80h
    lds si,[78h]
    sti
    jmp 70h:0
; The combined 7/8 loader expects a saved INT 1Eh pointer, a writable
; diskette parameter table and the absolute data LBA below the BPB.
.packed:
    mov sp,7bfch
    lds si,[78h]
    push ds
    push si
    push ss
    push word 78h
    mov di,522h
    mov cx,11
    cld
    rep movsb
    mov ds,ax
    mov word [78h],522h
    mov [7ah],ax
    mov byte [52bh],15
    mov byte [526h],63
    mov bp,7c00h
    movzx edx,word [cs:data_lba]
    mov [bp-4],edx
    mov di,2
    mov dx,80h
; Let the ROM service its first IRQ0 on the boot stack before the
; packed loader starts relocating the kernel and replacing its stack.
    push eax
    mov eax,[46ch]
.firstirq:
    sti
    hlt
    cli
    cmp eax,[46ch]
    je .firstirq
    pop eax
    sti
    jmp 70h:200h
; AT fixed disk parameters, drive 80h only.
fixed_disk dw 0
    db 32
    dw 0,0ffffh
    db 0,8,0,0,0
    dw 0
    db 63,0
capacity dd 0
root_lba dw 0
data_lba dw 0
boot_read:
    push ax
    mov ax,dx
    mov cl,63
    div cl
    mov dh,al
    mov cl,ah
    inc cl
    xor ch,ch
    mov dl,80h
    pop ax
    int 13h
    ret
; Packaged NTIO.SYS InstSpcKbd offsets. Rebind the original keyboard
; tables, equipment data and recursive CPU callers before enabling IRQs.
spckbd_size equ 0542h
spckbd_irq1 equ 040ah
spckbd_int16 equ 09c4h
kio_table:
    dw spckbd+02abh,spckbd+02b3h,spckbd+02bbh,spckbd+02f5h
    dw spckbd+0313h,spckbd+036bh,spckbd+03c3h,empty
    dw spckbd+03ech,spckbd+03f1h,idle_irq,system,idle_data,alarm_irq
    dw spckbd+03e7h,video_call,video,screen,spckbd,screen+1
    dw spckbd+019ah,spckbd+0490h,spckbd+04a7h,spckbd+0180h
    dw spckbd+0190h,timer_irq,disk,spckbd+0405h
    dw 0a4h,0b000h,screen+2,screen+4
idle_data dd 0,0,50
screen db 0,0,0,0,0
timer_irq:
    jmp 0f000h:0fea5h
idle_irq:
    sti                     ; SpcKbd cpu_nop_code, no dependency on IRQ0
    times 3 nop
    db 0c4h,0c4h,0feh
alarm_irq:
    sti
    int 4ah
    db 0c4h,0c4h,0feh
video_call:
    int 10h
    db 0c4h,0c4h,0feh

; BIOS4 does not clear AH. NTVDM interprets nonzero AH as a KEYB16
; request. Leave scan translation, INT 15h notifications and EOI to it.
keyboard_irq:
    push ax
    xor ax,ax
    db 0c4h,0c4h,09h
    pop ax
    iret
    dw 0                    ; keyboard_int with TF re-enters at post-BOP + 4
    in al,60h
    db 0c4h,0c4h,0feh

; NTVDM BOP 16h only handles idle and lights. Consume the original
; keyboard_int queue with real interrupt flags, independent of NTDOS.
kbd:
    push ds
    push bx
    push word 40h
    pop ds
    cmp ah,5
    je .store
    mov bl,ah
    and bl,0efh
    cmp bl,2
    je .flags
    ja .ret
    push cx
    mov ch,ah
    mov cl,bl
.read:
    cli
    mov bx,[1ah]
    cmp bx,[1ch]
    jne .translate
    test cl,cl
    jnz .peek
    sti
    hlt
    nop
    nop
    jmp .read
.translate:
    mov ax,[bx]
    call .next
    test ch,10h
    jnz .extended
    cmp ah,0e0h
    jne .standard
    mov ah,1ch
    cmp al,13
    je .ready
    cmp al,10
    je .ready
    mov ah,35h
    jmp .ready
.standard:
    cmp ah,84h
    ja .skip
    test ah,ah
    jz .ready
    cmp al,0f0h
    je .skip
    cmp al,0e0h
    jne .ready
    jmp .zero
.extended:
    test ah,ah
    jz .ready
    cmp al,0f0h
    jne .ready
.zero:
    xor al,al
.ready:
    test cl,cl
    jnz .peek
    mov [1ah],bx
    pop cx
    jmp .ret
.skip:
    mov [1ah],bx
    jmp .read
.peek:
    cmp bx,[1ah]
    pop cx
    pop bx
    pop ds
    sti
    retf 2
.flags:
    mov al,[17h]
    and ah,10h
    jz .ret
    mov ah,[18h]
    and ah,73h
    test byte [18h],4
    jz .right
    or ah,80h
.right:
    mov bl,[96h]
    and bl,0ch
    or ah,bl
    jmp .ret
.store:
    mov bx,[1ch]
    call .next
    mov al,1
    cmp bx,[1ah]
    je .ret
    xchg bx,[1ch]
    mov [bx],cx
    dec al
.ret:
    pop bx
    pop ds
    iret
.next:
    add bx,2
    cmp bx,[82h]
    jne .ok
    mov bx,[80h]
.ok:
    ret
; VPICD must see the guest EOI even before a device driver takes over.
irq5:
    push ax
    mov al,20h
    out 20h,al
    pop ax
    iret
irq14:
    ; BIOS4 hd_int acknowledges both PICs and changes AX for INT 15h.
    push ax
    pushf
    call 0f000h:033b7h
    pop ax
    iret
empty:
    iret
system:
    ; DOS Setup notifies Ctrl+Alt+Del before jumping to the ROM reset vector.
    cmp ax,4f53h
    jne .apm
    push ds
    push word 40h
    pop ds
    cmp byte [17h],0ch
    pop ds
    je restart
.apm:
    cmp ax,5307h
    je power
    ; HIMEM must see NTVDM's XMS allocation, not total CMOS memory.
    cmp ah,88h
    jne .rom
    db 0c4h,0c4h,52h,5
    clc
    retf 2
.rom:
    jmp 0f000h:0f859h
decline:
    mov ah,86h
    stc
    retf 2
disk:
; A silent AUTOEXEC may never call INT 10h before the first EXEC.
    call arm50
    ; Match BIOS1 disk_io. BIOS4 owns the diskette status and carry.
    cmp dl,80h
    jae .hard
    cmp ah,8
    jne .floppy
    int 40h
    jc .return
    test dl,dl
    jnz .return
    mov cl,18                  ; DOS 6.22 needs a track size even with zero drives
.return:
    retf 2
.floppy:
    int 40h
    retf 2
.hard:
    jne .err
    cmp ah,8
    je .geom
    cmp ah,15h
    je .size
    test ah,ah
    jz .ok
    cmp ah,2
    je .rw
    cmp ah,3
    jne .err
.rw:
    mov [cs:saved_stack],sp
    mov [cs:saved_stack+2],ss
    push cs
    pop ss
    mov sp,3f00h
; VDD pointers only translate one address. Let the guest fault, dirty and
; cross pages normally. One aligned page fits inside the resident 16 KiB.
    pushad
    push ds
    push es
    pushf
    mov word [cs:req],13h
    mov [cs:req+2],ax
    mov [cs:req+6],cx
    mov [cs:req+8],dx
    mov word [cs:req+10],0
    mov [cs:req+12],cs
    mov bp,es
    mov ax,cs
    shl ax,4
    neg ax
    and ax,0fffh
    add ax,1000h
    cmp ax,last
    jae .aligned
    add ax,1000h
.aligned:
    mov [cs:req+4],ax
    movzx dx,byte [cs:req+2]
    movzx eax,dx
    shl eax,9
    movzx ecx,bx
    add eax,ecx
    mov word [cs:req+14],1
    cmp eax,10000h
    ja .done
    cld
.batch:
    mov cx,8
    cmp dx,cx
    jae .copy
    mov cx,dx
.copy:
    push cx
    shl cx,7
    cmp byte [cs:req+3],3
    jne .read
    mov ds,bp
    mov si,bx
    push cs
    pop es
    mov di,[cs:req+4]
    rep movsd
    call send
    jmp .advance
.read:
    call send
    cmp word [cs:req+14],0
    jne .advance
    mov es,bp
    mov di,bx
    mov si,[req+4]
    rep movsd
.advance:
    pop cx
    cmp word [cs:req+14],0
    jne .done
    add [cs:req+10],cx
    sub dx,cx
    add bx,1000h
    test dx,dx
    jnz .batch
.done:
    popf
    pop es
    pop ds
    popad
    lss sp,[cs:saved_stack]
    cmp word [cs:req+14],0
    jne .err
.ok:
    xor ah,ah
    retf 2

.err:
    mov ah,4
    stc
    retf 2
.geom:
    mov ax,[cs:fixed_disk]
    dec ax
    xchg al,ah
    shl al,6
    or al,63
    mov cx,ax
    mov dx,1f01h
    jmp .ok
.size:
    mov ah,3
    mov cx,[cs:capacity+2]
    mov dx,[cs:capacity]
    clc
    retf 2

; Flush before normal retirement. Boot errors never return success.
power:
    ; APM Set Power State, all devices, off.
    cmp bx,1
    jne decline
    cmp cx,3
    jne decline
    xor ax,ax
    jmp flush
reboot:
    ; Only the BIOS warm-start signature distinguishes a requested reboot.
    push word 40h
    pop ds
    cmp word [72h],1234h
    jne abort
restart:
    mov ax,35
flush:
    push ax
    mov word [cs:req],2
    call send
    pop ax
    cmp word [req+14],0
    je retire
abort:
    mov ax,34
retire:
    cli
    push cs
    pop ds
    mov [completion+14],ax
    mov ax,[handle]
    db 0c4h,0c4h,58h,1 ; Release VDD and directory before completing the task.
    mov dx,completion
    db 0c4h,0c4h,54h,1 ; CMDSVC GETNEXTCMD exits the dedicated worker.
    db 0c4h,0c4h,54h,0 ; Never resume the discarded shell.
; CMDINFO (cmdsvc.h), no redirected streams, CurDrive C, ReturnCode at +14.
completion dw 0,0,2
    times 15 dw 0
hard times 128 db 0
dev dd -1
times 32 db 0
dta dw buf,0
pdb dw 0
err times 64 db 0
netcds times 71 db 0
wow times 32 db 0
    dw dummy,0
dummy dd -1
    dw 0
buf times 128 db 0
; Observe DOS initialization only. Re-entry uses video_call above.
video:
    call arm50
    jmp 0c000h:0898h
%include "drives.inc"
saved_stack dd 0
a20_state db 0
%include "init.inc"
spckbd:
last equ spckbd+spckbd_size
%if last-$$ > 1a00h
%error UMB
%endif
