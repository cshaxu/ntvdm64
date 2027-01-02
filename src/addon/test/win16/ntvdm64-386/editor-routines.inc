%if EDITOR_FULLSCREEN
editor_roundtrip:
%if EDITOR_CHECK_SCREEN
; Require the original window and rectangle after the two real mode switches.
call .bounds
push dword [mouse_rect-data]
push dword [mouse_rect-data+4]
mov ax,[active-data]
mov [mouse_delta-data],ax
%endif
mov ax,0x8000
call mouse_input
call target_prompt
%if EDITOR_CHECK_SCREEN
call .bounds
pop eax
cmp eax,[mouse_rect-data+4]
jne fatal
pop eax
cmp eax,[mouse_rect-data]
jne fatal
ret
.bounds:
api 2,60
cmp ax,[active-data]
jne fatal
push ax
push ds
push word mouse_rect-data
api 2,32
mov ax,[mouse_rect-data+4]
cmp ax,[mouse_rect-data]
jle fatal
mov ax,[mouse_rect-data+6]
cmp ax,[mouse_rect-data+2]
jle fatal
%endif
ret
%endif
%if EDITOR_CHECK_SCREEN && !EDITOR_BOOT9X
; Size both windows before the editors start so all 25 rows are addressable.
size_editor:
push word [active-data]
push word 8
%ifdef WIN_VERSION
; The first document row must not match the other VM during a repaint.
mov ax,8
cmp word [which-data],title_a-data
je .place
mov ax,64
.place:
push ax
%else
push word 8
%endif
push word 624
push word 368
push word 1
api 2,56                        ; MoveWindow
%ifdef WIN_VERSION
jmp ensure_editor_focus
%else
jmp activate_prompt
%endif
%endif
%if EDITOR_CHECK_SCREEN
; Wait for the real COMMAND.COM to resume the batch before typing EXIT.
editor_return:
mov ax,return_a-data
cmp word [which-data],title_a-data
je editor_receipt
mov ax,return_b-data
; NTCON accepts key edges before COMMAND consumes them. Yield to the
; current VM until its batch starts or returns, before switching focus.
editor_receipt:
%ifdef EDITOR_VERSION
jmp .check
%endif
.pending:
push ax
api 1,29
pop ax
.check:
push ax
push ds
push ax
push word 0
api 1,85                        ; _lopen
cmp ax,-1
pop dx
jne .found
mov ax,dx
jmp .pending
.found:
push ax
api 1,81                        ; _lclose
ret
%endif
target_prompt:
call find_prompt
mov [active-data],ax
%ifdef WIN_VERSION
jmp ensure_editor_focus
%else
jmp activate_prompt
%endif
find_prompt:
mov bx,[which-data]
mov ax,[bx]
test ax,ax
jnz .found
.retry:
%if EDITOR_DISMISS
call dismiss_welcome
%endif
api 1,29
; WINOLDAP can append a status mark to the PIF title. Read just the
; identifying prefix and remember the handle until this prompt closes.
%ifdef EDITOR_START_PROMPTS
; The active Shell view can be a child. Its siblings do not include
; minimized DOS windows. Start from the desktop's top-level list.
push word 0
api 2,229                       ; GetTopWindow(NULL)
%else
api 2,60
push ax
push word 0
api 2,262                       ; GetWindow(GW_HWNDFIRST)
%endif
.next:
test ax,ax
jz .retry
mov [active-data],ax
%ifdef EDITOR_START_PROMPTS
; GetWindowText sends WM_GETTEXT. Only query the DOS windows, never
; other desktop applications (including the Win98 channel bar).
push ax
push ds
push word prompt_text-data
push word 15
api 2,58                        ; GetClassName
cmp word [prompt_text-data],'tt'
jne .advance
cmp byte [prompt_text+2-data],'y'
jne .advance
mov ax,[active-data]
%endif
push ax
push ds
push word prompt_text-data
push word 15
api 2,36                        ; GetWindowText
cmp ax,14
jne .advance
mov bx,[which-data]
push si
xor si,si
.compare:
mov al,[bx+si+2]
cmp al,[prompt_text-data+si]
jne .different
inc si
cmp si,14
jb .compare
pop si
mov ax,[active-data]
mov [bx],ax
ret
.different:
pop si
.advance:
push word [active-data]
push word 2
api 2,262                       ; GW_HWNDNEXT
jmp .next
.found:
ret
%ifdef WIN_VERSION
; Seed capture yields to the other VM. Check the recipient before typing.
ensure_editor_focus:
api 2,60
cmp ax,[active-data]
je .ready
jmp activate_prompt
.ready:
ret
%endif
activate_prompt:
mov ax,[active-data]
push ax
api 2,44
push word [active-data]
api 2,45                        ; bring another task's window to the top
push word [active-data]
api 2,59
%ifdef WIN_VERSION
api 1,29                        ; yield to the recipient before checking focus
jmp .check
%endif
.wait_active:
call settle
%if EDITOR_DISMISS
call dismiss_welcome
%endif
.check:
api 2,60                        ; do not claim delivery to an inactive prompt
cmp ax,[active-data]
%if EDITOR_BOOT9X
jne activate_prompt
%else
jne .wait_active
%endif
ret
; The Win3 editor checks receipts and focus after each guest tick.
; Other profiles keep their original UI settling interval.
wait_reply:
%ifndef WIN_VERSION
pushad
mov ax,1
jmp timer_wait
%endif
settle:
pushad
%ifdef WIN_VERSION
mov ax,1
%else
mov ax,100
%endif
timer_wait:
push word 0
push word 0
push ax
push word 0
push word 0
api 2,10
test ax,ax
jz fatal
mov [timer_id-data],ax
.message:
push ds
push word timer_msg-data
push word 0
push word 0
push word 0
api 2,108
test ax,ax
jz fatal
cmp word [timer_msg-data+2],0x113
jne .dispatch
mov ax,[timer_msg-data+4]
cmp ax,[timer_id-data]
je .done
.dispatch:
push ds
push word timer_msg-data
api 2,114
jmp .message
.done:
push word 0
push word [timer_id-data]
api 2,12
popad
ret
type_events:
%if EDITOR_FRONTEND_KEYS && EDITOR_CHECK_SCREEN && !EDITOR_BOOT9X
; NTCON has acknowledged the edge. Yield once before sending the next.
%define EDGE_YIELD wait_reply
; Send the filename and Enter together on Win3, then yield.
.next:
xor bx,bx
.collect:
lodsw
test ax,ax
jz .send
mov [frontend_keys-data+bx],ax
add bx,2
%ifdef WIN_VERSION
cmp bx,12
%else
cmp bx,8
%endif
jb .collect
.send:
test bx,bx
jz .done
call frontend_request_send_keys
%ifdef WIN_VERSION
push ax
api 1,29                       ; Yield after the acknowledged packet
pop ax
%else
call wait_reply
%endif
test ax,ax
jnz .next
ret
%endif
%ifndef EDGE_YIELD
%define EDGE_YIELD settle
%endif
.individual:
lodsw
test ax,ax
jz .done
push bp
mov bp,ax
push si
%if EDITOR_BOOT9X
; During the two shell commands only. Never replay an input event.
cmp si,events_exit-data
jae .send
api 2,60
cmp ax,[active-data]
je .send
call activate_prompt
.send:
%if EDITOR_FRONTEND_KEYS && EDITOR_CHECK_SCREEN
; Keep command Enter as separate
; edges, except EXIT which can destroy the prompt on key down.
cmp si,events_exit_end-data
je .pair
%ifndef EDITOR_VERSION
cmp si,events_exit-data
jae .edge
%endif
cmp bp,0x1c0d
je .edge
.pair:
%if EDITOR_WIN95_FILES
cmp si,events_exit_end-data
jne .pair_ready
call exit_sample                ; 2/6 just before EXIT Enter
.pair_ready:
%endif
mov [frontend_keys-data],bp
mov bx,2
call frontend_request_send_keys
pop si
pop bp
jmp .individual
.edge:
%endif
%endif
xor si,si
xor di,di
test bp,0x8000
jz .key
mov ax,0x110
mov bx,0x2a
call inject_key
.key:
mov ax,bp
and ax,0xff
or ax,0x100
mov bx,bp
shr bx,8
and bx,0x7f
call inject_key
call EDGE_YIELD
mov ah,2
call inject_key
test bp,0x8000
jz .released
mov ax,0x210
mov bx,0x2a
call inject_key
.released:
pop si
pop bp
call EDGE_YIELD
%undef EDGE_YIELD
jmp .individual
.done:
ret
%if EDITOR_GUEST_INPUT
%include W31_EDITOR_KEY
%else
inject_key:
pushad
push ds
push es
push ax
push bx
mov ax,0x1684
mov bx,0x7f82
xor di,di
xor cx,cx
mov es,cx
int 0x2f
mov [input_api-data],di
mov [input_api+2-data],es
mov cx,es
or cx,di
jz fatal
pop bx
pop ax
xor edx,edx
call far [input_api-data]
test ax,ax
jz fatal
pop es
pop ds
popad
ret
%endif
wait_complete:
api 1,29
push ds
push word completion_name-data
push word 0
api 1,85
cmp ax,-1
je wait_complete
mov [file-data],ax
push ax
push ds
push word completed_count-data
push word 4
api 1,82
mov [read_count-data],ax
push word [file-data]
api 1,81
cmp word [read_count-data],4
jne wait_complete
mov eax,[completed_count-data]
cmp eax,[wanted_count-data]
jb wait_complete
jne fatal
ret
%if EDITOR_WIN95_FILES
; Compare the two prompt lifetimes without waiting for VM retirement.
; Each closed snapshot retains the valid prefix if a later stage stalls.
exit_sample:
pushad
push es
mov ax,[exit_phase-data]
cmp ax,10
jae fatal
imul si,ax,12
add si,exit_samples-data
inc ax
mov [exit_phase-data],ax
mov [si],ax
mov ax,[frontend_request-data]
mov [si+2],ax
mov bx,[which-data]
mov ax,[bx]
mov [si+4],ax
api 2,60                       ; GetActiveWindow
mov [si+6],ax
push word [si+4]
api 2,47                       ; IsWindow
mov [si+10],ax
mov word [si+8],-1
push ds
push si
xor di,di
mov es,di
mov ax,0x1684
mov bx,0x7f80
int 0x2f
pop si
pop ds
mov [exit_api-data],di
mov [exit_api+2-data],es
mov ax,es
or ax,di
jz .save
mov ax,4                       ; MLTITASK retail live VM count
push ds
push si
call far [exit_api-data]
pop si
pop ds
jc .save
mov [si+8],ax
.save:
pop es
push ds
push word exit_path-data
push word 0
api 1,83                       ; _lcreat
cmp ax,-1
je fatal
push ax
push ax
push ds
push word exit_samples-data
push word 120
api 1,86                       ; _lwrite
cmp ax,120
jne fatal
api 1,81                       ; _lclose
popad
ret
%endif
wait_gone:
%ifdef EDITOR_VERSION
jmp .check
%endif
.pending:
api 1,29
.check:
mov bx,[which-data]
push word [bx]
api 2,47                        ; IsWindow, titles change while DOS runs
test ax,ax
jnz .pending
ret
wait_readers:
mov dword [wanted_count-data],2
wait_reader_count:
api 1,29
push ds
push word readers_name-data
push word 0
api 1,85
cmp ax,-1
je wait_reader_count
mov [file-data],ax
push ax
push ds
push word completed_count-data
push word 4
api 1,82
mov [read_count-data],ax
push word [file-data]
api 1,81
cmp word [read_count-data],4
jne wait_reader_count
mov eax,[completed_count-data]
cmp eax,[wanted_count-data]
jb wait_reader_count
; allow any additional DOS readers
ret

wait_editors:
mov dword [wanted_count-data],2-DOSONLY
wait_editor_count:
api 1,29
push ds
push word editors_name-data
push word 0
api 1,85
cmp ax,-1
je wait_editor_count
mov [file-data],ax
push ax
push ds
push word completed_count-data
push word 4
api 1,82
mov [read_count-data],ax
push word [file-data]
api 1,81
cmp word [read_count-data],4
jne wait_editor_count
mov eax,[completed_count-data]
cmp eax,[wanted_count-data]
jb wait_editor_count
; allow any additional DOS readers
ret

%if FIRST_DOS_BEFORE_SECOND && MOUSE_MENU
wait_menu_stage:
api 1,29
push ds
push word menu_stage_name-data
push word 0
api 1,85
cmp ax,-1
je wait_menu_stage
mov [file-data],ax
push ax
push ds
push word completed_count-data
push word 4
api 1,82
mov [read_count-data],ax
push word [file-data]
api 1,81
cmp word [read_count-data],4
jne wait_menu_stage
mov eax,[completed_count-data]
cmp eax,[wanted_count-data]
jb wait_menu_stage
ret
%endif

%if EDITOR_SELECT_MOUSE
; Windows 3.0 WINOLDAP owns windowed clicks. Verify actual selection
; and cancellation on both rows before using the editor accelerators.
selection_title:
push word [active-data]
push ds
push word prompt_text-data
push word 15
api 2,36
cmp dword [prompt_text-data],'Sele'
ret
check_selection:
call mouse_cell
call selection_title
je .selected
call settle
call selection_title
jne fatal
.selected:
mov si,events_esc-data
call type_events
call selection_title
jne .closed
call settle
call selection_title
je fatal
.closed:
ret
%endif
alt_file:
%if EDITOR_SELECT_MOUSE
mov word [mouse_half_row-data],1
call check_selection
mov word [mouse_half_row-data],9
call check_selection
%endif
%if MOUSE_MENU && !EDITOR_SELECT_MOUSE
call mouse_file
ret
%elifdef WIN_VERSION
; Keep Alt down through F and release it in the same frontend packet.
mov word [frontend_keys-data],0x2146
mov bx,2
call frontend_alt_keys
call settle
ret
%else
mov ax,0x112
mov bx,0x38
call inject_key
mov si,events_f-data
call type_events
mov ax,0x212
mov bx,0x38
call inject_key
call settle
%ifndef WIN_VERSION
call settle
%endif
ret

%endif
mouse_file:
mov word [mouse_half_row-data],1
jmp mouse_cell
mouse_exit:
mov word [mouse_half_row-data],19 ; DOS EDIT Exit is row 9, center of the cell
mouse_cell:
%if EDITOR_DISMISS
call dismiss_welcome
%endif
pushad
push ds
push es
mov ax,0x1684
mov bx,0x000c                  ; actual retail VMD API, queried without mutation
xor di,di
xor cx,cx
mov es,cx
int 0x2f
mov [vmd_api-data],di
mov [vmd_api-data+2],es
mov ax,es
or ax,di
jz .vmd_checked
xor ax,ax                      ; VMD Get Version
call far [vmd_api-data]
mov [vmd_version-data],ax
.vmd_checked:
mov word [vmd_reply-data+28],0x1607
mov word [vmd_reply-data+16],0x000c
mov word [vmd_reply-data+24],1
mov word [vmd_reply-data+32],0x0200
push es
push ds
pop es
mov di,vmd_reply-data
mov ax,0x0300
mov bx,0x002f
xor cx,cx
int 0x31                       ; ask the actual real-mode chain, not PM INT2F
mov word [vmd_query_error-data],0
jnc .reply_ready
mov [vmd_query_error-data],ax
.reply_ready:
pop es
%if EDITOR_CHILD_GEOMETRY
call mouse_find_text
push word [mouse_hwnd-data]
push ds
push word mouse_rect-data
%else
push word [active-data]
push ds
push word mouse_rect-data
%endif
api 2,33                        ; original guest GetClientRect
push word [active-data]
push word 0
api 2,63                        ; actual horizontal viewport position
mov [mouse_scroll-data],ax
push word [active-data]
push word 1
api 2,63
mov [mouse_scroll-data+2],ax
%if EDITOR_BOOT9X
cmp word [mouse_half_row-data],0
jne .text_cell
; The Chinese display toggle spans x=301..323 on 95 and 293..315 on 98
; relative to ttyGrab. Aim at the center of the overlap.
mov word [mouse_point-data],308
mov word [mouse_point-data+2],-15
jmp .project
.text_cell:
%endif
mov ax,[mouse_rect-data+4]
mov bx,5
mul bx
mov bx,80
div bx
mov [mouse_point-data],ax
mov ax,[mouse_rect-data+6]
mul word [mouse_half_row-data]
mov bx,50
div bx
mov [mouse_point-data+2],ax
.project:
%if EDITOR_CHILD_GEOMETRY
push word [mouse_hwnd-data]
push ds
push word mouse_point-data
%else
push word [active-data]
push ds
push word mouse_point-data
%endif
api 2,28                        ; ClientToScreen
push ds
push word mouse_actual-data
api 2,17
push word 0
api 2,179                       ; GetSystemMetrics: guest screen extent
mov [mouse_extent-data],ax
push word 1
api 2,179
mov [mouse_extent-data+2],ax
%ifdef EDITOR_VERSION
; The first click establishes INT33 coordinates after the fullscreen round trip.
; Subsequent clicks start at the measured USER cursor.
cmp byte [mouse_receipt_digit-data],'0'
jne .position
%endif
; USER may initially draw its pointer at the centre while INT33 starts at 0.
; Establish a real input position before using GetCursorPos as a delta origin.
; No SetCursorPos/INT33 warp: this is ordinary button-free device movement.
mov ax,[mouse_extent-data]
mov [mouse_delta-data],ax
mov ax,[mouse_extent-data+2]
mov [mouse_delta-data+2],ax
mov ax,0x400
call mouse_input
call settle
push ds
push word mouse_actual-data
api 2,17
.position:
mov ax,[mouse_point-data]
sub ax,[mouse_actual-data]
mov [mouse_delta-data],ax
mov ax,[mouse_point-data+2]
sub ax,[mouse_actual-data+2]
mov [mouse_delta-data+2],ax
mov ax,0x400
call mouse_input
%ifdef EDITOR_VERSION
; Acknowledgement can arrive after USER has already applied the movement.
push ds
push word mouse_actual-data
api 2,17
mov eax,[mouse_actual-data]
cmp eax,[mouse_point-data]
jne .pending
mov dword [mouse_delta-data],0
jmp .record
.pending:
%endif
call settle
mov word [mouse_delta-data],0
mov word [mouse_delta-data+2],0
push ds
push word mouse_actual-data
api 2,17
; One measured correction for the original mouse driver's movement scaling.
; The recorded final position must still be inside the requested menu cell.
mov ax,[mouse_point-data]
sub ax,[mouse_actual-data]
mov [mouse_delta-data],ax
mov ax,[mouse_point-data+2]
sub ax,[mouse_actual-data+2]
mov [mouse_delta-data+2],ax
%if EDITOR_CHECK_SCREEN
or ax,[mouse_delta-data]
jz .record
%endif
mov ax,0x400
call mouse_input
call settle
mov word [mouse_delta-data],0
mov word [mouse_delta-data+2],0
push ds
push word mouse_actual-data
api 2,17
.record:
%ifdef EDITOR_VERSION
; Staging shortens the installation prefix within its fixed storage.
mov bx,mouse_receipt_name-data
.end_name:
inc bx
cmp byte [bx],0
jne .end_name
mov al,[mouse_receipt_digit-data]
mov [bx-5],al
%endif
push ds
push word mouse_receipt_name-data
push word 0
api 1,83
cmp ax,-1
je fatal
mov [file-data],ax
push ax
push ds
push word mouse_rect-data
push word 78
api 1,86
cmp ax,78
jne fatal
push word [file-data]
api 1,81
inc byte [mouse_receipt_digit-data]
%ifdef WIN_VERSION
; One acknowledged click after the cursor position witness. The frontend
; submits both records and holds the button across a DOS mouse poll.
mov ax,0x3007
%else
mov ax,0x401                    ; left down
call mouse_input
call settle
mov ax,0x400                    ; left up
%endif
call mouse_input
%if !EDITOR_SELECT_MOUSE
call settle
%endif
%if EDITOR_BOOT9X || !EDITOR_CHECK_SCREEN
call settle
%endif
pop es
pop ds
popad
ret
%if EDITOR_FRONTEND
%include W31_EDITOR_FRONTEND
%else
%if EDITOR_GUEST_INPUT
%include W31_EDITOR_MOUSE
%else
mouse_input:
pushad
push ds
push es
push ax
mov ax,0x1684
mov bx,0x7f82
xor di,di
xor cx,cx
mov es,cx
int 0x2f
mov [input_api-data],di
mov [input_api+2-data],es
mov cx,es
or cx,di
jz fatal
pop ax
mov bx,[mouse_delta-data]
mov cx,[mouse_delta-data+2]
mov si,[mouse_extent-data]
mov di,[mouse_extent-data+2]
xor edx,edx
call far [input_api-data]
test ax,ax
jz fatal
pop es
pop ds
popad
ret
%endif
%endif
%if EDITOR_DISMISS
%include W31_EDITOR_WELCOME
%endif
%if EDITOR_CHILD_GEOMETRY
%include W31_EDITOR_GEOMETRY
%endif
