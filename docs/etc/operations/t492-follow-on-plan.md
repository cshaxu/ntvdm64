# T492 follow-on execution plan

S1 through S5 are closed. [Current](../../states/CURRENT.md) owns the
active S6 DOS re-entry packet. On S6 closure, execute the component rename
as S7, then the C1 host-API binding cleanup as S8.

## S7 Rename the early Windows PE hook and multitasking VxD

- Rename `src/addon/pehkw101-exe` to `src/addon/pehook16-exe` and release
  `pehook16.exe`. Rename `src/addon/ntvdm64-386` to `src/addon/multitsk-386`
  and release `multitsk.386`.
- Update addon targets and selectors, release names and manifest hashes,
  live build and test inputs, and current component documentation.
  Preserve historical receipts as evidence for their original releases.
- Update APPLY, SETUP, WIN and applicable UNAPPLY paths for Win1.01/2.03
  and Win3.0/3.1/95. Check startup registration and installer driver lists.
  On reapply, replace old managed startup and driver entries so that only
  one component loads. Preserve unrelated profile entries and existing
  backup and rollback behavior. Keep the guest-host protocol, VxD device
  identity and launch behavior intact.
- Build the two addons and verify package contents and manifest identity.
  Verify both Win1.01/2.03 load the renamed PE hook and launch a host GUI
  application. Verify Win3.0/3.1 enhanced and Win95 driver-on and driver-off
  controls, including existing-install reapply and supported cleanup.
  Publish the addons to `assets/release` and keep the setup entry points in
  `tools`. Follow the project addon-only delivery and S-closure gates.
  Target zero non-excluded mirror diff and preserve original guest inputs.

## S8 Use host APIs for eligible C1 call sites

For each candidate, record the production caller, effective provider,
guest-to-host argument translation and observable behavior. Use the
current x86/x64 product objects, link maps and imports to establish
which provider each caller actually uses. Compare the original contract
with the host API before switching any binding.

| Order | Candidate | Review and acceptance |
| --- | --- | --- |
| 1 | [LoadImageA (line 1138)](../../../src/non-mvdm/windows/core/ntuser/client/clres.c) | Check the [Win16 LoadImage thunk (line 480)](../../../src/mvdm-host/wow32/wutbl2.h). Bind the host call to USER32 if native module handles, integer resource IDs, ANSI names, flags, failures and handle conversion agree. Keep the separate WOW bitmap path for Win16 resource bytes. |
| 2 | [DrawTextExA (line 172)](../../../src/mvdm-host/wow32/win95.c) | Follow the already native DrawTextA binding where equivalent. Compare ANSI and DBCS behavior, code page choice, DT_MODIFYSTRING, empty input, rectangle sizing and uiLengthDrawn through the Win16 thunk. |
| 3 | [SoftPC timer (line 357)](../../../src/mvdm-host/softpc.new/host/src/nt_timer.c) and [memory fill (line 120)](../../../src/mvdm-host/softpc.new/host/src/copy_fnc.c) | Check NTDLL bindings for RtlExtendedLargeIntegerDivide, RtlExtendedIntegerMultiply and RtlFillMemoryUlong. Verify the x86 ABI, signed arithmetic, remainder, divide-by-zero behavior, alignment and tail bytes. Check the rest of both assembler objects for real production consumers before changing link inputs. |

Treat GetBinaryTypeW as the reference pattern. Recheck its provider
after S6 and carry forward the delivered result. Review remaining C1
same-name exports in file order. Record already-native, unreferenced,
equivalent and compatibility-specific paths with their evidence.
Keep original mirror source where a caller or build-binding change
suffices. Preserve guest resource, control, CSR, environment and thread
state semantics and published ABIs. Use the existing host import or
adapter boundary and avoid a second implementation.

Target zero added non-excluded mirror points and lines. If a mirror
edit is required, record its measured delta and follow the existing
approval rules. No original guest changes. For each production batch,
run cached full compilation, publish the coherent package, run targeted
tests against it, commit and push. Follow the existing Full gate at ten
production files or S closure. Report the APIs switched, actual import
providers, verified behaviors, retained paths and mirror delta.
