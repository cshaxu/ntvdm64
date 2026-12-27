bits 16
org 100h
; Exercise actual guest execution across page boundaries, both address sizes.
mov ax,13h
int 10h
%ifdef PROTECTED
mov sp,0x3ff0
mov bx,400h
mov ah,4ah
int 21h
jc fail
mov ax,1687h
int 2fh
test ax,ax
jnz fail
mov [entry],di
mov [entry+2],es
test si,si
jz launch
mov bx,si
mov ah,48h
int 21h
jc fail
mov es,ax
launch:
xor ax,ax
call far [entry]
jc fail
mov ax,2
mov bx,0a000h
int 31h
jc fail
%else
mov ax,0a000h
%endif
mov es,ax
cld
%macro exercise 2
mov bp, %1+100*%2
mov esi,data
mov edi,4094
mov ecx,%1
mov byte [es:di-1],0e1h
mov byte [es:di+%1],0e2h
%%next:
%if %2
a32 lodsd
a32 stosb
a32 loop %%next
%else
lodsd
stosb
loop %%next
%endif
cmp ecx,0
jne %%error
cmp edi,4094+%1
jne %%error
cmp esi,data+4*%1
jne %%error
cmp eax,12340000h+%1
jne %%error
cmp byte [es:4093],0e1h
jne %%error
cmp byte [es:di],0e2h
jne %%error
mov cx,%1
%%verify:
dec di
cmp [es:di],cl
jne %%error
loop %%verify
jmp %%exit
%%error: mov bx,bp
jmp done
%%exit:
%endmacro
%assign width 0
%rep 2
%assign n 0
%rep 17
exercise (1+n*8),width
%assign n n+1
%endrep
%assign width width+1
%endrep
mov bx,42
jmp done
fail:
mov bx,73
done:
push bx
mov ax,3
int 10h
pop ax
mov ah,4ch
int 21h
entry dd 0
align 16
data:
%assign i 1
%rep 129
dd 12340000h+i
%assign i i+1
%endrep
