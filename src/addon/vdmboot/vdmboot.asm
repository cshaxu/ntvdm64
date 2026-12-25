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
    mov eax,[req+10]
    mov [root_lba],eax
    mov ax,3
    int 10h
    mov ax,[res]
    mov es,ax
    mov si,100h
    mov di,si
    mov cx,last-100h
    cld
    rep movsb
    mov si,100h
    mov di,si
    mov cx,last-100h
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
    mov ax,[handle]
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
    cmp bx,1fh*4
    je .skip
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
    mov dword [46ch],0
    mov byte [470h],0
    mov word [472h],0
    mov dword [41ah],001e001eh
    mov dword [480h],003e001eh
%macro vector 2
    mov word [%1*4],%2
    mov [%1*4+2],cs
%endmacro
    vector 11h,equip
    vector 8,tick
    vector 9,irq9
    vector 28h,empty
    vector 2ah,empty

    vector 13h,disk
    vector 18h,abort
    vector 19h,reboot
    vector 12h,mem
    vector 1ah,clock
    vector 14h,decline
    vector 17h,decline
    vector 15h,system
    vector 10h,video
    mov dword [71h*4],0f000ee00h
    vector 16h,kbd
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
; Let the new BIOS service its first IRQ0 on the boot stack before the
; packed loader starts relocating the kernel and replacing its stack.
.firstirq:
    cli
    cmp dword [46ch],0
    jne .ready
    sti
    hlt
    jmp .firstirq
.ready:
    sti
    jmp 70h:200h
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
clock:
    cmp ah,4
    jne .time
    mov cx,1992h
    mov dx,0101h
    clc
    retf 2
.time:
    cmp ah,2
    jne .t
    mov cx,1200h
    xor dx,dx
    retf 2
.t:
    test ah,ah
    jnz decline
    push ds
    xor ax,ax
    mov ds,ax
    xchg al,[470h]
    mov dx,[46ch]
    mov cx,[46eh]
    pop ds
    clc
    retf 2
kbd:
.real:
    push ds
    push bx
    push word 40h
    pop ds
    mov bx,[1ah]
    cmp ah,2
    je .flags
    test ah,1
    jnz .test
.wait:
    cli
    mov bx,[1ah]
    cmp bx,[1ch]
    jne .get
    sti
    hlt
    nop
    nop
    jmp .wait
.get:
    mov ax,[bx]
    add bx,2
    cmp bx,3eh
    jb .ok
    mov bx,1eh
.ok:
    mov [1ah],bx
    jmp .ret
.test:
    mov ax,[bx]
    cmp bx,[1ch]
    pop bx
    pop ds
    sti
    retf 2
.flags:
    mov al,[17h]
.ret:
    pop bx
    pop ds
    iret
equip:
    mov ax,20h
    iret
empty:
    iret
mem:
    mov ax,640
    iret
system:
    cmp ax,5307h
    je power
    cmp ah,88h
    jne decline
    db 0c4h,0c4h,52h,5
    clc
    retf 2
decline:
    mov ah,86h
    stc
    retf 2
tick:
    push ax
    mov al,20h
    out 20h,al
    pop ax
    push ds
    push ax
    xor ax,ax
    mov ds,ax
    inc dword [46ch]
    cmp dword [46ch],1800b0h
    jb .ok
    mov dword [46ch],0
    mov byte [470h],1
.ok:
    int 1ch
    pop ax
    pop ds
    iret
disk:
; A silent AUTOEXEC may never call INT 10h before the first EXEC.
    call arm50
    cmp dl,80h
    jne .miss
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
    shl cx,8
    cmp byte [cs:req+3],3
    jne .read
    mov ds,bp
    mov si,bx
    push cs
    pop es
    mov di,[cs:req+4]
    rep movsw
    call send
    jmp .advance
.read:
    call send
    cmp word [cs:req+14],0
    jne .advance
    mov es,bp
    mov di,bx
    mov si,[req+4]
    rep movsw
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

.miss:
.err:
    mov ah,4
    stc
    retf 2
.geom:
    mov dx,[cs:capacity+2]
    mov ax,[cs:capacity]
    mov cx,2016
    div cx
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
; Restore the NTVDM EGA ROM for all services except text teletype.
; NTIO's old AH=0Eh re-entry caller lives in overwritten conventional RAM.
; Use actual BDA mode so later returns to DOS text still work.
video:
    call arm50
    cmp ah,0eh
    jne .rom
    push ds
    push word 0
    pop ds
    cmp byte [449h],4
    pop ds
    jb .tty
.rom:
    jmp 0c000h:0898h
.tty:
    push ds
    push es
    pusha
    push word 0
    pop ds
    push word 0b800h
    pop es
    mov dx,[450h]
    cmp al,13
    je .cr
    cmp al,10
    je .lf
    cmp al,8
    je .bs
    mov bx,ax
    movzx ax,dh
    imul di,ax,160
    movzx ax,dl
    shl ax,1
    add di,ax
    mov bh,7
    mov [es:di],bx
    inc dl
    cmp dl,80
    jb .save
    xor dl,dl
.lf:
    inc dh
    cmp dh,25
    jb .save
    dec dh
    push es
    pop ds
    mov si,160
    xor di,di
    mov cx,1920
    cld
    rep movsw
    mov ax,720h
    mov cx,80
    rep stosw
    push word 0
    pop ds
    jmp .save
.bs:
    test dl,dl
    jz .save
    dec dl
    jmp .save
.cr:
    xor dl,dl
.save:
    mov [450h],dx
    movzx ax,dh
    imul bx,ax,80
    movzx ax,dl
    add bx,ax
    mov dx,3d4h
    mov al,0eh
    mov ah,bh
    out dx,ax
    inc al
    mov ah,bl
    out dx,ax
    popa
    pop es
    pop ds
.out:
    iret
irq9:
    push ds
    pusha
    push word 40h
    pop ds
    in al,60h
    cmp al,2ah
    je .shift
    cmp al,36h
    je .shift
    cmp al,0aah
    je .up
    cmp al,0b6h
    je .up
    cmp al,3bh
    jb .plain
    cmp al,53h
    ja .end
    mov ah,al
    xor al,al
    jmp .insert
.plain:
    cmp al,39h
    ja .end
    movzx bx,al
    mov ah,al
    mov al,[cs:keys+bx]
    test byte [17h],3
    jz .put
    mov al,[cs:shiftkeys+bx]
.put:
    test al,al
    jz .end
.insert:
    mov bx,[1ch]
    mov [bx],ax
    add bx,2
    cmp bx,3eh
    jb .nowrap
    mov bx,1eh
.nowrap:
    cmp bx,[1ah]
    je .end
    mov [1ch],bx
    jmp .end
.shift:
    or byte [17h],1
    jmp .end
.up:
    and byte [17h],0fch
.end:
    mov al,20h
    out 20h,al
    popa
    pop ds
    iret
keys db 0,27,'1234567890-=',8,9,'qwertyuiop[]',13,0,'asdfghjkl;',39,96,0,92,'zxcvbnm,./',0,42,0,32
shiftkeys db 0,27,'!@#$%^&*()_+',8,9,'QWERTYUIOP{}',13,0,'ASDFGHJKL:',34,126,0,124,'ZXCVBNM<>?',0,42,0,32
%include "drives.inc"
saved_stack dd 0
a20_state db 0
%include "init.inc"
last:
%if last-$$ > 1a00h
%error UMB
%endif
