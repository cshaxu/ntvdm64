segment _LDATA public align=16 class=DATA use32
global w9xlfn_ddb
w9xlfn_ddb:
 dd 0
 dw 300h,7fe4h
 db 0,1
 dw 0
 db 'LFNCMP95'
 dd 010000000h
 dd control,0,0,0,0,0,0,0
callback21 dd 0
old21cs dw 0
old21ip dd 0
previous_pm dd 0
path_buffer dd 0
cwd_offset dd 0
stats:
 dd 314e464ch
ready dd 0
requests dd 0
successes dd 0
failures dd 0
reentries dd 0
busy dd 0
last_ax dd 0
last_cf dd 0
dos_entry dd 0
operation dd 0
is_direct dd 0
classic_ax dd 0
classic_cx dw 0
align 4
path_index dd 0
client_offset dd 0
client_extent dd 260
client_write dd 0
client_selector dw 0
align 4
volume_capacity dd 0
client_binary dd 0
client_unicode dd 0
output_extent dd 260
output_charset dd 0
conversion_flags dd 0
force_oem dd 0
request_mutex dd 0
dos_original dd 0
v86_open dd 0

%ifdef LFNCMP95_TEST_GATE
test_armed dd 0
trace_current dd 0
trace times 6144 db 0
chain_count dd 0
chain_codes times 128 dd 0
error_frame times 80 db 0
%endif

jft_entry dd 0
jft_previous_int dd 0
jft_instance dd 0,0,0,0,200h
