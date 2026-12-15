multiplex:
 jmp jft_multiplex
multiplex_services:
 cmp ax,0e7a3h
 jne .not_ios_query
 cmp bx,4956h
 jne .not_ios_query
 mov ax,4956h
 push cs
 pop es
 mov di,ios_stats
 mov dx,lpt_header
 mov bx,com_header
 iret
.not_ios_query:
 cmp ax,0e79ah
 jne .not_disk_query
 push cs
 pop es
 xor ax,ax
 iret
.not_disk_query:
 cmp ax,0e79bh
 jne .not_tsr_query
 push cs
 pop es
 mov bx,d_tsr_table
 mov ds,[cs:d_dos_segment]
 xor ax,ax
 iret
.not_tsr_query:
 cmp ax,0e799h
 jne .ordinary
 cmp bx,095abh
 jne .ordinary
 push cs
 pop es
 mov di,d_tsr_table
 xor ax,ax
 iret
.ordinary:
 cmp ah,13h
 je d_swap
 cmp ax,1690h
 je .ensure
 cmp ax,0e797h
 jne .dispatch
 cmp bx,095abh
 jne .dispatch
.ensure:
 pushf
 pushad
 push ds
 push es
 push fs
 push cs
 pop ds
 cld
 cmp byte [rmd_ready],0
 jne .ready
 call collect_rmd
.ready:
 pop fs
 pop es
 pop ds
 popad
 popf
 cmp byte [cs:rmd_ready],0
 jne .dispatch
 mov ax,1
 push bp
 mov bp,sp
 or word [ss:bp+6],1
 pop bp
 iret
.dispatch:
 jmp k_int2f
