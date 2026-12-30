; Decode the FAT16 BPB of the volume under test.
; Returns absolute root LBA in AX, data LBA in BX, and sectors/cluster in CX.
%macro multivol_geometry 2
    cmp word [%1+11],512
    jne %2
    movzx cx,byte [%1+13]
    jcxz %%invalid
    cmp word [%1+30],0
    jne %2
    movzx ax,byte [%1+16]
    mul word [%1+22]
    test dx,dx
    jnz %2
    add ax,[%1+14]
    jc %2
    add ax,[%1+28]
    jc %2
    mov bx,[%1+17]
    add bx,15
    jc %2
    shr bx,4
    add bx,ax
    jc %2
    jmp %%done
%%invalid:
    jmp %2
%%done:
%endmacro
