# S26 file91: chartran.c

Source review, cached build, dual publication and targeted acceptance complete; [P44 receipt](p44-result.json).
XP blob94f249e87adcc8d0edf60cc753eab8cac18ad173.
Nonexcluded13points/28lines ->1point/16lines (-12/-12).
Raw20points/166lines includes11 original excluded arms. All arms match;
unresolved0. Retained original code diagnostic mappings have0 mismatches.

The active XP conversion function bodies are retained unchanged. Restoring the
original excluded-arm extent removes12 redundant numeric line resets without
changing any active statement, conditional selection, binding or ABI. Diagnostic
mapping is a verification requirement, not justification for retaining a diff.

## Remaining X08142: native counted-string boundary

The16-line insertion contains two interface includes, three layout assertions,
wow_original_text_capture and its diagnostic mapping. The original LARGE_STRING
is12 bytes with its pointer at offset8. The native text descriptor is16 bytes,
with an additional upper pointer word. Passing the original record directly
would allow the native consumer to read past its12-byte extent. The conversion
copies length, packed capacity/ANSI flag and pointer, explicitly zeroing the
upper word; it neither allocates nor retains the source.

Production registration is in
tools/build/wow32/templates/wow32-dll-entry-bridge.c: DLL process attachment binds
this provider before controls use it. B wow_edit_native_bindings.c rejects a
null or different replacement provider and invokes it synchronously into a
stack descriptor before the native text call. Dialog creation uses the same
provider. The provider has DLL code lifetime, no captured context and no
asynchronous ownership. C retains interpretation of its original private record;
B uses the explicit native descriptor. Moving that interpretation into B would
reintroduce a private C layout dependency rather than remove the adaptation.

Existing wow_control_string_fixture.c descriptor_contract checks both ANSI flag
values, maximum capacity, pointer upper-word initialization, preservation of
LastError/source and registration. The native-dialog fixture separately places
the original title record at a guarded page end. These are existing coverage,
not a claim of a fresh P44 execution. P44 executed the existing character fixture and real SOL Options successfully.

No second conversion loop or lifecycle mechanism is introduced. This single
bounded layout translation remains pending owner disposition. No function or
declaration omission in the active original branches remains to restore.

Evidence: build/t485-s26/p44/chartran.original.c, chartran.before.c,
register-before.json, mechanical-check.json and candidate1-census. Original
bytes come from the fixed XP SP1 Git object; guest files are unchanged.
