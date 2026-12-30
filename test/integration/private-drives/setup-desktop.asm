; Reuse the real Win16 shell/window witness, leaving Windows running for
; independent inspection of its desktop and original Setup completion log.
%define EDITOR_WINDOWS95 1
%define W31_DESKTOP_WINDOW 1
%define W31_EDITOR_ACTIONS "test/integration/private-drives/setup-desktop-hold.inc"
%include "src/addon/test/win16/ntvdm64-386/win31_startup_contract.asm"
