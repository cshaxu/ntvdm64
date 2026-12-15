; One AL -> request mapping for both entry points and request capture.
; Zero retains the original provider (including DOS handle/time A6/A7).
lfn_operations:
%macro lfn_op 2
 times %1-($-lfn_operations) db 0
 db %2
%endmacro
 lfn_op 39h,2
 lfn_op 3ah,3
 lfn_op 3bh,13
 lfn_op 41h,12
 lfn_op 43h,4
 lfn_op 47h,14
 lfn_op 4eh,8
 lfn_op 4fh,9
 lfn_op 56h,5
 lfn_op 60h,7
 lfn_op 6ch,1
 lfn_op 0a0h,6
 lfn_op 0a1h,10
 lfn_op 0a8h,15
 lfn_op 0aah,16
 times 256-($-lfn_operations) db 0
; Classic Win16 AH -> provider. 18 prepares a short name for DOS itself.
classic_operations:
 times 39h db 0
 db 2,3,13,1,1                 ; mkdir, rmdir, chdir, create, open
 times 41h-($-classic_operations) db 0
 db 12,0,4                     ; delete, unused, attributes
 times 4eh-($-classic_operations) db 0
 db 18                         ; FindFirst (DOS owns the DTA and FindNext)
 times 56h-($-classic_operations) db 0
 db 5,0,0,0,18,1               ; rename, temp file, create new
 times 60h-($-classic_operations) db 0
 db 18                         ; truename
 times 6ch-($-classic_operations) db 0
 db 1                          ; extended open
 times 256-($-classic_operations) db 0
%unmacro lfn_op 2

; CF set only for requests owned by the LFN provider. Decide before
; consuming a direct Win16 interrupt frame or chaining Exec_PM_Int.
select_lfn:
%ifdef LFNCMP95_TEST_GATE
 cmp dword [test_armed],0
 je .pass
%endif
 cmp byte [ebp+1dh],71h
 jne .pass
 push eax
 movzx eax,byte [ebp+1ch]
 cmp byte [lfn_operations+eax],0
 pop eax
 je .pass
 cmp word [ebp+1ch],7160h
 jne .not_path_query
 cmp byte [ebp+18h],2
 ja .pass
 test byte [ebp+19h],7fh
 jnz .pass
 jmp .take
.not_path_query:
 cmp word [ebp+1ch],7143h
 jne .not_attributes
 cmp byte [ebp+10h],8         ; Unknown subfunctions retain the original provider.
 ja .pass
 jmp .take
.not_attributes:
 cmp word [ebp+1ch],714eh
 jne .search_next
 cmp word [ebp+4],1           ; FILETIME or original DOS-packed timestamps.
 ja .pass
 jmp .take
.search_next:
 cmp word [ebp+1ch],714fh
 jne .search_close
 cmp word [ebp+4],1
 ja .pass
 jmp .search_handle
.search_close:
 cmp word [ebp+1ch],71a1h
 jne .take
.search_handle:
 test word [ebp+10h],4000h      ; Original DEM search-handle namespace.
 jz .pass
.take:
 stc
 ret
.pass:
 clc
 ret
