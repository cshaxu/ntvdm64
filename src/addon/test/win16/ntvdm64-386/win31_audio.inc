; Independent MCI playback witness shared by real Win3.1 and Win95 probes.
; First argument selects WAV (0) or MIDI (1). Second names the case files.
%macro audio_call 2
 mov word [sound_phase-data],%2
 api 2,13
 mov [sound_begin-data],ax
 mov [sound_begin+2-data],dx
 push ds
 push word %1-data
 times 4 push word 0
 api 3,702                         ; mciSendString
 mov [sound_result-data],ax
 mov [sound_result+2-data],dx
 api 2,13
 mov [sound_end-data],ax
 mov [sound_end+2-data],dx
 push word [sound_log_handle-data]
 push ds
 push word sound_record-data
 push word 20
 api 1,86                          ; _lwrite
 cmp ax,20
 jne fatal
 mov ax,[sound_result-data]
 or ax,[sound_result+2-data]
%endmacro

%macro audio_marker 1
 push ds
 push word %1-data
 push word 0
 api 1,83
 cmp ax,-1
 je fatal
 push ax
 api 1,81
%endmacro

%macro audio_actions 2
 ; On 3.1 wait only for the recorder.
%if EDITOR_BOOT9X
 ; Keep the Win9x startup sound settling interval.
 api 2,13
 mov [sound_tick-data],ax
%%settle:
 api 1,29
 api 2,13
 sub ax,[sound_tick-data]
 cmp ax,5000
 jb %%settle
%endif
 audio_marker %2 %+ _start
 api 2,13                          ; GetTickCount
 mov [sound_tick-data],ax
%%wait:
 api 1,29                          ; Yield
 push ds
 push word %2 %+ _ready-data
 push word 0
 api 1,85
 cmp ax,-1
 jne %%ready
 api 2,13
 sub ax,[sound_tick-data]
 cmp ax,10000
 jb %%wait
 jmp fatal
%%ready:
 push ax
 api 1,81
%if %1
 ; Record the actual guest's mapper and device capabilities, not host guesses.
 push ds
 push word sound_devices-data
 push word 0
 api 1,83
 cmp ax,-1
 je fatal
 mov [sound_device_log-data],ax
 api 3,201                      ; midiOutGetNumDevs
 cmp ax,32
 ja fatal
 mov [sound_device_count-data],ax
 mov word [sound_device_id-data],-1
%%devices:
 push ds
 pop es
 mov di,sound_device_caps-data
 xor ax,ax
 mov cx,50
 cld
 rep stosb
 push word [sound_device_id-data]
 push ds
 push word sound_device_caps-data
 push word 50                   ; Win16 VERSION is WORD, unlike Win32 DWORD
 api 3,202                      ; midiOutGetDevCaps
 mov [sound_device_result-data],ax
 push word [sound_device_log-data]
 push ds
 push word sound_device_id-data
 push word 54
 api 1,86
 cmp ax,54
 jne fatal
 inc word [sound_device_id-data]
 mov ax,[sound_device_id-data]
 cmp ax,[sound_device_count-data]
 jb %%devices
 push word [sound_device_log-data]
 api 1,81
 ; Optional isolated diagnostic selects a port without changing MIDI Mapper.
 push ds
 push word sound_port_file-data
 push word 0
 api 1,85
 cmp ax,-1
 je %%default_port
 mov [sound_device_log-data],ax
 push ax
 push ds
 push word sound_port_command-data
 push word 31
 api 1,82                       ; _lread
 cmp ax,31
 jae fatal
 mov bx,ax
 mov byte [sound_port_command-data+bx],0
 push word [sound_device_log-data]
 api 1,81
%%default_port:
 push ds
 push word sound_helper-data
 push word 0
 api 1,166                      ; WinExec independent warning observer
 cmp ax,32
 jb fatal
%endif
 push ds
 push word %2 %+ _log-data
 push word 0
 api 1,83
 cmp ax,-1
 je fatal
 mov [sound_log_handle-data],ax
 mov word [sound_round-data],1
%%round:
 audio_call %2 %+ _open,1
 jnz %%failed
%if %1
 cmp byte [sound_port_command-data],0
 je %%mapper
 audio_call sound_port_command,6
 jnz %%failed
%%mapper:
%endif
 audio_call sound_seek,2
 jnz %%failed
 audio_call sound_play,3
 jnz %%failed
 audio_call sound_close,4
 jnz %%failed
 inc word [sound_round-data]
 cmp word [sound_round-data],2
 jbe %%round
 push word [sound_log_handle-data]
 api 1,81
 jmp %%done
%%failed:
 ; Retain the failed operation in the log, close any opened alias, then let
 ; the normal Windows shutdown witness finish. The runner rejects the log.
 audio_call sound_close,5
 push word [sound_log_handle-data]
 api 1,81
%%done:
%if %1
 audio_marker sound_helper_done
%endif
%endmacro

%macro audio_files 3
%2 %+ _start: db W31_INSTALL,'\',%3,'SNDACT.BIN',0
%2 %+ _ready: db W31_INSTALL,'\',%3,'SNDRDY.BIN',0
%2 %+ _log: db W31_INSTALL,'\',%3,'MCI.BIN',0
%if %1
%2 %+ _open: db 'open ',W31_INSTALL,'\AUDIO.MID type sequencer alias probe',0
%else
%2 %+ _open: db 'open ',W31_INSTALL,'\AUDIO.WAV type waveaudio alias probe',0
%endif
%endmacro

%macro audio_data 0
sound_log_handle: dw 0
sound_tick: dw 0
sound_record: db 'MCI2'
sound_round: dw 0
sound_phase: dw 0
sound_result: dd 0
sound_begin: dd 0
sound_end: dd 0
sound_helper: db W31_INSTALL,'\MIDIOK.EXE',0
%ifdef W31_AUDIO_TASK
playback_done: db W31_INSTALL,'\PLAY.END',0
%endif
sound_helper_done: db W31_INSTALL,'\MIDIACK.END',0
%if W31_AUDIO
sound_devices: db W31_INSTALL,'\MIDIDEV.BIN',0
sound_device_log: dw 0
sound_device_count: dw 0
sound_device_id: dw 0
sound_device_result: dw 0
sound_device_caps: times 50 db 0
sound_port_file: db W31_INSTALL,'\MIDIPORT.CMD',0
sound_port_command: times 32 db 0
%endif
sound_seek: db 'seek probe to start',0
sound_play: db 'play probe wait',0
sound_close: db 'close probe',0
%endmacro
