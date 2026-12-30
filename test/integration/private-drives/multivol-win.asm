; Independent protected-mode Win16 witness using DPMI real-mode disk calls.
%include "src/addon/test/dos/private-drives/multivol-bpb.inc"
%define EDITOR_WINDOWS95 1
%define W31_EDITOR_ACTIONS "test/integration/private-drives/multivol-win-actions.inc"
%define W31_EDITOR_DATA "test/integration/private-drives/multivol-win-data.inc"
%include "src/addon/test/win16/ntvdm64-386/win31_startup_contract.asm"
