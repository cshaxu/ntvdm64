; Exercise EXEC directly, including kernels whose COMMAND cannot run a batch.
cpu 386
bits 16
org 100h

    mov al,[80h]
    mov [tail_length],al
    ; DOS 7 and 8 can display a graphical splash. Enter standard 80-column
    ; text mode before running text applications in those sessions.
    xor bx,bx
    mov ax,3306h
    int 21h
    cmp bl,7
    jb text
    mov ax,3
    int 10h
text:
    mov sp,stack_top
    mov bx,(stack_top-$$+10fh)/16
    mov ah,4ah
    int 21h
    jc fail
    mov dx,input
    mov ax,3d00h
    int 21h
    jc fail
    mov bx,ax
    mov dx,tails
    mov cx,512
    mov ah,3fh
    int 21h
    jc fail
    cmp ax,512
    jne fail
    mov ah,3eh
    int 21h
    mov [args+4],ds
    mov [args+8],ds
    mov [args+12],ds
    ; Resolve the actual FAT alias of an image whose host name has spaces.
    mov dx,first
    xor cx,cx
    mov ah,4eh
    int 21h
    jc fail
    mov si,80h+30
    mov di,leaf
    mov cx,13
    rep movsb
    mov si,ticks
    mov di,results
    mov dx,first
    call launch
    call status
    ; A real DOS child supersedes the unread result of a native launch.
    mov dx,second
    call launch
    mov dx,child
    call launch
    call status
    mov dx,second
    call launch
    call status
    mov di,si
    mov dx,output
    xor cx,cx
    mov ah,3ch
    int 21h
    jc fail
    mov bx,ax
    mov dx,results
    mov cx,di
    sub cx,dx
    mov ah,40h
    int 21h
    jc fail
    mov ah,3eh
    int 21h
    mov ah,0dh
    int 21h
    cmp byte [tail_length],0
    je poweroff
    mov ax,4c00h
    int 21h
poweroff:
    mov ax,5307h
    mov bx,1
    mov cx,3
    int 15h
fail:
    int 18h

; Sample the BIOS clock without another DOS call or consuming an exit status.
stamp:
    push es
    push word 40h
    pop es
    mov eax,[es:6ch]
    pop es
    ret
launch:
    call stamp
    push eax
    push si
    push di
    push ds
    mov bx,args
    mov ax,4b00h
    int 21h
    pop ds
    pop di
    pop si
    push ds
    pop es
    jc .error
    xor ax,ax
.error:
    stosw
    call stamp
    pop edx
    sub eax,edx
    mov [si],eax
    add si,4
    add word [args+2],128
    ret
status:
    mov ah,4dh
    int 21h
    stosw
    mov ah,4dh
    int 21h
    stosw
    ret

tail_length db 0
input db 'C:\TAILS.BIN',0
output db 'C:\STATUS.BIN',0
first db 'C:\APP\'
leaf db '*.EXE',0
    times 7 db 0
second db 'BIN\P64.EXE',0
child db 'C:\CHILD.COM',0
args dw 0,tails,0,5ch,0,6ch,0
results times 10 dw 0
ticks times 4 dd 0
tails times 512 db 0
times 1024 db 0
stack_top:
