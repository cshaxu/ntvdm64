%ifndef FIRST_DOS_BEFORE_SECOND
%define FIRST_DOS_BEFORE_SECOND 0
%endif
%macro exit_prompt 0
%ifndef EDITOR_BATCH
%if EDITOR_WIN95_FILES
call exit_sample                ; 1/5 COMMAND resumed the batch
%endif
mov si,events_exit-data
call type_events
%if EDITOR_WIN95_FILES
call exit_sample                ; 3/7 frontend accepted Enter
%endif
%endif
call wait_gone
%if EDITOR_WIN95_FILES
call exit_sample                ; 4/8 HWND gone
%endif
%endmacro
%macro close_native 1
mov word [which-data],title_a-data
call target_prompt
call alt_file
%if MOUSE_MENU && !EDITOR_SELECT_MOUSE
%if EDITOR_GUEST_ONLY
mov word [mouse_half_row-data],19
%else
mov word [mouse_half_row-data],15 ; native EDIT Exit: row 7
%endif
call mouse_cell
%else
%if EDITOR_SELECT_MOUSE && EDITOR_CHECK_SCREEN && !EDITOR_BOOT9X
mov ax,0x3005
call editor_frame
%endif
mov si,events_esc-data
call type_events
%if EDITOR_SELECT_MOUSE && EDITOR_CHECK_SCREEN && !EDITOR_BOOT9X
mov ax,0x3006
call editor_frame
%endif
%if EDITOR_FRONTEND_KEYS && EDITOR_CHECK_SCREEN && !EDITOR_BOOT9X
; Release Ctrl with Q before COMMAND resumes the batch.
mov word [frontend_keys-data],0x4000 | 0x1051
mov bx,2
call frontend_request_send_keys
%else
mov ax,0x111
mov bx,0x1d
call inject_key
mov si,events_q-data
call type_events
mov ax,0x211
mov bx,0x1d
call inject_key
%endif
%endif
mov dword [wanted_count-data],%1
%if EDITOR_GUEST_INPUT
%if EDITOR_CHECK_SCREEN
call editor_return
%else
call production_wait
%endif
%else
call wait_complete
%endif
exit_prompt
%endmacro
%macro close_dos 1
mov word [which-data],title_b-data
call target_prompt
mov si,events_esc-data
call type_events
call alt_file
%if MOUSE_MENU && !EDITOR_SELECT_MOUSE
call mouse_exit
%else
mov si,events_x-data
call type_events
%endif
mov dword [wanted_count-data],%1
%if EDITOR_GUEST_INPUT
%if EDITOR_CHECK_SCREEN
call editor_return
%else
call production_wait
%endif
%else
call wait_complete
%endif
exit_prompt
%endmacro
%if EDITOR_BOOT9X
; These three installed desktops register Internat after Progman appears.
; Synchronize with the input service before activating either DOS window.
%macro phase 1-2
push ds
push word %1-data
push word 0
api 1,83
cmp ax,-1
je fatal
push ax
%if %0 = 2
push ax
push ds
push word %2-data
push word 12
api 1,86
cmp ax,12
jne fatal
%endif
api 1,81
%endmacro
%ifdef EDITOR_VERSION
%macro indicator_tick 1
api 2,13                         ; USER GetTickCount returns DX:AX
mov [indicator_ticks-data+4*%1],ax
mov [indicator_ticks-data+4*%1+2],dx
%endmacro
indicator_tick 0
%endif
%define MV_WAIT_INDICATOR
%include W9X_INDICATOR
%ifdef EDITOR_VERSION
indicator_tick 2
phase indicator_ready,indicator_ticks
%else
phase indicator_ready
%endif
%endif
%if EDITOR_WIN95_FILES
; Reuse the observer handshake to finish the startup envelope before
; launching the DOS VMs. The observer still rejects any missing sound.
mov ax,0x3004
call mouse_input
%endif
%if EDITOR_WIN95_FILES || (EDITOR_CHECK_SCREEN && !EDITOR_BOOT9X)
%assign i 0
%rep 2
%ifdef EDITOR_BATCH
%if i = 1
; Finish activating the 3.0 prompt before dispatching the native command.
mov word [which-data],title_a-data
call target_prompt
call size_editor
mov ax,ready_a-data
call editor_receipt
call ensure_editor_focus
mov si,events_a-data
call type_events
mov ax,0x3008
call editor_frame
%endif
%endif
push ds
push word boot_prompt_%[i]-data
push word 7
api 1,166
cmp ax,32
jb fatal
%assign i i+1
%endrep
%endif
%if EDITOR_CHECK_SCREEN
; Bind both windows before foreground activation can change their titles.
mov word [which-data],title_a-data
call find_prompt
mov word [which-data],title_b-data
call find_prompt
%if EDITOR_BOOT9X
phase prompts_ready
%endif
%endif
%ifdef EDITOR_BATCH
; B starts directly from /K after the first native document is visible.
mov word [which-data],title_b-data
call target_prompt
call size_editor
mov ax,start_b-data
call editor_receipt
%else
%ifdef EDITOR_PLAY_MCI
; Both sequencer dialogs must relinquish input before the first foreground request.
mov ax,sequencer_ready-data
call editor_receipt
%endif
; WIN.INI load starts these applications minimized. Open both before waiting
; for DOS input readiness, rather than depending on background scheduling.
%if FIRST_DOS_BEFORE_SECOND
%if DOSONLY
%error FIRST_DOS_BEFORE_SECOND requires DOSONLY=0
%endif
mov word [which-data],title_b-data
call target_prompt
mov dword [wanted_count-data],1
call wait_reader_count
call target_prompt               ; waiting can return focus to the system VM
mov si,events_b-data
call type_events
mov dword [wanted_count-data],1
call wait_editor_count
call alt_file                    ; exercise first editor before second VM exists
%if MOUSE_MENU
mov dword [wanted_count-data],1
call wait_menu_stage
%endif
mov si,events_esc-data
call type_events
%if MOUSE_MENU
mov dword [wanted_count-data],2
call wait_menu_stage
%endif
push ds
push word launch_a-data
push word 1
api 1,166                       ; start second prompt after first editor is live
cmp ax,32
jb fatal
%endif
mov word [which-data],title_a-data
call target_prompt
mov word [which-data],title_b-data
call target_prompt
%if EDITOR_CHECK_SCREEN && !EDITOR_BOOT9X
; Both /K commands can still acquire focus. Finish them before selecting A.
mov ax,ready_b-data
call editor_receipt
mov ax,ready_a-data
call editor_receipt
%endif
%if EDITOR_CHECK_SCREEN && EDITOR_BOOT9X
; A visible prompt window does not mean COMMAND has regained input from
; its /K program. Both VMs publish their receipt after changing drive.
mov ax,pair_a-data
call editor_receipt
mov ax,pair_b-data
call editor_receipt
phase pair_ready
%endif
%if FIRST_DOS_BEFORE_SECOND && MOUSE_MENU
call alt_file                    ; exercise the same editor after VM switch
mov dword [wanted_count-data],3
call wait_menu_stage
mov si,events_esc-data
call type_events
%endif
%if DOSONLY
%if EDITOR_GUEST_INPUT
call production_wait
%else
call wait_readers
%endif
mov word [which-data],title_a-data
call target_prompt
mov si,events_a-data
call type_events
mov dword [wanted_count-data],3
%if EDITOR_GUEST_INPUT
call production_wait
%else
call wait_complete
%endif
mov word [which-data],title_b-data
call target_prompt
mov si,events_b-data
call type_events
%if EDITOR_GUEST_INPUT
call production_wait
%else
call wait_editors
%endif
mov si,events_esc-data
call type_events
call alt_file
%if MOUSE_MENU
call mouse_exit
%else
mov si,events_x-data
call type_events
%endif
mov dword [wanted_count-data],4
%if EDITOR_GUEST_INPUT
call production_wait
%else
call wait_complete
%endif
mov si,events_exit-data
call type_events
call wait_gone
mov word [which-data],title_a-data
call target_prompt
mov si,events_exit-data
call type_events
call wait_gone
%else
; Both prompts are bound and activated above. Input still requires focus.
%if !EDITOR_GUEST_INPUT
call wait_readers
%elif !EDITOR_CHECK_SCREEN
call production_wait
%endif
mov word [which-data],title_a-data
call target_prompt
%if EDITOR_CHECK_SCREEN
%if !EDITOR_BOOT9X
call size_editor
%endif
%ifndef EDITOR_VERSION
mov si,prefix_a-data
call type_events
%endif
%endif
mov si,events_a-data
call type_events
%if EDITOR_CHECK_SCREEN
%ifdef WIN_VERSION
mov ax,0x3008
call editor_frame
%else
mov ax,start_a-data
call editor_receipt
%endif
%endif
%if !FIRST_DOS_BEFORE_SECOND
mov word [which-data],title_b-data
call target_prompt
%if EDITOR_CHECK_SCREEN
%if !EDITOR_BOOT9X
call size_editor
%endif
%ifndef EDITOR_VERSION
mov si,prefix_b-data
call type_events
%endif
%endif
mov si,events_b-data
call type_events
%if EDITOR_CHECK_SCREEN
mov ax,start_b-data
call editor_receipt
%endif
%endif
; The first frame request waits for the actual editor seed.
%if !EDITOR_GUEST_INPUT
call wait_editors
%elif !EDITOR_CHECK_SCREEN
call production_wait
%endif
%endif
%endif
%if !DOSONLY
%if SAVE_WITNESS
mov word [which-data],title_a-data
call target_prompt
%if EDITOR_GUEST_ONLY
mov si,events_esc-data
call type_events
%endif
%if EDITOR_FULLSCREEN && !EDITOR_CHECK_SCREEN
call editor_roundtrip
%endif
%if EDITOR_CHECK_SCREEN
mov ax,0x3000
call editor_frame
%ifdef WIN_VERSION
call ensure_editor_focus
%endif
%endif
mov si,events_text_a-data
call type_events
%if EDITOR_CHECK_SCREEN
mov ax,0x3001
call editor_frame
%endif
%if EDITOR_GUEST_ONLY
call alt_file
mov word [mouse_half_row-data],9
call mouse_cell
%elif EDITOR_FRONTEND_KEYS && EDITOR_CHECK_SCREEN && !EDITOR_BOOT9X
; Send Ctrl-S as one chord, as for Ctrl-Q. The frontend checks each edge.
mov word [frontend_keys-data],0x4000 | 0x1f53
mov bx,2
call frontend_request_send_keys
call settle
%else
mov ax,0x111
mov bx,0x1d
call inject_key
mov si,events_s-data
call type_events
mov ax,0x211
mov bx,0x1d
call inject_key
%endif
mov word [which-data],title_b-data
call target_prompt
mov si,events_esc-data
call type_events
%if EDITOR_GUEST_INPUT
%if EDITOR_FULLSCREEN
%if EDITOR_CHECK_SCREEN && EDITOR_WIN95_FILES
; Place the second editor before taking the reference rectangle. Win95's
; default cascade puts Exit below the reachable DOS mouse range.
push word [active-data]
push word 0
push word 8
push word 8
push word 0
push word 0
push word 0x15                   ; NOSIZE | NOZORDER | NOACTIVATE
api 2,232                        ; SetWindowPos
test ax,ax
jz fatal
%endif
call editor_roundtrip
%ifdef EDITOR_BATCH
; Recheck focus, bounds and the repainted document between transitions.
mov ax,0x3009
call editor_frame
call editor_roundtrip
%endif
%endif
%if EDITOR_CHECK_SCREEN
%if EDITOR_BOOT9X
; Turn off the Chinese DOS box's double-byte display before reading CP437.
mov word [mouse_half_row-data],0
call mouse_cell
%endif
%if EDITOR_FULLSCREEN
; The final Alt-up can leave QBASIC in menu navigation after returning to the window.
mov si,events_esc-data
call type_events
%endif
mov ax,0x3002
call editor_frame
%ifdef WIN_VERSION
call ensure_editor_focus
%endif
%endif
mov si,events_text_b-data
call type_events
%if EDITOR_CHECK_SCREEN
mov ax,0x3003
call editor_frame
%endif
%if EDITOR_SELECT_MOUSE
call alt_file
mov si,events_s-data
call type_events
%else
call mouse_file
mov word [mouse_half_row-data],9
call mouse_cell
%endif
%else
%if EDITOR_FULLSCREEN
call editor_roundtrip
%endif
mov si,events_text_b-data
call type_events
call alt_file
mov si,events_s-data
call type_events
%endif
%endif
; A DOS-first journey closes the foreground editor before returning to A.
%if FIRST_DOS || EDITOR_DOS_FIRST
close_dos 1
close_native 2
%else
close_native 1
close_dos 2
%endif
%endif
%ifdef EDITOR_PLAY_MCI
mov ax,audio_done-data
call editor_receipt
%endif

%if EDITOR_WIN95_FILES
; Exercise Win95 VFAT on its private boot drive.
push ds
push word lfn_command-data
push word 0
api 1,166
cmp ax,32
jb fatal
mov ax,lfn_done-data
call exit_sample                ; 9 LFNSMOKE launched
call editor_receipt
call exit_sample                ; 10 LFS.DON readable
%endif
