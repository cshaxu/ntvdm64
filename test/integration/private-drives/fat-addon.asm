; CONFIG.NT device entry for the independent FAT VDD bridge.
%define FATADD_SYS
%define ENABLE_FAT_VDD
%define VIRTUAL_DOS_BOOT
%define VIRTUAL_BOOT_METADATA
%include "test/integration/private-drives/int13-addon.asm"
