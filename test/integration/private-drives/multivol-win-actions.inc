push word 0
push word 512
api 1,184                        ; GlobalDosAlloc
or ax,ax
jz fatal
mov [mv_selector-data],ax
mov [mv_segment-data],dx
.mv_loop:
mov al,[mv_letter-data]
add al,'A'
mov [mv_marker-data],al
push ds
push word mv_marker-data
push word 0
api 1,85
cmp ax,-1
je fatal
mov [mv_file-data],ax
push ax
push ds
push word mv_byte-data
push word 1
api 1,82
cmp ax,1
jne fatal
push word [mv_file-data]
api 1,81
mov al,[mv_letter-data]
add al,'A'
cmp [mv_byte-data],al
jne fatal
; Read the VBR through the protected-mode caller's real-mode simulation API.
mov word [mv_regs+28-data],0201h
mov word [mv_regs+24-data],1
mov byte [mv_regs+20-data],80h
mov al,[mv_disk-data]
mov [mv_regs+20-data],al
mov byte [mv_regs+21-data],1
call mv_int13
mov es,[mv_selector-data]
mov al,[mv_disk-data]
cmp [es:36],al
jne fatal
mov al,[mv_letter-data]
cmp [es:39],al
jne fatal
; Read MARKER.TXT through the virtual FAT directory and data sector too.
multivol_geometry es:0, fatal
mov [mv_lba-data],ax
mov [mv_data_lba-data],bx
mov [mv_sectors_per_cluster-data],cx
.mv_root:
call mv_read_lba
mov es,[mv_selector-data]
xor si,si
.mv_entry:
cmp byte [es:si],0
je fatal
xor bx,bx
.mv_name:
mov al,[mv_short-data+bx]
cmp [es:si+bx],al
jne .mv_next
inc bx
cmp bx,11
jb .mv_name
mov ax,[es:si+26]
sub ax,2
mul word [mv_sectors_per_cluster-data]
test dx,dx
jnz fatal
add ax,[mv_data_lba-data]
jc fatal
mov [mv_lba-data],ax
call mv_read_lba
mov es,[mv_selector-data]
mov al,[mv_byte-data]
cmp [es:0],al
jne fatal
; Reload the VBR before changing its OEM byte.
mov word [mv_lba-data],63
call mv_read_lba
mov es,[mv_selector-data]
mov al,[mv_letter-data]
jmp .mv_write
.mv_next:
add si,32
cmp si,512
jb .mv_entry
inc word [mv_lba-data]
mov ax,[mv_data_lba-data]
cmp [mv_lba-data],ax
jb .mv_root
jmp fatal
.mv_write:
; A distinct PM write must be visible in this volume's private boot state.
add al,'a'
sub al,2
mov [es:3],al
mov word [mv_regs+28-data],0301h
call mv_int13
mov es,[mv_selector-data]
mov byte [es:3],0
mov word [mv_regs+28-data],0201h
call mv_int13
mov es,[mv_selector-data]
mov al,[mv_letter-data]
add al,'a'
sub al,2
cmp [es:3],al
jne fatal
inc byte [mv_letter-data]
inc byte [mv_disk-data]
cmp byte [mv_letter-data],4
jb .mv_loop
push word [mv_selector-data]
api 1,185                        ; GlobalDosFree
; Progman can appear before Explorer starts the registered input indicator.
; Yield until its window exists. The desktop observer owns the deadline.
.mv_indicator:
push ds
push word mv_indicator-data
push word 0
push word 0
api 2,50                         ; FindWindow
test ax,ax
%ifdef MV_WAIT_INDICATOR
jnz .mv_sync
api 1,29                         ; Yield
jmp .mv_indicator
%else
jz .mv_report
%endif
.mv_sync:
push ax
push word 0
push word 0
push word 0
push word 0
api 2,111                        ; SendMessage(WM_NULL)
mov byte [mv_synced-data],'1'
.mv_report:
push ds
push word mv_result-data
push word 0
api 1,83
cmp ax,-1
je fatal
mov [mv_file-data],ax
push ax
push ds
push word mv_record-data
push word mv_record_end-mv_record
api 1,86
cmp ax,mv_record_end-mv_record
jne fatal
push word [mv_file-data]
api 1,81
; Continue to the shared ExitWindows call.
jmp mv_done
mv_read_lba:
mov ax,[mv_lba-data]
xor dx,dx
mov cx,63
div cx
mov cl,dl
inc cl
xor dx,dx
mov bx,16
div bx
mov dh,dl
mov dl,[mv_disk-data]
mov ch,al
mov [mv_regs+24-data],cx
mov [mv_regs+20-data],dx
mov word [mv_regs+28-data],0201h
; fall through to the shared DPMI boundary
mv_int13:
push ds
pop es
mov ax,[mv_segment-data]
mov [mv_regs+34-data],ax
mov word [mv_regs+32-data],0
mov word [mv_regs+46-data],0
mov word [mv_regs+48-data],0
mov di,mv_regs-data
mov ax,0300h
mov bx,0013h
xor cx,cx
int 31h
jc fatal
test word [mv_regs+32-data],1
jnz fatal
ret
mv_done:
