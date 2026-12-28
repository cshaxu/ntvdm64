; Independent ALU reference-data guest. No original guest is modified.
bits 16
org 100h
jmp start

%macro PREPARE 1
    mov eax,[si]
    mov ebx,[si+4]
    mov ecx,[si+8]
%if %1 == 8
    or eax,0xa55ac300
    or ebx,0x5aa53c00
    or ecx,0xa55ac300
%elif %1 == 16
    or eax,0xa55a0000
    or ebx,0x5aa50000
    or ecx,0xa55a0000
%endif
    mov [expected],ecx
    mov [lhs_saved],eax
    mov [rhs_saved],ebx
%endmacro

%macro INSTRUCTION 5
; mnemonic,width,form,unary,incoming CF
%if %5
    stc
%else
    clc
%endif
%if %2 == 8
%if %3 == 1
%if %4
    %1 al
%else
    %1 al,bl
%endif
%elif %3 == 2
%if %4
    %1 byte [scratch]
%else
    %1 byte [scratch],bl
%endif
%else
%if %4
    %1 byte [scratch+1]
%else
    %1 al,byte [scratch]
%endif
%endif
%elif %2 == 16
%if %3 == 1
%if %4
    %1 ax
%else
    %1 ax,bx
%endif
%elif %3 == 2
%if %4
    %1 word [scratch]
%else
    %1 word [scratch],bx
%endif
%else
%if %4
    %1 word [scratch+1]
%else
    %1 ax,word [scratch]
%endif
%endif
%else
%if %3 == 1
%if %4
    %1 eax
%else
    %1 eax,ebx
%endif
%elif %3 == 2
%if %4
    %1 dword [scratch]
%else
    %1 dword [scratch],ebx
%endif
%else
%if %4
    %1 dword [scratch+1]
%else
    %1 eax,dword [scratch]
%endif
%endif
%endif
    pushfd
    pop edx
%endmacro

; Count in EDI between DOS reads. Branch directly to the diagnostic for
; the failing form instead of recording it before every instruction.
%macro CHECK_RESULT 2
    cmp eax,[expected]
    jne %1
    cmp ebx,[rhs_saved]
    jne %1
    xor dx,[si+12]
    and dx,0x08d5
    jnz %2
    inc edi
%endmacro

%macro RUN 7
; phase,filename,width,mnemonic,carry,unary,records
    mov byte [phase],%1
    mov byte [reason],'O'
    mov dx,%2
    mov ax,0x3d00
    int 0x21
    jc failed
    mov [handle],ax
    mov dword [remaining],%7
    mov dword [ordinal],0
%%read:
    mov byte [reason],'R'
    mov bx,[handle]
    mov cx,14336
    mov dx,buffer
    mov ah,0x3f
    int 0x21
    jc failed
    test ax,ax
    jz failed
    mov bp,ax
    xor dx,dx
    mov cx,14
    div cx
    test dx,dx
    jnz failed
    mov si,buffer
    mov edi,[total_ops]
%%record:
    ; CHECK_RESULT verifies EBX and leaves ECX intact. Restore just EAX and
    ; the narrow forms' tag flags. INSTRUCTION seeds CF for every form.
    PREPARE %3
    INSTRUCTION %4,%3,1,%6,%5
    CHECK_RESULT value1,flags1

    mov eax,[lhs_saved]
%if %3 != 32
    test ecx,ecx
%endif
    mov [scratch],eax
    mov byte [scratch-1],0x69
    mov byte [scratch+4],0x96
    INSTRUCTION %4,%3,2,%6,%5
    cmp eax,[lhs_saved]
    jne guard2
    cmp byte [scratch-1],0x69
    jne guard2
    cmp byte [scratch+4],0x96
    jne guard2
    mov eax,[scratch]
    CHECK_RESULT value2,flags2

    mov eax,[lhs_saved]
%if %3 != 32
    test ecx,ecx
%endif
%if %6
    mov [scratch+1],eax
    mov byte [scratch],0x69
    mov byte [scratch+5],0x96
%else
    mov [scratch],ebx
%endif
    INSTRUCTION %4,%3,3,%6,%5
%if %6
    cmp eax,[lhs_saved]
    jne guard3
    cmp byte [scratch],0x69
    jne guard3
    cmp byte [scratch+5],0x96
    jne guard3
    mov eax,[scratch+1]
%else
    mov ecx,[scratch]
    cmp ecx,[rhs_saved]
    jne guard3
%endif
    CHECK_RESULT value3,flags3
    inc dword [total_records]
    inc dword [ordinal]
    add si,14
    sub bp,14
    dec dword [remaining]
    je %%chunk_done
    test bp,bp
    jnz %%record
%%chunk_done:
    mov [total_ops],edi
    mov byte [form],3
    cmp dword [remaining],0
    jne %%read
    mov byte [reason],'E'
    test bp,bp
    jnz failed
    mov bx,[handle]
    mov cx,1
    mov dx,eof_byte
    mov ah,0x3f
    int 0x21
    jc failed
    test ax,ax
    jnz failed
    mov ah,0x3e
    int 0x21
    jc failed
    inc byte [total_phases]
%endmacro

start:
    push cs
    pop ds
    push cs
    pop es
    cld
    mov byte [reason],'A'
    mov ax,scratch
    test ax,3
    jnz failed
    RUN 1,f1,8,add,0,0,65536
    RUN 2,f2,16,add,0,0,1196
    RUN 3,f3,32,add,0,0,1196
    RUN 4,f4,8,adc,0,0,65536
    RUN 5,f5,16,adc,0,0,1196
    RUN 6,f6,32,adc,0,0,1196
    RUN 7,f7,8,adc,1,0,65536
    RUN 8,f8,16,adc,1,0,1196
    RUN 9,f9,32,adc,1,0,1196
    RUN 10,f10,8,and,0,0,65536
    RUN 11,f11,16,and,0,0,1196
    RUN 12,f12,32,and,0,0,1196
    RUN 13,f13,8,cmp,0,0,65536
    RUN 14,f14,16,cmp,0,0,1196
    RUN 15,f15,32,cmp,0,0,1196
    RUN 16,f16,8,dec,0,1,65536
    RUN 17,f17,16,dec,0,1,1196
    RUN 18,f18,32,dec,0,1,1196
    RUN 19,f19,8,dec,1,1,65536
    RUN 20,f20,16,dec,1,1,1196
    RUN 21,f21,32,dec,1,1,1196
    RUN 22,f22,8,inc,0,1,65536
    RUN 23,f23,16,inc,0,1,1196
    RUN 24,f24,32,inc,0,1,1196
    RUN 25,f25,8,inc,1,1,65536
    RUN 26,f26,16,inc,1,1,1196
    RUN 27,f27,32,inc,1,1,1196
    RUN 28,f28,8,neg,0,1,65536
    RUN 29,f29,16,neg,0,1,1196
    RUN 30,f30,32,neg,0,1,1196
    RUN 31,f31,8,or,0,0,65536
    RUN 32,f32,16,or,0,0,1196
    RUN 33,f33,32,or,0,0,1196
    RUN 34,f34,8,sbb,0,0,65536
    RUN 35,f35,16,sbb,0,0,1196
    RUN 36,f36,32,sbb,0,0,1196
    RUN 37,f37,8,sbb,1,0,65536
    RUN 38,f38,16,sbb,1,0,1196
    RUN 39,f39,32,sbb,1,0,1196
    RUN 40,f40,8,sub,0,0,65536
    RUN 41,f41,16,sub,0,0,1196
    RUN 42,f42,32,sub,0,0,1196
    RUN 43,f43,8,test,0,0,65536
    RUN 44,f44,16,test,0,0,1196
    RUN 45,f45,32,test,0,0,1196
    RUN 46,f46,8,xor,0,0,65536
    RUN 47,f47,16,xor,0,0,1196
    RUN 48,f48,32,xor,0,0,1196
    mov byte [reason],'C'
    cmp dword [total_records],1086848
    jne failed
    cmp dword [total_ops],3260544
    jne failed
    cmp byte [total_phases],48
    jne failed
    mov dx,success
    call print
    mov ax,0x4c00
    int 0x21

%macro REPORT 2
    mov byte [form],%1
    mov byte [reason],%2
    jmp failed
%endmacro
value1: REPORT 1,'V'
value2: REPORT 2,'V'
value3: REPORT 3,'V'
flags1: REPORT 1,'F'
flags2: REPORT 2,'F'
flags3: REPORT 3,'F'
guard2: REPORT 2,'G'
guard3: REPORT 3,'G'

print:
    mov ah,9
    int 0x21
    ret
hex:
    push ax
    mov dl,al
    shr dl,4
    call digit
    pop ax
    mov dl,al
    and dl,15
    call digit
    ret
digit:
    add dl,'0'
    cmp dl,'9'
    jbe .decimal
    add dl,7
.decimal:
    mov ah,2
    int 0x21
    ret
failed:
    cld
    mov dx,failure
    call print
    mov al,[phase]
    call hex
    mov dx,form_label
    call print
    mov al,[form]
    call hex
    mov dx,ordinal_label
    call print
    mov al,[ordinal+1]
    call hex
    mov al,[ordinal]
    call hex
    mov dx,reason_label
    call print
    mov dl,[reason]
    mov ah,2
    int 0x21
    mov ax,0x4c01
    int 0x21

handle dw 0
phase db 0
form db 0
reason db 0
total_phases db 0
eof_byte db 0
remaining dd 0
ordinal dd 0
total_records dd 0
total_ops dd 0
expected dd 0
lhs_saved dd 0
rhs_saved dd 0
guard db 0
align 4,db 0
scratch times 6 db 0
success db 'CCPU ALU PASS phases=48 records=1086848 instructions=3260544',13,10,'$'
failure db 'CCPU ALU FAIL phase=$'
form_label db ' form=$'
ordinal_label db ' index=$'
reason_label db ' reason=$'
f1 db 'ADD8.BIN',0
f2 db 'ADD16.BIN',0
f3 db 'ADD32.BIN',0
f4 db 'ADC0_8.BIN',0
f5 db 'ADC0_16.BIN',0
f6 db 'ADC0_32.BIN',0
f7 db 'ADC1_8.BIN',0
f8 db 'ADC1_16.BIN',0
f9 db 'ADC1_32.BIN',0
f10 db 'AND8.BIN',0
f11 db 'AND16.BIN',0
f12 db 'AND32.BIN',0
f13 db 'CMP8.BIN',0
f14 db 'CMP16.BIN',0
f15 db 'CMP32.BIN',0
f16 db 'DEC0_8.BIN',0
f17 db 'DEC0_16.BIN',0
f18 db 'DEC0_32.BIN',0
f19 db 'DEC1_8.BIN',0
f20 db 'DEC1_16.BIN',0
f21 db 'DEC1_32.BIN',0
f22 db 'INC0_8.BIN',0
f23 db 'INC0_16.BIN',0
f24 db 'INC0_32.BIN',0
f25 db 'INC1_8.BIN',0
f26 db 'INC1_16.BIN',0
f27 db 'INC1_32.BIN',0
f28 db 'NEG8.BIN',0
f29 db 'NEG16.BIN',0
f30 db 'NEG32.BIN',0
f31 db 'OR8.BIN',0
f32 db 'OR16.BIN',0
f33 db 'OR32.BIN',0
f34 db 'SBB0_8.BIN',0
f35 db 'SBB0_16.BIN',0
f36 db 'SBB0_32.BIN',0
f37 db 'SBB1_8.BIN',0
f38 db 'SBB1_16.BIN',0
f39 db 'SBB1_32.BIN',0
f40 db 'SUB8.BIN',0
f41 db 'SUB16.BIN',0
f42 db 'SUB32.BIN',0
f43 db 'TEST8.BIN',0
f44 db 'TEST16.BIN',0
f45 db 'TEST32.BIN',0
f46 db 'XOR8.BIN',0
f47 db 'XOR16.BIN',0
f48 db 'XOR32.BIN',0
buffer: times 14336 db 0
