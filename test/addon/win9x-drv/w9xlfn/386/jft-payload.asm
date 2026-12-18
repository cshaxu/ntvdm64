org 10000h
%include "w9xlfn.asm"
segment _LTEXT
prior:
 int 20h
 dd 1ffffh
 ret
segment _LDATA
dd jft_dos_exit,jft_entry,jft_previous_int,prior
dd initialize,ready,jft_instance,dos_original
