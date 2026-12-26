%ifndef FIRST_DOS_BEFORE_SECOND
%define FIRST_DOS_BEFORE_SECOND 0
%endif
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
mov si,events_esc-data
call type_events
mov ax,0x111
mov bx,0x1d
call inject_key
mov si,events_q-data
call type_events
mov ax,0x211
mov bx,0x1d
call inject_key
%endif
mov dword [wanted_count-data],%1
%if EDITOR_GUEST_INPUT
call production_wait
%else
call wait_complete
%endif
mov si,events_exit-data
call type_events
call wait_gone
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
call production_wait
%else
call wait_complete
%endif
mov si,events_exit-data
call type_events
call wait_gone
%endmacro
%if EDITOR_BOOT9X
; These three installed desktops register Internat after Progman appears.
; Synchronize with the input service before activating either DOS window.
%define MV_WAIT_INDICATOR
%include W9X_INDICATOR
%endif
%if EDITOR_CHECK_SCREEN
; Bind both windows before foreground activation can change their titles.
mov word [which-data],title_a-data
call find_prompt
mov word [which-data],title_b-data
call find_prompt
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
%if EDITOR_GUEST_INPUT
call production_wait
%else
call wait_readers
%endif
mov word [which-data],title_a-data
call target_prompt
mov si,events_a-data
call type_events
%if !FIRST_DOS_BEFORE_SECOND
mov word [which-data],title_b-data
call target_prompt
mov si,events_b-data
call type_events
%endif
%if EDITOR_GUEST_INPUT
call production_wait
%else
call wait_editors
%endif
%if SAVE_WITNESS
mov word [which-data],title_a-data
call target_prompt
%if EDITOR_GUEST_ONLY
mov si,events_esc-data
call type_events
%endif
%if EDITOR_FULLSCREEN
mov ax,0x8000
call mouse_input
call target_prompt
%endif
%if EDITOR_CHECK_SCREEN
mov ax,0x3000
call editor_frame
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
mov ax,0x8000
call mouse_input
call target_prompt
%endif
%if EDITOR_CHECK_SCREEN
%if EDITOR_BOOT9X
; Turn off the Chinese DOS box's double-byte display before reading CP437.
mov word [mouse_half_row-data],0
call mouse_cell
%endif
mov ax,0x3002
call editor_frame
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
mov ax,0x8000
call mouse_input
call target_prompt
%endif
mov si,events_text_b-data
call type_events
call alt_file
mov si,events_s-data
call type_events
%endif
%endif
%if FIRST_DOS
close_dos 1
close_native 2
%else
close_native 1
close_dos 2
%endif
%endif
