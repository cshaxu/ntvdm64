; Independently generated SMF0: two sustained notes near 500/1000Hz.
; B4/B5 calibrated for Windows GM ocarina samples, bend range two semitones.
db 'MThd',0,0,0,6,0,0,0,1,1,0e0h
db 'MTrk'
db ((track_end-track)>>24)&255,((track_end-track)>>16)&255
db ((track_end-track)>>8)&255,(track_end-track)&255
track:
db 0,0ffh,51h,3,7,0a1h,20h       ; 500000us per quarter
db 0,0b0h,101,0,0,0b0h,100,0     ; pitch bend range RPN
db 0,0b0h,6,2,0,0b0h,38,0
db 0,0b0h,7,127,0,0b0h,11,127
db 0,0c0h,79                     ; ocarina: steady fundamental
db 0,0e0h,0,70                   ; bend=8960
db 0,90h,71,100
db 87h,40h,80h,71,0              ; 960 ticks = one second
db 60h,90h,83,100                ; 100ms gap
db 87h,40h,80h,83,0
db 60h,0b0h,123,0
db 0,0ffh,2fh,0
track_end:
