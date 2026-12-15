ioctl:
 mov eax,[esi+12]
 test eax,eax
 jz .ok
 cmp eax,-1
 je .ok
%ifdef LFNCMP95_TEST_GATE
 cmp eax,2
 jne .not_arm
 mov dword [test_armed],1
 jmp .ok
.not_arm:
 cmp eax,3
 jne .not_trace
 cmp dword [esi+28],6740
 jb .bad
 pushad
 mov edx,[esi+32]
 mov edi,[esi+24]
 mov esi,trace
 mov ecx,1685
 rep movsd
 mov dword [edx],6740
 popad
 jmp .ok
.not_trace:
 cmp eax,4
 jne .not_bounds
 cmp dword [esi+20],4
 jne .bad
 cmp dword [esi+28],4
 jb .bad
 pushad
 call acquire_request
 jc .bounds_recursive
 push esi
 mov eax,[esi+16]
 mov esi,[eax]
 mov edi,[path_buffer]
 mov ecx,260
 mov dword [client_write],0
 mov dword [client_binary],0
 call copy_path
 pop esi
 mov edi,[esi+24]
 mov [edi],eax
 mov edi,[esi+32]
 mov dword [edi],4
 call release_request
 popad
 jmp .ok
.bounds_recursive:
 popad
 jmp .bad
.not_bounds:
%endif
 cmp eax,1
 jne .bad
 cmp dword [esi+28],40
 jb .bad
 pushad
 mov edx,[esi+32]
 mov edi,[esi+24]
 mov esi,stats
 mov ecx,10
 cld
 rep movsd
 mov dword [edx],40
 popad
.ok:
 xor eax,eax
 clc
 ret
.bad:
 mov eax,87
 clc
 ret
