; Test-only DOS COM guest for the selected original video package.
; It enters the real INT 10h BIOS services supplied by the worker:
; AH=09h writes four attributed characters, then AH=06h scrolls their region.
; The DOS marker merely makes successful guest completion unambiguous in the
; captured Console transcript; it is not a substitute video provider.

bits 16
org 100h

start:
    mov ax, 3
    int 10h
    mov di, 24
    call text_probe
    mov ax, 1112h                ; 8x8 ROM font, 80x50
    xor bx, bx
    int 10h
    mov di, 49
    call text_probe
    mov ax, 3
    int 10h

    ; Put a visible, attributed cell run in a known text-mode rectangle.
    mov ah, 02h
    xor bh, bh
    mov dh, 10h
    mov dl, 3ch
    int 10h

    mov ah, 09h
    mov al, 'V'
    mov bl, 1fh
    mov cx, 0004h
    xor bh, bh
    int 10h

    mov bp, 1
    mov di, (10h * 80 + 3ch) * 2
    call check_run

    ; Scroll that exact rectangle up by one row, preserving the original
    ; BIOS service's source-selected text/video memory path.
    mov ax, 0601h
    mov bh, 1fh
    mov cx, 0f3ch
    mov dx, 103fh
    int 10h

    mov bp, 2
    mov di, (0fh * 80 + 3ch) * 2
    call check_run
    cmp word [es:(10h * 80 + 3ch) * 2], 1f20h
    jne failed

    ; A post-scroll marker emitted through the original video teletype path
    ; proves that the observed Console cells are not merely DOS stdout.
    mov ah, 02h
    xor bh, bh
    mov dh, 12h
    mov dl, 3ch
    int 10h
    mov si, video_marker
    mov cx, video_marker_end-video_marker
.write_marker:
    lodsb
    mov ah, 0eh
    xor bh, bh
    mov bl, 1fh
    int 10h
    loop .write_marker

    mov dx, completion
    mov ah, 09h
    int 21h
    mov ax, 4c00h
    int 21h

completion db 13,10,'S23_INT10_WRITER_OK$'
video_marker db 'S23I'
video_marker_end:

; Inspect each state synchronously. The scrolled run and teletype
; marker remain visible together in the final Console snapshot.
check_run:
    mov ax, 0b800h
    mov es, ax
    mov ax, 1f56h
    mov cx, 4
    cld
    repe scasw
    jne failed
    ret

; The cooked DOS path expands HT, BIOS teletype writes glyph 09h.
; Use actual page cells and cursor, not the completion marker, as the oracle.
text_probe:
    mov bp, di
    xor ax, ax
    mov es, ax
    cmp word [es:44ah], 80
    jne failed
    mov ax, di
    cmp [es:484h], al
    jne failed
    mov dh, al
    sub dh, 2
    xor dl, dl
    xor bh, bh
    mov ah, 2
    int 10h
    cld
    mov si, cooked
.dos:
    lodsb
    mov dl, al
    mov ah, 2
    int 21h
    cmp si, raw
    jb .dos
    ; A TAB at column 79 wrapped and scrolled. Start BIOS on the freed row.
    call check_cursor
    mov ax, 0b800h
    mov es, ax
    imul di, di, 160
    cmp byte [es:di-480+16], 'A'
    jne failed
    cmp byte [es:di-320+16], 'B'
    jne failed
    cmp byte [es:di-160+156], 'C'
    jne failed
    cmp byte [es:di-160+158], ' '
    jne failed
.bios:
    lodsb
    mov ah, 0eh
    xor bx, bx
    int 10h
    cmp si, raw_end
    jb .bios
    cmp byte [es:di-160], 9
    jne failed
    cmp byte [es:di-160+14], 9
    jne failed
    cmp byte [es:di-160+158], 9
    jne failed
    cmp byte [es:di], ' '
    jne failed
check_cursor:
    mov ah, 3
    xor bh, bh
    int 10h
    mov ax, bp
    cmp dh, al
    jne failed
    test dl, dl
    jnz failed
    ret
failed:
    mov ax, bp
    mov ah, 4ch
    int 21h

cooked db 13,9,'A',13,10,'1234567',9,'B',13,10
    times 79 db 'C'
    db 9
raw db 9,'123456',9
    times 71 db '.'
    db 9
raw_end:
