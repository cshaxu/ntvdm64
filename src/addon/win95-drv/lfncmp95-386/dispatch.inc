exec_pm:
 jmp short .body
 jmp [previous_pm]
.body:
%ifdef LFNCMP95_TEST_GATE
 cmp dword [test_armed],0
 je .chain
%endif
 cmp eax,21h
 jne .chain
 cmp byte [ebp+1dh],40h
 je write_source_pages
 cmp word [ebp+1ch],6900h
 je media_query
 cmp word [ebp+1ch],7303h
 je .selected
 call select_lfn
 jnc .chain
.selected:
 clc                         ; Selection CF is private. DOS status lives in Client_EFlags.
 pushfd
 pushad
 push dword 0
.acquire:
 call acquire_request
 pop eax
 jc .recursive
 mov [is_direct],eax
 mov dword [classic_ax],0
 mov dword [search_created],0
 mov dword [client_binary],0
 mov dword [client_unicode],0
 mov dword [force_oem],0
 inc dword [requests]
%ifdef LFNCMP95_TEST_GATE
 mov eax,[requests]
 dec eax
 and eax,15
 imul eax,384
 add eax,trace
 mov [trace_current],eax
 mov edi,eax
 mov esi,ebp
 mov ecx,20
 cld
 rep movsd
%endif
 vmm_call 1
%ifdef LFNCMP95_TEST_GATE
 mov eax,3c04h
 vmm_call 1ch
 mov edi,[trace_current]
 mov [edi+352],eax
 mov eax,[ebx+4]
 mov [edi+356],eax
%endif
 ; Capture inputs before any nested transition changes the client frame.
 mov esi,[ebp+14h]           ; Most first paths use DS:DX.
 cmp dword [is_direct],2
 jne .modern
 movzx eax,byte [ebp+1dh]
 movzx edx,byte [classic_operations+eax]
 mov [operation],edx
 cmp al,60h
 je .si_path
 cmp al,6ch
 je .si_path
 jmp .first_path
.modern:
 cmp word [ebp+1ch],7303h
 jne .lfn
 cmp word [ebp+18h],44
 jb .bad_pointer
 mov dword [operation],17
 jmp .first_path
.lfn:
 movzx eax,byte [ebp+1ch]
 movzx eax,byte [lfn_operations+eax]
 mov [operation],eax
 cmp eax,1                     ; Open, path conversion and short-name generation use DS:SI.
 je .si_path
 cmp eax,7
 je .si_path
 cmp eax,15
 jne .dx_path
.si_path:
 mov esi,[ebp+4]
 jmp .first_path
.dx_path:
 cmp eax,9                     ; Find next, close and getcwd have no input path.
 je .no_path
 cmp eax,10
 je .no_path
 cmp eax,14
 je .no_path
 cmp eax,16
 jne .first_path
 cmp byte [ebp+11h],0          ; Only SUBST create takes a path.
 je .first_path
.no_path:
 call prepare_request
 jmp .enter_dos
.first_path:
 mov [client_offset],esi
 mov ax,[ebp+3ch]
 mov [client_selector],ax
 mov dword [client_extent],260
 cmp dword [operation],15
 jne .input_extent_ready
 movzx eax,byte [ebp+14h]
 mov edx,eax
 and eax,0fh
 shr edx,4
 cmp eax,2
 ja .bad_pointer
 cmp edx,2
 ja .bad_pointer
 cmp byte [ebp+15h],1
 ja .bad_pointer
 cmp eax,2
 jne .input_extent_ready
 mov dword [client_unicode],1
 mov dword [client_extent],520
.input_extent_ready:
 mov dword [client_write],0
 mov dword [path_index],0
 ; Descriptor lookup must name the guest VM, not use the VxD's LDTR.
 call map_client_path
 jc .bad_pointer
%ifdef LFNCMP95_TEST_GATE
 mov edi,[trace_current]
 mov [edi+360],esi
%endif
 ; Page validation uses VMM address services; no nested mode transition.
 mov edi,[path_buffer]
 call copy_path
 jc .error
 jmp .invoke
.bad_pointer:
 mov eax,87
 jmp .error
.invoke:
%ifdef LFNCMP95_TEST_GATE
 mov edi,[trace_current]
 add edi,80
 mov esi,[path_buffer]
 mov ecx,65
 rep movsd
%endif
 call prepare_request
 call encode_path
 jc .error
 cmp dword [operation],5
 jne .captured
 mov ax,[ebp+38h]
 mov [client_selector],ax
 mov eax,[ebp]
 mov [client_offset],eax
 call map_client_path
 jc .bad_pointer
 mov edi,[path_buffer]
 add edi,260
 call copy_path
 jc .error
 mov dword [path_index],1
 call encode_path
 jc .error
.captured:
 cmp dword [is_direct],2
 jne .enter_dos
 mov esi,[path_buffer]
 add esi,1048
 call needs_lfn
 jc .classic
 cmp dword [operation],5
 jne .forward_classic
 mov esi,[path_buffer]
 add esi,1572
 call needs_lfn
 jnc .forward_classic
.classic:
 vmm_call 47h
 mov dword [is_direct],1
 movzx eax,word [ebp+1ch]
 mov [classic_ax],eax
 mov ax,[ebp+18h]
 mov [classic_cx],ax
 cmp byte [classic_ax+1],5ah
 jne .prepare
 ; DOS appends eight characters, an optional separator and a terminator.
 ; Check the caller's writable extent before creating a file or handle.
 mov edi,[path_buffer]
 xor eax,eax
 mov ecx,260
 cld
 repne scasb
 mov eax,269
 sub eax,ecx
 cmp byte [edi-2],'\'
 je .separated
 cmp byte [edi-2],'/'
 jne .temp_extent
.separated:
 dec eax
.temp_extent:
 cmp eax,260
 ja .bad_pointer
 mov [client_extent],eax
 mov dword [client_write],1
 call map_client_path
 jc .bad_pointer
 cmp ecx,[client_extent]
 jne .bad_pointer
 add esi,ecx
 jc .bad_pointer
 dec esi
 call readable_page
 jc .bad_pointer
 mov dword [client_write],0
 ; Keep the caller's original spelling when DOS appends its temp name.
 mov esi,[path_buffer]
 lea edi,[esi+3328]
 mov ecx,260
 cld
 rep movsb
.prepare:
 call prepare_classic
 jc .error
 cmp dword [operation],18
 je .path_output
 jmp .dispatch
.forward_classic:
 call release_request
 popad
 popfd
 jmp direct21.forward
.enter_dos:
 cmp dword [operation],7
 jne .dispatch
 call path_cwd
 jc .error
 mov edi,[path_buffer]
 mov word [edi+1028],7
.dispatch:
 call dispatch_request
 test eax,eax
 jnz .failed
 cmp dword [operation],16
 jne .not_subst_output
 cmp byte [ebp+11h],2
 je .path_output
 jmp .success
.not_subst_output:
 cmp dword [operation],4
 je .attribute_output
 cmp dword [operation],7
 je .path_output
 cmp dword [operation],14
 je .path_output
 cmp dword [operation],15
 je .path_output
 cmp dword [operation],8
 jne .not_first_search
 mov dword [search_created],1
.not_first_search:
 cmp dword [operation],8
 je .search_output
 cmp dword [operation],9
 je .search_output
 cmp dword [operation],17
 je .space_output
 cmp dword [operation],6
 jne .success
 ; Output selector and pages are independently checked for write access.
 mov ax,[ebp+38h]
 mov [client_selector],ax
 mov eax,[ebp]
 mov [client_offset],eax
 mov eax,[volume_capacity]
 cmp eax,32
 jbe .capacity
 mov eax,32
.capacity:
 test eax,eax
 jz .bad_pointer
 mov [client_extent],eax
 mov dword [client_write],1
 call map_client_path
 jc .bad_pointer
 mov edi,[path_buffer]
 add edi,2104                 ; request.filesystem at 1024+1080.
 call copy_path
 jc .error
 mov edi,[path_buffer]
 mov ax,[edi+2092]            ; flags, component and path lengths.
 mov [ebp+10h],ax
 mov ax,[edi+2096]
 mov [ebp+18h],ax
 mov ax,[edi+2100]
 mov [ebp+14h],ax
 jmp .success
.space_output:
 mov ax,[ebp+38h]
 mov [client_selector],ax
 mov eax,[ebp]
 mov [client_offset],eax
 mov dword [client_extent],44
 mov dword [client_write],1
 mov dword [client_binary],1
 call map_client_path
 jc .bad_pointer
 cmp ecx,44
 jne .bad_pointer
 mov edi,[path_buffer]
 add edi,2136                 ; request.space, shared with find_metadata.
 call copy_path
 jc .error
 mov word [ebp+1ch],0
 jmp .success
.attribute_output:
 call attribute_output
 jmp .success
.path_output:
 mov dword [output_extent],260
 mov dword [client_unicode],0
 cmp dword [operation],15
 jne .thread_charset
 mov dword [output_extent],13
 movzx eax,byte [ebp+14h]
 shr eax,4
 cmp eax,2
 jne .output_charset_ready
 mov esi,[path_buffer]
 movzx ecx,word [esi+1568]
 inc ecx
 lea eax,[ecx*2]
 mov [output_extent],eax
 mov edi,esi
 add esi,1572
 cld
 rep movsw
 mov dword [client_binary],1
 jmp .result_destination
.thread_charset:
 vmm_call 108h
 mov eax,[edi]
 shr eax,16
 and eax,3
.output_charset_ready:
 cmp eax,1
 ja .bad_pointer
 mov [output_charset],eax
 mov esi,[path_buffer]
 movzx ecx,word [esi+1568]
 shl ecx,1
 add esi,1572
 mov edi,[path_buffer]
 mov edx,260
 call unicode_output
 jc .error
 test edx,1
 jnz .bad_pointer
 cmp dword [operation],18
 jne .result_destination
 cmp byte [classic_ax+1],60h
 jne .classic_dos
 cmp eax,128
 jae .bad_pointer
 mov dword [output_extent],128
 jmp .result_destination
.classic_dos:
 call classic_dos
 jc .error
 jmp .success
.result_destination:
 mov ax,[ebp+38h]
 mov edx,[ebp]
 cmp dword [operation],16
 jne .not_subst_destination
 mov ax,[ebp+3ch]
 mov edx,[ebp+14h]            ; 71AA query writes DS:DX.
 jmp .path_destination
.not_subst_destination:
 cmp dword [operation],14
 jne .path_destination
 mov ax,[ebp+3ch]             ; 7147 writes DS:SI, unlike 7160 ES:DI.
 mov edx,[ebp+4]
.path_destination:
 mov [client_selector],ax
 mov [client_offset],edx
 mov eax,[output_extent]
 mov [client_extent],eax
 mov dword [client_write],1
 call map_client_path
 jc .bad_pointer
 mov edi,[path_buffer]
 call copy_path
 jc .error
 jmp .success
.search_output:
 call format_find_data
 jc .error
 mov ax,[ebp+38h]
 mov [client_selector],ax
 mov eax,[ebp]
 mov [client_offset],eax
 mov dword [client_extent],318
 mov dword [client_write],1
 mov dword [client_binary],1
 call map_client_path
 jc .bad_pointer
 cmp ecx,318
 jne .bad_pointer
 mov edi,[path_buffer]
 call copy_path
 jc .error
 call convert_find_times
 jc .error
 mov ax,[conversion_flags]
 mov [ebp+18h],ax
 mov dword [search_created],0
.success:
 inc dword [successes]
 jmp .done
.error:
 cmp dword [is_direct],2
 jne .cleanup
 ; Do not retry an unreadable or lossy name through DOS truncation.
 push eax
 vmm_call 47h
 pop eax
.cleanup:
 cmp dword [search_created],0
 je .publish
 push eax
 mov edi,[path_buffer]
 mov word [edi+1028],10
 mov ax,[edi+1044]
 mov [edi+1030],ax
 call dispatch_request
 pop eax
 mov dword [search_created],0
.publish:
 mov [ebp+1ch],ax
 mov [last_ax],ax
 or dword [ebp+2ch],1
 mov dword [last_cf],1
.failed:
 call publish_error
 inc dword [failures]
.done:
 cmp dword [classic_ax],0
 je .record
 cmp byte [classic_ax+1],6ch
 je .record
 cmp word [classic_ax],4300h
 je .record
 mov ax,[classic_cx]
 mov [ebp+18h],ax
.record:
%ifdef LFNCMP95_TEST_GATE
 mov edi,[trace_current]
 mov eax,[last_ax]
 mov [edi+344],eax
 mov eax,[last_cf]
 mov [edi+348],eax
%endif
 call release_request
 popad
 popfd
 ret
.recursive:
 cmp eax,2
 jne .report_recursive
 popad
 popfd
 jmp direct21.forward
.report_recursive:
 mov word [ebp+1ch],5
 or dword [ebp+2ch],1
 call publish_error
 popad
 popfd
 ret
.chain:
%ifdef LFNCMP95_TEST_GATE
 cmp dword [test_armed],0
 je .plain_chain
 cmp eax,21h
 jne .plain_chain
 pushfd
 pushad
 mov eax,[chain_count]
 inc dword [chain_count]
 and eax,127
 movzx edx,word [ebp+1ch]
 movzx ecx,word [ebp+18h]
 shl ecx,16
 or edx,ecx
 mov [chain_codes+eax*4],edx
 popad
 popfd
 cmp word [ebp+1ch],5900h
 jne .plain_chain
 call [previous_pm]
 pushfd
 pushad
 mov esi,ebp
 mov edi,error_frame
 mov ecx,20
 cld
 rep movsd
 popad
 popfd
 ret
.plain_chain:
%endif
 jmp [previous_pm]
