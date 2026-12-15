; Read the released adapters' diagnostics after the desktop workload.
push bp
mov bp,sp
sub sp,64                         ; far pointer, handle, three 20-byte records
pushad
push ds
push es
mov bx,7fe1h
lea si,[bp-64]
call .driver_query
mov bx,7fe2h
lea si,[bp-44]
call .driver_query
mov bx,7fe3h
lea si,[bp-24]
call .driver_query
push cs
push word .driver_path-code
push word 0
api 1,83                          ; _lcreat
cmp ax,-1
je .driver_done
mov [ss:bp-4],ax
push ax
push ss
lea ax,[bp-64]
push ax
push word 60
api 1,86                          ; _lwrite
push word [ss:bp-4]
api 1,81                          ; _lclose
.driver_done:
pop es
pop ds
popad
mov sp,bp
pop bp
jmp .driver_end

.driver_query:
push si
%ifdef W9XCORE
push bx
mov bx,7fe3h
%endif
xor ax,ax
mov es,ax
xor di,di
mov ax,1684h
int 2fh
%ifdef W9XCORE
pop bx
%endif
mov ax,es
or ax,di
jz .driver_missing
mov [ss:bp-4],di
mov [ss:bp-2],es
%ifdef W9XCORE
movzx eax,bx
cmp bx,7fe3h
jne .driver_call
%endif
xor eax,eax                      ; ordinary status query for PDBCMP95
.driver_call:
call far [ss:bp-4]
jmp .driver_store
.driver_missing:
xor eax,eax
xor ebx,ebx
xor ecx,ecx
xor edx,edx
xor edi,edi
.driver_store:
pop si
mov [ss:si],eax
mov [ss:si+4],ebx
mov [ss:si+8],ecx
mov [ss:si+12],edx
mov [ss:si+16],edi
ret

.driver_path: db W31_INSTALL,'\PATCH\W95DRV.BIN',0
.driver_end:
%ifdef W95_LFN_SMOKE
push cs
push word .lfn_command-code
push word 0
api 1,166                         ; WinExec
cmp ax,32
jb fatal
mov bx,lfn_smoke_done-data
call .wait_file
jmp .lfn_end
.lfn_command: db W31_INSTALL,'\PATCH\LFNTEST.EXE /lfn-smoke',0
.lfn_end:
%endif
