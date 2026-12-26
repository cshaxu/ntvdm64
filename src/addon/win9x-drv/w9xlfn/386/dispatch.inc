exec_pm:
 jmp short .body
 jmp [previous_pm]
.body:
%ifdef LFNCMP95_TEST_GATE
 cmp dword [test_armed],0
 je chain_pm
%endif
 cmp eax,21h
 jne chain_pm
 cmp byte [ebp+1dh],40h
 je write_source_pages
 cmp word [ebp+1ch],6900h
 je media_query
 cmp word [ebp+1ch],7303h
 je .selected
 call select_lfn
 jnc chain_pm
.selected:
 clc                         ; Selection CF is private. DOS status lives in Client_EFlags.
 pushfd
 pushad
 push dword 0
.acquire:
 call acquire_request
 pop eax
 jc recursive_request
 mov [is_direct],eax
 mov dword [classic_ax],0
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

; From here to unlock_lfn all continuations own the transfer mutex.
capture_input:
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
 jmp capture_path
.modern:
 cmp word [ebp+1ch],7303h
 jne .lfn
 cmp word [ebp+18h],44
 jb bad_pointer
 mov dword [operation],17
 jmp capture_path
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
 jmp capture_path
.dx_path:
 cmp eax,9                     ; Find next, close and getcwd have no input path.
 je .no_path
 cmp eax,10
 je .no_path
 cmp eax,14
 je .no_path
 cmp eax,16
 jne capture_path
 cmp byte [ebp+11h],0          ; Only SUBST create takes a path.
 je capture_path
.no_path:
 call prepare_request
 jmp invoke_lfn
capture_path:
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
 ja bad_pointer
 cmp edx,2
 ja bad_pointer
 cmp byte [ebp+15h],1
 ja bad_pointer
 cmp eax,2
 jne .input_extent_ready
 mov dword [client_unicode],1
 mov dword [client_extent],520
.input_extent_ready:
 mov dword [client_write],0
 mov dword [path_index],0
 ; Descriptor lookup must name the guest VM, not use the VxD's LDTR.
 cmp dword [is_direct],3
 jne .protected
 ; The V86 client supplies a real-mode segment and a 16-bit offset.
 movzx esi,word [ebp+4]
 mov ecx,10000h
 sub ecx,esi
 cmp ecx,260
 jbe .extent
 mov ecx,260
.extent:
 movzx eax,ax
 shl eax,4
 add esi,eax
 add esi,[ebx+4]
 mov dword [force_oem],1
 jmp .mapped
.protected:
 call map_client_path
 jc bad_pointer
.mapped:
%ifdef LFNCMP95_TEST_GATE
 mov edi,[trace_current]
 mov [edi+360],esi
%endif
 ; Page validation uses VMM address services; no nested mode transition.
 mov edi,[path_buffer]
 call copy_path
 jc request_error
 jmp encode_request
bad_pointer:
 mov eax,87
 jmp request_error
encode_request:
%ifdef LFNCMP95_TEST_GATE
 mov edi,[trace_current]
 add edi,80
 mov esi,[path_buffer]
 mov ecx,65
 rep movsd
%endif
 call prepare_request
 call encode_path
 jc request_error
 cmp dword [operation],5
 jne select_classic
 mov ax,[ebp+38h]
 mov [client_selector],ax
 mov eax,[ebp]
 mov [client_offset],eax
 call map_client_path
 jc bad_pointer
 mov edi,[path_buffer]
 add edi,260
 call copy_path
 jc request_error
 mov dword [path_index],1
 call encode_path
 jc request_error
select_classic:
 cmp dword [is_direct],2
 jne resolve_cwd
 mov esi,[path_buffer]
 add esi,1048
 call needs_lfn
 jc accept_classic
 cmp dword [operation],5
 jne unlock_lfn
 mov esi,[path_buffer]
 add esi,1572
 call needs_lfn
 jnc unlock_lfn
accept_classic:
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
 ja bad_pointer
 mov [client_extent],eax
 mov dword [client_write],1
 call map_client_path
 jc bad_pointer
 cmp ecx,[client_extent]
 jne bad_pointer
 add esi,ecx
 jc bad_pointer
 dec esi
 call readable_page
 jc bad_pointer
 mov dword [client_write],0
 ; Keep the caller's original spelling when DOS appends its temp name.
 mov esi,[path_buffer]
 lea edi,[esi+3328]
 mov ecx,260
 cld
 rep movsb
.prepare:
 call prepare_classic
 jc request_error
 cmp dword [operation],18
 je path_output
 jmp invoke_lfn
resolve_cwd:
 cmp dword [operation],15       ; 71A8 takes one component.
 je invoke_vdd
 call prepare_modern
 jc request_error
invoke_lfn:
 mov edi,[path_buffer]
 mov eax,[operation]
 cmp eax,7
 je .translate
 cmp eax,14
 je .cwd
 cmp eax,13
 je .input
 cmp eax,16
 jne invoke_vdd
 cmp byte [ebp+11h],0
 jne .dos
.input:
 lea esi,[edi+1048]
 movzx ecx,word [edi+1040]
 shl ecx,1
 mov edx,260
 mov dword [output_charset],1
 call unicode_output
 jc request_error
 test edx,1
 jnz bad_pointer
 mov [edi+1040],ax             ; OEM byte count for DEM's CDS limit.
.dos:
 call dispatch_dos
 test eax,eax
 jnz provider_failure
 mov word [ebp+1ch],0
 vmm_call 1
 mov edx,[cwd_offset]
 mov edi,[path_buffer]
 cmp dword [operation],13
 jne .subst
 movzx ecx,word [edi+1048]
 and ecx,0dfh
 sub ecx,'A'-1
 cmp ecx,26
 ja request_success
 btr [ebx+edx],ecx
 cmp word [edi+1040],67         ; MAXIMUM_VDM_CURRENT_DIR + drive root.
 jbe request_success
 bts [ebx+edx],ecx
 jmp request_success
.subst:
 cmp byte [ebp+11h],2
 je .query
 movzx ecx,byte [ebp+10h]
 btr [ebx+edx],ecx
 jmp request_success
.query:
 mov dword [path_index],0
 mov dword [force_oem],1
 call encode_path
 jc request_error
 jmp .expand
.cwd:
 ; Expand X:. (or . for the current drive) using the VM's DOS cwd.
 movzx eax,byte [ebp+14h]
 test eax,eax
 jz .default
 cmp eax,26
 ja .invalid_drive
 add ax,'A'-1
 mov [edi+1048],ax
 mov word [edi+1050],':'
 mov word [edi+1052],'.'
 mov word [edi+1040],3
 jmp .expand
.invalid_drive:
 mov eax,15
 jmp request_error
.default:
 mov word [edi+1048],'.'
 mov word [edi+1040],1
.expand:
 call path_cwd
 jc request_error
 mov edi,[path_buffer]
 mov word [edi+1028],7
 mov word [edi+1030],8002h
 jmp invoke_vdd
.translate:
 ; The resolved path is already absolute. DOS supplies just the
 ; optional replacement drive prefix. Keep the original 7160 mode.
 mov word [edi+1568],0
 mov word [edi+1572],0
 cmp word [edi+1050],':'
 jne invoke_vdd
 call path_cwd
 jc request_error
 test word [edi+1030],8000h
 jnz invoke_vdd
 call dispatch_dos
 test eax,eax
 jz .prefix
 cmp word [ebp+1ch],137         ; ERROR_NOT_SUBSTED
 je invoke_vdd
 jmp provider_failure
.prefix:
 mov esi,[path_buffer]
 call decode_dos_path
 jc request_error
invoke_vdd:
 call dispatch_request
 test eax,eax
 jnz provider_failure
 mov eax,[operation]
 cmp eax,4
 je return_attributes
 cmp eax,7
 je path_output
 cmp eax,14
 je path_output
 cmp eax,15
 je path_output
 cmp eax,16
 je path_output
 cmp eax,8
 je search_output
 cmp eax,9
 je search_output
 cmp eax,17
 je space_output
 cmp eax,6
 jne request_success

volume_output:
 mov eax,[volume_capacity]
 cmp eax,32
 jbe .capacity
 mov eax,32
.capacity:
 test eax,eax
 jz bad_pointer
 call map_es_result
 jc bad_pointer
 mov edi,[path_buffer]
 add edi,2104                 ; request.filesystem at 1024+1080.
 call copy_path
 jc request_error
 mov edi,[path_buffer]
 mov ax,[edi+2092]            ; flags, component and path lengths.
 mov [ebp+10h],ax
 mov ax,[edi+2096]
 mov [ebp+18h],ax
 mov ax,[edi+2100]
 mov [ebp+14h],ax
 jmp request_success
space_output:
 mov eax,44
 call map_binary_result
 jc bad_pointer
 mov edi,[path_buffer]
 add edi,2136                 ; request.space, shared with find_metadata.
 call copy_path
 jc request_error
 mov word [ebp+1ch],0
 jmp request_success
return_attributes:
 call attribute_output
 jmp request_success
path_output:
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
 jmp copy_result
.thread_charset:
 vmm_call 108h
 mov eax,[edi]
 shr eax,16
 and eax,3
.output_charset_ready:
 cmp eax,1
 ja bad_pointer
 mov [output_charset],eax
 mov esi,[path_buffer]
 movzx ecx,word [esi+1568]
 shl ecx,1
 add esi,1572
 cmp dword [operation],14
 jne .convert
 sub ecx,6                      ; 7147 omits the X:\ prefix.
 jc bad_pointer
 add esi,6
.convert:
 mov edi,[path_buffer]
 mov edx,260
 call unicode_output
 jc request_error
 test edx,1
 jnz bad_pointer
 cmp dword [operation],18
 jne copy_result
 cmp byte [classic_ax+1],60h
 jne .classic_dos
 cmp eax,128
 jae bad_pointer
 mov dword [output_extent],128
 jmp copy_result
.classic_dos:
 call classic_dos
 jc request_error
 jmp request_success
copy_result:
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
 jc bad_pointer
 mov edi,[path_buffer]
 call copy_path
 jc request_error
 jmp request_success
search_output:
 call format_find_data
 jc .search_failed
 mov eax,318
 call map_binary_result
 jc .search_pointer
 mov edi,[path_buffer]
 call copy_path
 jc .search_failed
 call convert_find_times
 jc .search_failed
 mov ax,[conversion_flags]
 mov [ebp+18h],ax
 jmp request_success
.search_pointer:
 mov eax,87
.search_failed:
 ; Only FindFirst transfers a new search. Never close a caller's FindNext.
 cmp dword [operation],8
 jne request_error
 push eax
 mov edi,[path_buffer]
 mov word [edi+1028],10
 mov ax,[edi+1044]
 mov [edi+1030],ax
 call dispatch_request
 pop eax
 jmp request_error
request_success:
 inc dword [successes]
 jmp complete_lfn
request_error:
 cmp dword [is_direct],2
 jne .publish
 ; Do not retry an unreadable or lossy name through DOS truncation.
 push eax
 vmm_call 47h
 mov dword [is_direct],1
 pop eax
.publish:
 mov [ebp+1ch],ax
 mov [last_ax],ax
 or dword [ebp+2ch],1
 mov dword [last_cf],1
provider_failure:
 call publish_error
 inc dword [failures]
complete_lfn:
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
unlock_lfn:
 ; The intact classic interrupt frame is the sole forwarding case.
 ; Capture the decision while the transfer area is still exclusively ours.
 cmp dword [is_direct],2
 pushfd
 call release_request
 popfd
 je restore_classic
 popad
 popfd
 ret
recursive_request:
 cmp eax,2
 jne recursive_error
restore_classic:
 popad
 popfd
 jmp direct21.forward
recursive_error:
 mov word [ebp+1ch],5
 or dword [ebp+2ch],1
 call publish_error
 popad
 popfd
 ret
chain_pm:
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

; Binary results require the entire writable range. Strings may be shorter.
map_binary_result:
 mov dword [client_binary],1
 call map_es_result
 jc .return
 cmp ecx,[client_extent]       ; mapping always caps ECX at the requested size
.return:
 ret

map_es_result:
 mov [client_extent],eax
 mov ax,[ebp+38h]
 mov [client_selector],ax
 mov eax,[ebp]
 mov [client_offset],eax
 mov dword [client_write],1
 jmp map_client_path
