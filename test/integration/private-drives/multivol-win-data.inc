mv_marker db 'C:\MARKER.TXT',0
mv_result db 'C:\MULTIPM.TXT',0
mv_record db 'WIN95 PM C=80 D=81 FILE=FAT BOOT=PRIVATE',13,10
db 'INDICATOR_SYNC='
mv_synced db '0',13,10
mv_record_end:
mv_indicator db 'Indicator',0
mv_file dw 0
mv_byte db 0
mv_letter db 2
mv_disk db 80h
mv_selector dw 0
mv_segment dw 0
mv_regs times 50 db 0
mv_lba dw 0
mv_data_lba dw 0
mv_sectors_per_cluster dw 0
mv_short db 'MARKER  TXT'
