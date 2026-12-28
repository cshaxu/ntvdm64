%defstr PDB_ROOT %!NTVDM_TEMP
push bp
mov bp,sp
sub sp,4
push cs
push word .pdb_a-code
push word 1
api 1,166
mov [ss:bp-2],ax
push cs
push word .pdb_b-code
push word 1
api 1,166
mov [ss:bp-4],ax
push cs
push word .pdb_launch-code
push word 0
api 1,83
cmp ax,-1
je .pdb_poll
push ax
push ax
push ss
lea ax,[bp-4]
push ax
push word 4
api 1,86
api 1,81
.pdb_poll:
cmp word [ss:bp-2],32
jb .pdb_finish
cmp word [ss:bp-4],32
jb .pdb_finish
.pdb_wait_a:
api 1,29
push cs
push word .pdb_a_end-code
push word 0
api 1,85
cmp ax,-1
je .pdb_wait_a
push ax
api 1,81
.pdb_wait_b:
api 1,29
push cs
push word .pdb_b_end-code
push word 0
api 1,85
cmp ax,-1
je .pdb_wait_b
push ax
api 1,81
.pdb_finish:
mov sp,bp
pop bp
jmp .pdb_after
.pdb_a: db PDB_ROOT,'\p95\PATCH\PDBA.COM',0
.pdb_b: db PDB_ROOT,'\p95\PATCH\PDBB.COM',0
.pdb_a_end: db PDB_ROOT,'\p95\PATCH\A.END',0
.pdb_b_end: db PDB_ROOT,'\p95\PATCH\B.END',0
.pdb_launch: db PDB_ROOT,'\p95\PATCH\PDBEXEC.BIN',0
.pdb_after:
; Read-only TSROBS diagnostics, authored witness.
push bp
mov bp,sp
sub sp,28
push ds
push es
push esi
xor ax,ax
mov es,ax
xor di,di
mov ax,1684h
mov bx,7fe3h
int 2fh
mov ax,es
or ax,di
jz .tsr_missing
mov [ss:bp-4],di
mov [ss:bp-2],es
mov eax,0
call far [ss:bp-4]
mov [ss:bp-24],eax
mov [ss:bp-20],ebx
mov [ss:bp-16],ecx
mov [ss:bp-12],edx
mov [ss:bp-8],esi
jmp .tsr_write
.tsr_missing:
mov dword [ss:bp-24],0
mov dword [ss:bp-20],0
mov dword [ss:bp-16],0
mov dword [ss:bp-12],0
mov dword [ss:bp-8],0
.tsr_write:
push cs
push word .tsr_path-code
push word 0
api 1,83
cmp ax,-1
je .tsr_done
mov [ss:bp-26],ax
push ax
push ss
lea ax,[bp-24]
push ax
push word 20
api 1,86
push word [ss:bp-26]
api 1,81
.tsr_done:
pop esi
pop es
pop ds
mov sp,bp
pop bp
jmp .tsr_end
.tsr_path: db PDB_ROOT,'\p95\PATCH\PDBCACHE.BIN',0
.tsr_end:

; Read-only TSROBS diagnostics, authored witness.
push bp
mov bp,sp
sub sp,28
push ds
push es
push esi
xor ax,ax
mov es,ax
xor di,di
mov ax,1684h
mov bx,7fe3h
int 2fh
mov ax,es
or ax,di
jz .ops_missing
mov [ss:bp-4],di
mov [ss:bp-2],es
mov eax,1
call far [ss:bp-4]
mov [ss:bp-24],eax
mov [ss:bp-20],ebx
mov [ss:bp-16],ecx
mov [ss:bp-12],edx
mov [ss:bp-8],esi
jmp .ops_write
.ops_missing:
mov dword [ss:bp-24],0
mov dword [ss:bp-20],0
mov dword [ss:bp-16],0
mov dword [ss:bp-12],0
mov dword [ss:bp-8],0
.ops_write:
push cs
push word .ops_path-code
push word 0
api 1,83
cmp ax,-1
je .ops_done
mov [ss:bp-26],ax
push ax
push ss
lea ax,[bp-24]
push ax
push word 20
api 1,86
push word [ss:bp-26]
api 1,81
.ops_done:
pop esi
pop es
pop ds
mov sp,bp
pop bp
jmp .ops_end
.ops_path: db PDB_ROOT,'\p95\PATCH\PDBOPS.BIN',0
.ops_end:
