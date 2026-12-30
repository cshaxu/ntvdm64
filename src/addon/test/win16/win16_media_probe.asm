; Independently authored NE acceptance witness; not replacement guest media.
; Original MMSYSTEM public ordinals; independent enumeration/query/error probe.
; Uses quiet 500 Hz then 1000 Hz unsigned 8-bit PCM, 360 ms each.
; No input capture, driver installation or settings mutation.

; The same task receives the local periodic callbacks while the first header
; plays. Keep the wave deadline measured from submission, independent of the
; three timer intervals. A failed submission cannot satisfy the combined test.

%define PLAYBACK 1

%macro queue_wave 0
api 3,401
mov [waveout-data],ax
api 3,501
mov [wavein-data],ax
api 3,201
mov [midiout-data],ax
api 3,301
mov [midiin-data],ax
push ds
push word wavehandle-data
push word 0xffff
push ds
push word format-data
push word 0
push word 0
push word 0
push word 0
push word 0
push word 1
api 3,404
mov [wavequery-data],ax
push ds
push word wavehandle-data
push word 0x7fff
push ds
push word format-data
push word 0
push word 0
push word 0
push word 0
push word 0
push word 1
api 3,404
mov [wavebad-data],ax
push ds
push word midihandle-data
push word 0x7fff
push word 0
push word 0
push word 0
push word 0
push word 0
push word 0
api 3,204
mov [midibad-data],ax
push word 0xfffe
push word 0x0804
push word 0
push word 0
push word 0
push word 0
api 3,701
mov [mcibad-data],ax
push word 0
push word [mcibad-data]
push ds
push word error_text-data
push word 64
api 3,706
mov [mcitext-data],ax
cmp word [wavequery-data],0
jne .wave_end
mov ax,ds
mov [header+2-data],ax
push ds
push word livehandle-data
push word 0xffff
push ds
push word format-data
push word 0
push word 0
push word 0
push word 0
push word 0
push word 0
api 3,404
mov [opened-data],ax
test ax,ax
jnz .wave_end
push word [livehandle-data]
push ds
push word header-data
push word 32
api 3,406
mov [prepared-data],ax
test ax,ax
jnz .wave_reset
push word [livehandle-data]
push ds
push word header-data
push word 32
api 3,408
mov [written-data],ax
test ax,ax
jnz .wave_reset
api 2,13
mov [wave_tick-data],ax
%endmacro

%macro sample_wave 0
.wave_poll:
api 1,29
test word [header+16-data],1
jnz .wave_done
api 2,13
sub ax,[wave_tick-data]
cmp ax,2000
jb .wave_poll
.wave_done:
mov ax,[header+16-data]
mov [completion_flags-data],ax
%endmacro

%macro finish_wave 0
; Queue a second buffer while paused, so busy close/unprepare are deterministic.
push word [livehandle-data]
api 3,409
mov [paused-data],ax
test ax,ax
jnz .wave_reset
push word [livehandle-data]
push ds
push word header-data
push word 32
api 3,408
mov [requeued-data],ax
test ax,ax
jnz .wave_reset
mov ax,[header+16-data]
mov [pending_flags-data],ax
push word [livehandle-data]
api 3,405
mov [busy_close-data],ax
push word [livehandle-data]
push ds
push word header-data
push word 32
api 3,407
mov [busy_unprepare-data],ax
push word [livehandle-data]
api 3,410
mov [restarted-data],ax
.wave_reset:
push word [livehandle-data]
api 3,411
mov [reset_result-data],ax
api 2,13
mov [wave_tick-data],ax
.reset_poll:
api 1,29
test word [header+16-data],1
jnz .reset_done
api 2,13
sub ax,[wave_tick-data]
cmp ax,2000
jb .reset_poll
.reset_done:
mov ax,[header+16-data]
mov [reset_flags-data],ax
push word [livehandle-data]
push ds
push word header-data
push word 32
api 3,407
mov [unprepared-data],ax
push word [livehandle-data]
api 3,405
mov [closed-data],ax
test ax,ax
jnz .wave_end
; A fresh open/close after reset must not inherit the old queued header.
push ds
push word livehandle-data
push word 0xffff
push ds
push word format-data
push word 0
push word 0
push word 0
push word 0
push word 0
push word 0
api 3,404
mov [reopened-data],ax
test ax,ax
jnz .wave_end
push word [livehandle-data]
api 3,405
mov [reclosed-data],ax
.wave_end:
cmp word [midiout-data],0
je .midi_end
push ds
push word midi_live-data
push word 0
push word 0
push word 0
push word 0
push word 0
push word 0
push word 0
api 3,204
mov [midi_opened-data],ax
test ax,ax
jnz .midi_end
push word [midi_live-data]
api 3,205
mov [midi_closed-data],ax
.midi_end:
mov ax,ds
mov [mci_parms+10-data],ax
mov [mci_parms+14-data],ax
push word 0
push word 0x0803
push word 0
push word 0x2200
push ds
push word mci_parms-data
api 3,701
mov [mci_opened-data],ax
mov [mci_opened+2-data],dx
or ax,dx
jnz .mci_end
mov ax,[mci_parms+4-data]
mov [mci_device-data],ax
push ax
push word 0x0804
push word 0
push word 0
push word 0
push word 0
api 3,701
mov [mci_closed-data],ax
mov [mci_closed+2-data],dx
.mci_end:
%endmacro

%macro media_result 0
db 'MED1'
waveout: dw 0xffff
wavein: dw 0xffff
midiout: dw 0xffff
midiin: dw 0xffff
wavequery: dw 0xffff
wavebad: dw 0xffff
midibad: dw 0xffff
mcibad: dw 0xffff
mcitext: dw 0xffff
wavehandle: dw 0
midihandle: dw 0
error_text: times 66 db 0xa5
opened: dw 0xffff
prepared: dw 0xffff
written: dw 0xffff
completion_flags: dw 0xffff
reset_result: dw 0xffff
unprepared: dw 0xffff
closed: dw 0xffff
livehandle: dw 0
midi_opened: dw 0xffff
midi_closed: dw 0xffff
midi_live: dw 0
mci_opened: dd 0xffffffff
mci_closed: dd 0xffffffff
mci_device: dw 0
paused: dw 0xffff
requeued: dw 0xffff
pending_flags: dw 0xffff
busy_close: dw 0xffff
busy_unprepare: dw 0xffff
restarted: dw 0xffff
reset_flags: dw 0xffff
reopened: dw 0xffff
reclosed: dw 0xffff
%endmacro

%macro media_data 0
mci_parms: dd 0
dw 0,0
dw mci_type-data,0
dw mci_file-data,0
dd 0
mci_type: db 'waveaudio',0
mci_file: db 'T478.WAV',0
header: dw tone-data,0
dd tone_end-tone,0,0,0,0,0,0
; Leave two complete 100 ms analysis windows even at an unaligned start.
tone:
%rep 180
times 8 db 0x90
times 8 db 0x70
%endrep
%rep 360
times 4 db 0x90
times 4 db 0x70
%endrep
tone_end:
wave_tick: dw 0
format: dw 1,1
dd 8000,8000
dw 1,8
%endmacro

%include "src/addon/test/win16/win16_multimedia_timer_probe.asm"
