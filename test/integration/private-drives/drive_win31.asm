; Reuse the authored Win16 boot/shutdown witness and its relocation table.
%define W31_EDITOR_ACTIONS "test/integration/private-drives/win31_actions.inc"
%define W31_EDITOR_DATA "test/integration/private-drives/win31_data.inc"
%include "src/addon/test/win16/ntvdm64-386/win31_startup_contract.asm"
