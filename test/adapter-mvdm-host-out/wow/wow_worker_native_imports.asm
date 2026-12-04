; Strong x86 import-address cells for the combined executable fixture.
; The product imports these native USER32 APIs across its module boundary.
.386
.model flat
extern _wow_fixture_native_modal_a@20:proc
extern _wow_fixture_native_modal_w@20:proc
extern _wow_fixture_native_modeless_a@20:proc
extern _wow_fixture_native_unicode@4:proc
.data
public __imp__DialogBoxParamA@20
public __imp__DialogBoxIndirectParamW@20
__imp__DialogBoxParamA@20 dd _wow_fixture_native_modal_a@20
__imp__DialogBoxIndirectParamW@20 dd _wow_fixture_native_modal_w@20
public __imp__CreateDialogIndirectParamA@20
__imp__CreateDialogIndirectParamA@20 dd _wow_fixture_native_modeless_a@20
public __imp__IsWindowUnicode@4
__imp__IsWindowUnicode@4 dd _wow_fixture_native_unicode@4
end
