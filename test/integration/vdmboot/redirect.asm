; Real mode probe. Always report a failing operation to the local volume.
cpu 386
bits 16
org 100h

    mov ax,2524h
    mov dx,critical
    int 21h
    mov ah,30h
    int 21h
    mov [version],ax
    mov ax,5200h
    int 21h
    mov al,[es:bx+21h]
    mov [drives],al
    les di,[es:bx+16h]
    mov bx,58h
    cmp word [es:di+2*51h],'C:'
    jne .stride
    mov bl,51h
.stride:
    mov [stride],bl
    mov dx,source
    mov ax,3d00h
    int 21h
    jc done
    mov bx,ax
    mov dx,location
    mov ah,3fh
    mov cx,63
    int 21h
    jc done
    mov ah,3eh
    int 21h
    mov al,[location]
    and al,0dfh
    mov [location],al
    sub al,'A'
    mov [letter],al
    mul byte [stride]
    add di,ax
    mov ax,[es:di+43h]
    mov [flags],ax
    push ds
    mov ax,5d06h
    int 21h
    mov [cs:sda],si
    mov [cs:sda+2],ds
    pop ds
    mov ax,6601h
    int 21h
    jc .cp
    mov [cp],bx
.cp:
    mov ax,4300h
    int 2fh
    mov [xms],al
    mov ax,5802h
    int 21h
    jc .umb
    mov [umb],al
.umb:
    push ds
    push word 0
    pop ds
    push word 0ffffh
    pop es
    mov si,500h
    mov di,510h
    mov cx,32
    repe cmpsw
    setne [cs:a20]
    mov eax,[13h*4]
    mov [cs:bios],eax
    mov eax,[21h*4]
    mov [cs:dos],eax
    mov eax,[2fh*4]
    mov [cs:mux],eax
    mov eax,[33h*4]
    mov [cs:mouse],eax
    pop ds
    test eax,eax
    jz .path
    xor ax,ax
    int 33h
    mov [reset],ax
.path:
    push ds
    pop es
    mov byte [step],1
    mov dx,location
    mov ah,3bh
    int 21h
    jc done
    inc byte [step]
    mov dl,[letter]
    inc dl
    mov si,current
    mov ah,47h
    int 21h
    jc done
    inc byte [step]
    mov al,[location]
    mov [file],al
    mov [pattern],al
    mov [folder],al
    mov dx,file
    mov ax,3d10h
    int 21h
    jc done
    mov bx,ax
    inc byte [step]
    mov dx,data
    mov cx,4
    mov ah,3fh
    int 21h
    jc done
    cmp ax,4
    jne done
    push bx
    mov dx,file
    mov ax,3d40h
    int 21h
    pop bx
    jnc done
    mov [conflict],ax
    inc byte [step]
    mov ah,3eh
    int 21h
    jc done
    inc byte [step]
    mov dx,folder
    mov cx,10h
    mov ah,4eh
    int 21h
    jc done
    test byte [80h+21],10h
    jz done
    mov dx,pattern
    xor cx,cx
    mov ah,4eh
    int 21h
    jc done
    inc byte [step]
    mov ah,4fh
    int 21h
    jnc done
    cmp ax,18
    jne done
    inc byte [step]
    mov al,[letter]
    inc al
    mov [fcb],al
    mov dx,fcb
    mov ah,0fh
    int 21h
    test al,al
    jnz done
    inc byte [step]
    mov word [fcb+14],4
    mov ah,14h
    mov dx,fcb
    int 21h
    cmp byte [version],8
    jne .record
    ; DOS 8 explicitly rejects FCB record transfers.
    cmp al,0ffh
    jne done
    mov ax,5900h
    xor bx,bx
    int 21h
    mov [fdata],ax
    jmp .close
.record:
    test al,al
    jnz done
    mov eax,[80h]
    mov [fdata],eax
.close:
    inc byte [step]
    mov dx,fcb
    mov ah,10h
    int 21h
    test al,al
    jnz done
    inc byte [step]
done:
    mov [error],ax
    mov byte [fcb],3
    mov dword [fcb+1],'PROB'
    mov byte [fcb+5],'E'
    mov dx,fcb
    mov ah,0fh
    int 21h
    mov [tail+1463],ax
    mov dx,fcb
    mov ah,14h
    int 21h
    mov [tail+1465],ax
    mov dx,receipt
    mov ah,3ch
    xor cx,cx
    int 21h
    jc fail
    mov bx,ax
    mov dx,step
    mov cx,tail-step
    mov ah,40h
    int 21h
    jc fail
    mov ah,3eh
    int 21h
    jc fail
    mov ah,0dh
    int 21h
    mov ax,5307h
    mov bx,1
    mov cx,3
    int 15h
fail:
    int 18h
critical:
    mov al,3
    iret
source db 'C:\PROBE.TXT',0
receipt db 'C:\REPORT.BIN',0
file db '?:DATA.TXT',0
folder db '?:SUB',0
pattern db '?:*.TXT',0
fcb db 0,'DATA    TXT'
    times 32 db 0
letter db 0
location times 66 db 0
step db 0
error dw 0
version dw 0
drives db 0
stride db 0
flags dw 0
sda dd 0
cp dw 0
xms db 0
umb db 0ffh
a20 db 0
bios dd 0
dos dd 0
mux dd 0
mouse dd 0
reset dw 0
conflict dw 0
data dd 0
fdata dd 0
current times 66 db 0
tail:
