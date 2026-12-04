; Executed by the real enhanced-mode Win16 task, after Program Manager exists.
push ds
push word mapped_marker-data
push word 0
api 1,85                         ; _lopen
cmp ax,-1
je fatal
mov [mapped_file-data],ax
push ax
push ds
push word mapped_buffer-data
push word 6
api 1,82                         ; _lread
cmp ax,6
jne fatal
push word [mapped_file-data]
api 1,81                         ; _lclose
cmp word [mapped_buffer-data],'MA'
jne fatal
cmp word [mapped_buffer+2-data],'PP'
jne fatal
cmp word [mapped_buffer+4-data],'ED'
jne fatal
push ds
push word hidden_host_file-data
push word 0
api 1,85
cmp ax,-1
jne fatal
push ds
push word mapped_result-data
push word 0
api 1,83                         ; _lcreat
cmp ax,-1
je fatal
mov [mapped_file-data],ax
push ax
push ds
push word mapped_record-data
push word mapped_record_end-mapped_record
api 1,86                         ; _lwrite
cmp ax,mapped_record_end-mapped_record
jne fatal
push word [mapped_file-data]
api 1,81
