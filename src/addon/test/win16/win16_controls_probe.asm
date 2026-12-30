; Independently authored NE acceptance witness; not replacement guest media.
; ABI/messages/ordinals: original wow16/inc/windows.h and user/user.def.
; Tests Button, EDIT, ListBox and ComboBox consumers
; through real USER16 thunks, plus native MENU resources and ordinary exit.
bits 16
org 0
db 'MZ'
dw (image_end-$$) % 512,((image_end-$$)+511)/512,0,4,0,0xffff,0,0x100,0,0,0,0x40,0
times 0x3c-($-$$) db 0
dd ne
ne:
db 'NE',5,1
dw entries-ne,entries_end-entries
dd 0
dw 0x0302,2,0x100,0x1000
dw 0,1,0,2
dw 2,2,0
dw segments-ne,resources-ne,resident-ne,modules-ne,imports-ne
dd 0
dw 0,4,0
db 2,0
dw 0,0,0,0x030a
segments:
dw (code-$$)/16,code_end-code,0x0150,code_end-code
dw (data-$$)/16,data_end-data,0x0c51,0x4000
resources: dw 4,0
resident: db 8,'CTLPROBE'
dw 0
db 0
modules: dw kernel-imports,user-imports
imports:
db 0
kernel: db 6,'KERNEL'
user: db 4,'USER'
entries: db 0
entries_end:
%assign calls 0
%macro api 2
%assign calls calls+1
..@call_%[calls]: db 0x9a
dw 0xffff,0
%xdefine module_%[calls] %1
%xdefine ordinal_%[calls] %2
%endmacro
%macro expect 2
cmp ax,%1
je %%ok
mov word [errors-data],%2
jmp failed
%%ok:
%endmacro
%macro require 1
test ax,ax
jnz %%ok
mov word [errors-data],%1
jmp failed
%%ok:
%endmacro
%macro create 4-5 0
push ds
push word %1-data
push ds
push word empty-data
push word ((%2)>>16)&0xffff
push word (%2)&0xffff
push word 0
push word 0
push word 160
push word 140
push word [%4-data]
push word %5
push word [instance-data]
push word 0
push word 0
api 2,41
require 0x100+%3-data
mov [%3-data],ax
inc word [created-data]
%endmacro
%macro send 5
push word [%1-data]
push word %2
push word %3
push word %4
push word %5
api 2,111
%endmacro
%macro settext 2
push word [%1-data]
push ds
push word %2-data
api 2,37
; Win16 SetWindowText returns VOID. Read back rather than asserting AX.
%endmacro
%macro gettext 2-3 0x90
push word [%1-data]
push ds
push word buffer-data
push word 32
api 2,36
mov si,buffer-data
mov di,%2-data
mov bx,%3
call compare_text
%endmacro
%macro destroy 1
push word [%1-data]
api 2,53
require 0x200+%1-data
push word [%1-data]
api 2,47
expect 0,0x300+%1-data
mov word [%1-data],0
inc word [destroyed-data]
%endmacro
%macro check_multi_selection 2
send multi,0x400,0,0,0
expect %1,0x194
mov ax,dx
expect %2,0x195
%endmacro
; Direct writes to guest Local16 storage must survive Undo and Redo.
%macro check_edit_storage 4
settext %1,%2
send %1,0x401,0,6,6
send %1,0x102,8,0,1       ; WM_CHAR Backspace
%ifidni %1,multi
send multi,0x401,0,3,1    ; Unrelated selection must survive the byte write.
%endif
send %1,0x40d,0,0,0       ; EM_GETHANDLE
%ifidni %1,single
expect 0,0x191
; Single-line has no public handle. Locate the test's own unique text
; within this module's data segment and validate its movable allocation.
mov ax,ds
lsl dx,ax
jnz failed
sub dx,6
mov si,data_end-data
%%scan:
cmp si,dx
ja failed
cmp word [si],'Ka'
jne %%next
cmp word [si+2],'zP'
jne %%next
cmp byte [si+4],'b'
jne %%next
test si,2
jnz %%found
%%next:
inc si
jmp %%scan
%%found:
mov [edit_addr-data],si
push si
api 1,11                  ; LocalHandle
%endif
require 0x192
mov [edit_handle-data],ax
push ax
api 1,8                   ; LocalLock
require 0x193
%ifidni %1,single
cmp ax,[edit_addr-data]
jne failed
%endif
mov bx,ax
mov byte [bx],'Z'
push word [edit_handle-data]
api 1,9                   ; LocalUnlock
gettext %1,edit_short,%4
%ifidni %1,multi
check_multi_selection 1,3
send multi,0x408,0,0,0    ; EM_GETMODIFY
require 0x196
send multi,0x416,0,0,0    ; EM_CANUNDO
require 0x197
%endif
send %1,0x417,0,0,0       ; EM_UNDO
gettext %1,%3,%4+1
%ifidni %1,multi
check_multi_selection 5,6
%endif
send %1,0x417,0,0,0
gettext %1,edit_short,%4+2
%ifidni %1,multi
check_multi_selection 5,5
%endif
%endmacro
align 16,db 0
code:
api 1,91                       ; InitTask, genuine USER16 task/DS
require 1
mov [instance-data],di
push di
api 2,5                        ; InitApp
require 2
api 1,36                       ; GetCurrentTask
mov [task-data],ax
push ds
push word filename-data
push word 0
api 1,83                       ; _lcreat
cmp ax,-1
jne .file_ready
mov ax,0x4c01
int 0x21
.file_ready:
mov [file-data],ax
call checkpoint
create button_name,0x80000000,owner,null_window
create button_name,0x40010002,button,owner
; Query the only child through the installed USER.EXE before any other
; controls exist. Cover both interpreted and direct WOW query thunks.
push word [button-data]
api 2,46                       ; GetParent
expect [owner-data],0x501
push word [owner-data]
push word 5                    ; GW_CHILD
api 2,262                      ; GetWindow
expect [button-data],0x502
push word [owner-data]
push word [button-data]
api 2,48                       ; IsChild
require 0x503
push word [button-data]
push word [owner-data]
api 2,48
expect 0,0x504
push word [button-data]
push word 0
api 2,34                       ; EnableWindow(FALSE)
push word [button-data]
api 2,35                       ; IsWindowEnabled
expect 0,0x505
push word [button-data]
push word 1
api 2,34                       ; EnableWindow(TRUE)
push word [button-data]
api 2,35
require 0x506
send button,0x401,1,0,0         ; BM_SETCHECK
send button,0x400,0,0,0         ; BM_GETCHECK
expect 1,0x11
; GetWindowLong exposes the saved original control target as a Win16 thunk.
; CallWindowProc must handle its original HWND32 short carrier, too.
push word [button-data]
push word -4
api 2,135
mov [saved_proc-data],ax
mov [saved_proc-data+2],dx
or ax,dx
require 0x12
push word [saved_proc-data+2]
push word [saved_proc-data]
push word [button-data]
push word 0x400
push word 0
push word 0
push word 0
api 2,122
expect 1,0x13
inc word [button_ok-data]
mov word [phase-data],1
call checkpoint

create edit_name,0x40810080,single,owner
settext single,alpha_beta
send single,0x401,0,5,0         ; EM_SETSEL, MAKELONG(start,end)
send single,0x412,0,ds,new_text-data ; EM_REPLACESEL
gettext single,new_beta
; Real original EDIT -> W32EditNextWord -> Win16 callback, with reentry.
push cs
push word word_break-code
push word [instance-data]
api 1,51                       ; MakeProcInstance
mov [word_proc-data],ax
mov [word_proc-data+2],dx
or ax,dx
require 0x21
send single,0x420,0,[word_proc-data+2],[word_proc-data]
send single,0x421,0,0,0
cmp dx,[word_proc-data+2]
jne failed
cmp ax,[word_proc-data]
jne failed
send single,0x203,0,1,1         ; WM_LBUTTONDBLCLK selects callback's word
send single,0x202,0,1,1         ; release original mouse capture
send single,0x400,0,0,0         ; EM_GETSEL => [0,7]
expect 0,0x22
cmp dx,7
jne failed
cmp word [word_calls-data],0
je failed
mov ax,[word_calls-data]
cmp ax,[word_nested-data]
jne failed
mov ax,[word_actions-data]
and ax,3
expect 3,0x23                  ; WB_LEFT and WB_RIGHT
send single,0x420,0,0,0
send single,0x421,0,0,0
expect 0,0x24
test dx,dx
jnz failed
push word [word_proc-data+2]
push word [word_proc-data]
api 1,52                       ; FreeProcInstance after removal
; Text failures identify byte mutation (+0), undo (+1) or redo (+2).
check_edit_storage single,edit_seed,edit_long,0x1b0
check_edit_storage single,edit_y,edit_long_y,0x1c0
inc word [single_ok-data]
mov word [phase-data],2
call checkpoint

create edit_name,0x40a10044,multi,owner
; Exercise reverse native array construction, with heap-sized and reset forms.
send multi,0x41b,64,ds,tabstops-data ; EM_SETTABSTOPS
require 0x35
send multi,0x41b,0,0,0
require 0x36
settext multi,two_lines
send multi,0x40a,0,0,0          ; EM_GETLINECOUNT
expect 2,0x31
send multi,0x40b,1,0,0          ; EM_LINEINDEX, second line after CRLF
expect 5,0x32
send multi,0x401,0,3,0
send multi,0x412,0,ds,three-data
send multi,0x40a,0,0,0
expect 2,0x33
send multi,0x40b,1,0,0
expect 7,0x34
gettext multi,three_lines
; Identical guest text after Backspace, distinct deleted characters.
check_edit_storage multi,edit_seed,edit_long,0x1d0
check_edit_storage multi,edit_y,edit_long_y,0x1e0
; Undo left ZazPb with the caret at 5. A Local16 write followed by a
; selection query must not deliver synthetic notifications to the parent.
call watch_owner
push word [edit_handle-data]
api 1,8
require 0x1f0
mov bx,ax
mov byte [bx],'Q'
push word [edit_handle-data]
api 1,9
check_multi_selection 5,5
mov ax,[edit_updates-data]
or ax,[edit_changes-data]
expect 0,0x1f1
send multi,0x102,'!',0,1        ; Real WM_CHAR delivers EN_CHANGE synchronously.
mov ax,[edit_changes-data]
expect 1,0x1f2
call unwatch_owner
; Replace the current handle with our own movable Local16 allocation.
push word 0x42
push word 128
api 1,5                         ; LocalAlloc
require 0x198
mov [edit_handle-data],ax
push ax
api 1,8
require 0x199
mov bx,ax
mov word [bx],'Hi'
push word [edit_handle-data]
api 1,9
send multi,0x40d,0,0,0
require 0x19a
push ax
api 1,7                         ; LocalFree previous text
expect 0,0x19b
send multi,0x40c,[edit_handle-data],0,0 ; EM_SETHANDLE
gettext multi,hi,0x1a1
check_multi_selection 0,0
send multi,0x408,0,0,0
expect 0,0x19c
; A borrowed Local16 block must be terminated at the committed length.
push word [edit_handle-data]
api 1,8
require 0x1a2
mov bx,ax
mov word [bx+2],'!'
push word [edit_handle-data]
api 1,9
send multi,0x00e,0,0,0          ; WM_GETTEXTLENGTH
expect 2,0x1a3
send multi,0x40d,0,0,0
expect [edit_handle-data],0x1a4
push ax
api 1,8
require 0x1a5
mov bx,ax
push word [bx+2]
push word [edit_handle-data]
api 1,9
pop ax
xor ah,ah
expect 0,0x1a6
send multi,0x401,0,2,2
send multi,0x412,1,ds,long_text-data
; Verify growth before EM_GETHANDLE could trigger another synchronization.
push word [edit_handle-data]
api 1,10                        ; LocalSize
cmp ax,259
jb failed
push word [edit_handle-data]
api 1,8
require 0x19d
mov bx,ax
mov ax,[bx]
expect 'Hi',0x19e
mov ax,[bx+256]
expect 'QQ',0x19f
push word [edit_handle-data]
api 1,9
send multi,0x40d,0,0,0
expect [edit_handle-data],0x1a0
inc word [multi_ok-data]
mov word [phase-data],3
call checkpoint

create list_name,0x40a10001,list,owner,1000
send list,0x401,0,ds,alpha-data ; LB_ADDSTRING
expect 0,0x41
send list,0x401,0,ds,beta-data
expect 1,0x42
send list,0x40c,0,0,0          ; LB_GETCOUNT
expect 2,0x43
send list,0x407,1,0,0          ; LB_SETCURSEL
expect 1,0x44
send list,0x409,0,0,0          ; LB_GETCURSEL
expect 1,0x45
send list,0x40a,1,ds,buffer-data ; LB_GETTEXT
expect 4,0x46
mov si,buffer-data
mov di,beta-data
call equal_text
; ES_COMBOBOX on a guest-created EDIT forwards keys to sibling 1000.
send single,0x100,0x26,0,1     ; VK_UP without ES_COMBOBOX
send list,0x409,0,0,0
expect 1,0x351
create edit_name,0x40810280,combo_1,owner
send combo_1,0x100,0x26,0,1
send list,0x409,0,0,0
expect 0,0x352
send combo_1,0x100,0x28,0,1
send list,0x409,0,0,0
expect 1,0x353
destroy combo_1
; Original lboxctl2.c xxxLBoxCtlScroll, not a cosmetic scrollbar check.
; More rows than fit the 140px list, independent of host font metrics.
%rep 24
send list,0x401,0,ds,alpha-data
require 0x47
%endrep
send list,0x418,10,0,0          ; LB_SETTOPINDEX
expect 0,0x48
send list,0x40f,0,0,0          ; LB_GETTOPINDEX
expect 10,0x49
send list,0x115,1,0,0          ; WM_VSCROLL / SB_LINEDOWN
send list,0x40f,0,0,0
expect 11,0x4a
send list,0x115,0,0,0          ; SB_LINEUP
send list,0x40f,0,0,0
expect 10,0x4b
send list,0x115,4,0,5          ; SB_THUMBPOSITION, low word position
send list,0x40f,0,0,0
expect 5,0x4c
send list,0x115,6,0,0          ; SB_TOP
send list,0x40f,0,0,0
expect 0,0x4d
inc word [scroll_ok-data]
; Keep the original single-selection/scrolling coverage above. A separate
; multi-selection, tabbed list checks the actual array input/output paths.
destroy list
; The sorted list must return the entries in ascending order.
create list_name,0x40a10003,list,owner ; LBS_SORT
send list,0x401,0,ds,beta-data
expect 0,0x91
send list,0x401,0,ds,alpha-data
expect 0,0x92
send list,0x40a,0,ds,buffer-data
expect 5,0x93
mov si,buffer-data
mov di,alpha-data
call equal_text
destroy list
; Original multi-column horizontal-scroll path, independent of font row count.
create list_name,0x40910201,list,owner ; WS_HSCROLL | LBS_MULTICOLUMN
send list,0x415,40,0,0                ; LB_SETCOLUMNWIDTH
%rep 32
send list,0x401,0,ds,alpha-data
%endrep
send list,0x40c,0,0,0
expect 32,0x94
send list,0x114,1,0,0                ; WM_HSCROLL / SB_LINEDOWN
send list,0x40f,0,0,0
require 0x95
send list,0x114,0,0,0                ; SB_LINEUP returns to first column
send list,0x40f,0,0,0
expect 0,0x96
send list,0x114,8,0,0                ; SB_ENDSCROLL
destroy list
create list_name,0x40a10089,list,owner
send list,0x413,64,ds,tabstops-data ; LB_SETTABSTOPS
require 0x4e
send list,0x413,0,0,0
require 0x4f
%rep 4
send list,0x401,0,ds,alpha-data
%endrep
send list,0x406,1,0,1             ; LB_SETSEL index1
expect 0,0x50
send list,0x406,1,0,3             ; LB_SETSEL index3
expect 0,0x51
send list,0x412,64,ds,selection-data ; LB_GETSELITEMS heap-sized capacity
expect 2,0x52
cmp word [selection-data],1
jne failed
cmp word [selection+2-data],3
jne failed
inc word [list_ok-data]
mov word [phase-data],4
call checkpoint

; All three collaboration forms, including their original internal children.
%assign form 1
%rep 3
create combo_name,0x40a10000+form,combo_%[form],owner
; Both CB_DIR pointer forms use the real original combo/list directory path.
; Invalid drive syntax has no filesystem side effects or wildcard matches.
send combo_%[form],0x405,0,ds,invalid_dir-data
expect 0xffff,0x180+form
send combo_%[form],0x405,0,0,0
expect 0xffff,0x184+form
send combo_%[form],0x406,0,0,0
expect 0,0x188+form
send combo_%[form],0x403,0,ds,alpha-data
expect 0,0x50+form
send combo_%[form],0x403,0,ds,beta-data
expect 1,0x54+form
send combo_%[form],0x406,0,0,0
expect 2,0x58+form
send combo_%[form],0x40e,1,0,0
expect 1,0x5c+form
send combo_%[form],0x407,0,0,0
expect 1,0x60+form
send combo_%[form],0x408,1,ds,buffer-data
expect 4,0x64+form
mov si,buffer-data
mov di,beta-data
call equal_text
%if form > 1
; Check drop state and capture through USER16.
send combo_%[form],0x417,0,0,0 ; CB_GETDROPPEDSTATE
expect 0,0xa0+form
send combo_%[form],0x40f,1,0,0 ; CB_SHOWDROPDOWN
send combo_%[form],0x417,0,0,0
expect 1,0xa4+form
send combo_%[form],0x40f,0,0,0
send combo_%[form],0x417,0,0,0
expect 0,0xa8+form
; Mouse-path focus/capture requires a visible hierarchy. SW_SHOWNOACTIVATE
; affects only this owned private-desktop probe, not the owner's desktop.
push word [owner-data]
push word 4
api 2,42
push word [combo_%[form]-data]
push ds
push word client_rect-data
api 2,33                      ; GetClientRect
; Exclude the outer edge of the dropdown button (PtInRect's right edge
; is exclusive). Aim inside its metric-sized button, not width-2 on edge.
push word 2                   ; SM_CXVSCROLL
api 2,179                     ; GetSystemMetrics
shr ax,1
mov bx,[client_rect-data+4]
sub bx,ax
mov [click_x-data],bx
mov ax,[client_rect-data+6]
shr ax,1
mov [click_y-data],ax
send combo_%[form],0x201,1,[click_y-data],[click_x-data]
api 2,236                     ; GetCapture
cmp ax,[combo_%[form]-data]
je ..@captured_%[form]
mov word [errors-data],0xac+form
jmp failed
..@captured_%[form]:
send combo_%[form],0x417,0,0,0
expect 1,0xb0+form
send combo_%[form],0x202,0,[click_y-data],[click_x-data]
api 2,236                     ; USER32 transfers capture to the open ComboLBox
require 0xb4+form
push ax
push ds
push word buffer-data
push word 32
api 2,58
expect 9,0x1a0+form
mov si,buffer-data
mov di,combo_list_name-data
call equal_text
send combo_%[form],0x417,0,0,0
expect 1,0xb8+form              ; releasing the button does not dismiss list
send combo_%[form],0x201,1,[click_y-data],[click_x-data]
send combo_%[form],0x202,0,[click_y-data],[click_x-data]
send combo_%[form],0x417,0,0,0
expect 0,0xbc+form
api 2,236
expect 0,0xc0+form
inc word [drop_ok-data]
%endif
inc word [combos_ok-data]
%assign form form+1
%endrep
mov word [phase-data],5
call checkpoint

api 2,151                      ; CreateMenu
require 0x71
mov [menu-data],ax
api 2,415                      ; CreatePopupMenu
require 0x72
mov [popup-data],ax
push ax
push word 0
push word 71
push ds
push word alpha-data
api 2,411                      ; AppendMenu, string
require 0x73
push word [menu-data]
push word 0x10                 ; MF_POPUP
push word [popup-data]
push ds
push word beta-data
api 2,411
require 0x74
push word [owner-data]
push word [menu-data]
api 2,158                      ; SetMenu
require 0x75
push word [owner-data]
api 2,157                      ; GetMenu
expect [menu-data],0x507
push word [menu-data]
push word 0
api 2,159                      ; GetSubMenu
expect [popup-data],0x508
push word [popup-data]
push word 0
api 2,264                      ; GetMenuItemID
expect 71,0x509
push word [menu-data]
api 2,263                      ; GetMenuItemCount
expect 1,0x76
push word [popup-data]
push word 71
push word 8                    ; MF_CHECKED, by command
api 2,154
expect 0,0x77
push word [popup-data]
push word 71
push word 0
api 2,250                      ; GetMenuState
and ax,8
expect 8,0x78
push word [owner-data]
push word 0
api 2,158                      ; Detach menu before independent retirement.
require 0x79
push word [owner-data]
api 2,157
expect 0,0x50a
push word [menu-data]
push word 0
push word 0x400                ; RemoveMenu(MF_BYPOSITION), preserves child
api 2,412
require 0x7a
push word [menu-data]
api 2,263
expect 0,0x7b
push word [popup-data]
api 2,263
expect 1,0x7c
push word [menu-data]
api 2,152
require 0x7d
push word [popup-data]
api 2,152
require 0x7e
inc word [menus_ok-data]
mov word [phase-data],6
call checkpoint

destroy combo_3
destroy combo_2
destroy combo_1
destroy list
destroy multi
destroy single

; Use the same visible owner and button. Observe actual Win16 WM_DRAWITEM
; notifications on both sides of the USER32 focus transition.
call watch_owner
send button,0x404,11,0,1      ; BM_SETSTYLE, BS_OWNERDRAW
push word [button-data]
push word 4
api 2,42                      ; SW_SHOWNOACTIVATE
push word [button-data]
api 2,22                      ; SetFocus
api 2,23                      ; GetFocus
cmp ax,[button-data]
jne failed
send button,0x403,1,0,0       ; BM_SETSTATE, selected
push word [button-data]
api 2,124                     ; UpdateWindow
mov ax,[draw_state-data]
expect 1,0x1b2
push word 0
api 2,22
api 2,23
expect 0,0x1b3
send button,0x403,0,0,0
push word [button-data]
api 2,124
mov ax,[draw_state-data]
expect 3,0x1b4
call unwatch_owner
destroy button
destroy owner
mov word [phase-data],7
call checkpoint
; Leave a fresh composite and its internal list/edit alive for original
; task-exit finalization; observer cleanup is NOT the success criterion.
create button_name,0x80000000,owner,null_window
create combo_name,0x40a10002,combo_1,owner
send combo_1,0x403,0,ds,alpha-data
expect 0,0x81
mov word [leaving-data],2
mov word [phase-data],8
call checkpoint
push word [file-data]
api 1,81                       ; _lclose
mov ax,0x4c00
int 0x21
failed:
call checkpoint
push word [file-data]
api 1,81
mov ax,0x4c01
int 0x21
equal_text:
mov bx,0x90
compare_text:
lodsb
cmp al,[di]
jne .bad
inc di
test al,al
jnz compare_text
ret
.bad:
mov [errors-data],bx
jmp failed
checkpoint:
push word [file-data]
push ds
push word report-data
push word report_end-report
api 1,86                       ; _lwrite
cmp ax,report_end-report
je .ok
mov ax,0x4c02
int 0x21
.ok:
ret
watch_owner:
push cs
push word owner_proc-code
push word [instance-data]
api 1,51                       ; MakeProcInstance
mov [word_proc-data],ax
mov [word_proc-data+2],dx
or ax,dx
require 0x1f3
push word [owner-data]
push word -4                  ; GWL_WNDPROC
push word [word_proc-data+2]
push word [word_proc-data]
api 2,136                     ; SetWindowLong
mov [saved_proc-data],ax
mov [saved_proc-data+2],dx
or ax,dx
require 0x1f4
ret
unwatch_owner:
push word [owner-data]
push word -4
push word [saved_proc-data+2]
push word [saved_proc-data]
api 2,136
cmp dx,[word_proc-data+2]
jne failed
cmp ax,[word_proc-data]
jne failed
push word [word_proc-data+2]
push word [word_proc-data]
api 1,52                      ; FreeProcInstance after restoration
ret
; FAR PASCAL WNDPROC(HWND, UINT, WPARAM, LPARAM).
owner_proc:
push bp
mov bp,sp
push ds
push es
push si
push di
push bx
mov ds,ax
cmp word [bp+12],0x111        ; WM_COMMAND, Win16 lParam = MAKELONG(hwnd, code)
jne .draw
mov ax,[multi-data]
test ax,ax
jz .forward
cmp [bp+6],ax
jne .forward
cmp word [bp+8],0x400          ; EN_UPDATE
jne .change
inc word [edit_updates-data]
jmp .forward
.change:
cmp word [bp+8],0x300          ; EN_CHANGE
jne .forward
inc word [edit_changes-data]
; Inspect the retained block inside the notification, before WM_CHAR
; returns and without sending another message that might refresh it.
push word [edit_handle-data]
api 1,8
test ax,ax
jz .stale
mov bx,ax
cmp word [bx],'Qa'
jne .unlock_stale
cmp word [bx+2],'zP'
jne .unlock_stale
cmp word [bx+4],'b!'
je .unlock
.unlock_stale:
mov word [errors-data],0x1f5
.unlock:
push word [edit_handle-data]
api 1,9
jmp .forward
.stale:
mov word [errors-data],0x1f6
jmp .forward
.draw:
cmp word [bp+12],0x2b         ; WM_DRAWITEM
jne .forward
les di,[bp+6]                 ; DRAWITEMSTRUCT16
cmp word [es:di],4            ; ODT_BUTTON
jne .bad
mov ax,[button-data]
cmp [es:di+10],ax             ; hwndItem
jne .bad
cmp word [es:di+12],0         ; hDC
je .bad
test word [es:di+8],0x10      ; ODS_FOCUS
jz .lost
or word [draw_state-data],1
jmp .handled
.lost:
cmp word [draw_state-data],1
jne .handled
or word [draw_state-data],2
jmp .handled
.bad:
or word [errors-data],0x4000
.handled:
mov ax,1
xor dx,dx
jmp .return
.forward:
push word [saved_proc-data+2]
push word [saved_proc-data]
push word [bp+14]
push word [bp+12]
push word [bp+10]
push word [bp+8]
push word [bp+6]
api 2,122                      ; CallWindowProc
.return:
pop bx
pop di
pop si
pop es
pop ds
pop bp
retf 10
; Win16 EDITWORDBREAKPROC: far text, int start, int count, int action.
word_break:
push bp
mov bp,sp
push ds
push es
push si
push di
push bx
mov ds,ax
inc word [word_calls-data]
cmp word [bp+8],7
jne .bad
cmp word [bp+10],7
ja .bad
les di,[bp+12]
mov si,new_beta-data
mov cx,7
.text:
mov al,[es:di]
cmp al,[si]
jne .bad
inc si
inc di
loop .text
send button,0x400,0,0,0         ; nested USER16 query inside original EDIT
cmp ax,1
jne .bad
inc word [word_nested-data]
mov ax,[bp+6]
cmp ax,0
je .left
cmp ax,1
je .right
cmp ax,2
jne .bad
or word [word_actions-data],4
xor ax,ax
jmp .return
.left:
or word [word_actions-data],1
xor ax,ax
jmp .return
.right:
or word [word_actions-data],2
mov ax,7
jmp .return
.bad:
or word [errors-data],0x2000
xor ax,ax
.return:
xor dx,dx
pop bx
pop di
pop si
pop es
pop ds
pop bp
retf 10
code_end:
dw calls
%assign call_number 1
%rep calls
db 3,1
dw ..@call_%[call_number]-code+1,module_%[call_number],ordinal_%[call_number]
%assign call_number call_number+1
%endrep
align 16,db 0
data:
times 32 db 0
report: db 'CTL1'
phase: dw 0
errors: dw 0
created: dw 0
button_ok: dw 0
single_ok: dw 0
multi_ok: dw 0
list_ok: dw 0
combos_ok: dw 0
menus_ok: dw 0
destroyed: dw 0
leaving: dw 0
task: dw 0
word_calls: dw 0
word_nested: dw 0
word_actions: dw 0
scroll_ok: dw 0
drop_ok: dw 0
report_end:
client_rect: times 4 dw 0
click_x: dw 0
click_y: dw 0
instance: dw 0
saved_proc: dd 0
word_proc: dd 0
file: dw -1
null_window: dw 0
owner: dw 0
button: dw 0
single: dw 0
multi: dw 0
list: dw 0
combo_1: dw 0
combo_2: dw 0
combo_3: dw 0
menu: dw 0
popup: dw 0
button_name: db 'BUTTON',0
edit_name: db 'EDIT',0
list_name: db 'LISTBOX',0
combo_name: db 'COMBOBOX',0
invalid_dir: db '?:\T447MAP.INVALID',0
filename: db 'CTLPROBE.BIN',0
edit_handle: dw 0
edit_addr: dw 0
edit_updates: dw 0
edit_changes: dw 0
draw_state: dw 0
edit_seed: db 'KazPbX',0
edit_short: db 'ZazPb',0
edit_long: db 'ZazPbX',0
edit_y: db 'KazPbY',0
edit_long_y: db 'ZazPbY',0
hi: db 'Hi',0
long_text: times 256 db 'Q'
db 0
combo_list_name: db 'ComboLBox',0
empty: db 0
alpha: db 'Alpha',0
beta: db 'Beta',0
alpha_beta: db 'AlphaBeta',0
new_text: db 'New',0
new_beta: db 'NewBeta',0
two_lines: db 'one',13,10,'two',0
three: db 'three',0
three_lines: db 'three',13,10,'two',0
buffer: times 32 db 0
tabstops:
%assign tab 1
%rep 64
dw tab*4
%assign tab tab+1
%endrep
selection: times 64 dw 0
data_end:
align 16,db 0
image_end:
