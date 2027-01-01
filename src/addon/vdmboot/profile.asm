cpu 386
; STDPIF and a terminal PIFEX header. No NT extension, so the worker
; selects its own default CONFIG.NT and AUTOEXEC.NT in either installation.
    db 0,0                          ; legacy profile without checksum
    db 'VDMBOOT'
    times 32-($-$$) db 0
    dw 0,0                          ; memory defaults
    db 'VDMBOOT.COM',0
    times 99-($-$$) db 0
    db 10h                          ; close on exit
    times 369-($-$$) db 0           ; inherit working directory and arguments
    db 'MICROSOFT PIFEX',0
    dw 0ffffh,0,369
