# T492 follow-on execution plan

S1 through S11 are closed. [Current](../../states/CURRENT.md) records the
owner-directed admission of S12. S8 delivered the unit phase and initial
integration consolidation. The owner assigned the remaining integration
restructuring and unfiltered Full timing obligation to S13.

## S7 Preserve the window across temporary DOS graphics-buffer release

Closed by [final-package acceptance](../evidence/t492-s1/s7-window-continuity.md):
Full 36/36, window continuity, input retirement and failure cleanup passed.

Use isolated copies for Windows 3.1 and the host package. Correlate physical
window visibility with graphics retirement, binding changes, resize, and real
Console return. Retain the original buffer and input ownership contracts.
Verify DOS and native launches, DOSONLY controls, real display transitions,
ordered input retirement, and failure or cancellation cleanup.

## S8 Delivered test consolidation and timing baseline

The [initial coverage and timing record](../evidence/t492-s8/audit.md#final-verification-and-closure)
is the rework baseline. Complete unit ownership and assertion cleanup first.
Then re-evaluate each Full gate's coverage and priority and demonstrate the
unfiltered suite in at most 600 seconds end to end.

Owner expansion: audit all unit and integration tests in directory/file
order, not only the current Full gates. Register purpose, real callers,
unique assertions, environment dependencies and retain/merge/remove/reclassify
disposition. Auxiliary files are not separate cases. Deterministic provider
contracts should be unit tests; end-to-end and host-environment acceptance
belong to integration. Add integration coverage only for an evidenced gap.

Prefer one guest process for compatible Win95 or Win31 scenarios, with
per-scenario readiness, cleanup/reset and receipts. Do not merge incompatible
boot/driver profiles or eliminate independent startup, exit, failure and
isolation coverage. An invalidated shared environment must not manufacture
passing results for the scenarios that follow.

The latest comparison baseline is the exact S7 package and
[36-gate receipt](../evidence/t492-s1/s7-final-verification.json).

The retained [S6 Full receipt](../evidence/t492-s1/s6-full-verification.json)
reports 36 passing gates and 30m 53s of summed gate time. The ten slowest
account for 21m 13s (69%). FATADD takes 174.5s, compat95-version 139.4s,
Win95 desktop startup 135.9s, guest-audio 132.4s, and Win95 WAV and MIDI
130.98s and 129.53s. The outer cleanup timer totals only 4.5s and does
not measure teardown inside child runners.

Start with these gates using the existing logs and
[Full runner](../../../tools/audit/Invoke-ProductVerification.mjs).
Measure end-to-end wall clock and separate fixture builds, package and
guest staging, guest boot, readiness or polling, assertions, and teardown.
Measure repeated setup before combining cases. Determine where a read-only
prepared input can be shared and where a test needs a fresh guest or
package identity. Prioritize the largest measured savings.

Implement proven test-tool changes first. Reuse preparation with verified
input identity and use observable readiness when it replaces a fixed wait.
Parallelize only when workers, mutable fixtures, build outputs, desktops
and audio endpoints are independently owned. Preserve all existing
necessary behavior coverage, live execution and failure reporting. The owner
permits reducing duplicate gate counts with an explicit coverage mapping. Verify
changed gates individually. Compare the final Full run with the retained
baseline on equivalent inputs and record wall time, each affected gate,
setup cost, and coverage. On unchanged inputs, retry failed or unexecuted
gates only. Report any remaining bottlenecks with measured costs.

## S10 Use host APIs for eligible C1 call sites

For each candidate, record the production caller, effective provider,
guest-to-host argument translation and observable behavior. Use the
current x86/x64 product objects, link maps and imports to establish
which provider each caller actually uses. Compare the original contract
with the host API before switching any binding.

| Order | Candidate | Review and acceptance |
| --- | --- | --- |
| 1 | [LoadImageA (line 1138)](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/non-mvdm/windows/core/ntuser/client/clres.c) | Check the [Win16 LoadImage thunk (line 480)](../../../src/mvdm-host/wow32/wutbl2.h). Bind the host call to USER32 if native module handles, integer resource IDs, ANSI names, flags, failures and handle conversion agree. Keep the separate WOW bitmap path for Win16 resource bytes. |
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

### Initial provider audit

| Candidate | Actual provider and disposition |
| --- | --- |
| LoadImageA | The generated import-thunk entry 122 currently resolves to `clres.c.obj`. Its ANSI body converts via CP_ACP and calls USER32 LoadImageW. A host-only x86 comparison of native A/W matched integer and named synthetic bitmap resources, resizing, shared mode, missing-resource error 1814 and file loading. A build-only spelling experiment redirected the entry to USER32 LoadImageA, changed the published decorated WOW32 export, and was reverted. Win16 bitmap and dialog resource consumers still require the original clres object. |
| DrawTextExA | Retain the Win16 WU32DrawTextEx binding. It maps the guest string, passes the guest character count, and returns `uiLengthDrawn`. The original ANSI body takes the HDC code page, calls the original formatter and bounds the conversion back to guest storage. The installed x86 USER32 matched the expected write bound in the ASCII cases tested. That comparison does not establish DBCS, layout or writeback equivalence across the thunk. The published WOW32 also exports `_DrawTextExA@24` at ordinal 15 and the original text object supplies other reached operations. |
| RTL arithmetic and fill | The NTVDM map previously selected the two original x86 RTL assembler objects. Relinking the same product objects with those members omitted succeeded and bound RtlExtendedLargeIntegerDivide, RtlExtendedIntegerMultiply and RtlFillMemoryUlong to NTDLL. The original and native x86 implementations agree on the tested quotient/remainder, signed multiply, divide-by-zero and byte-fill cases. The worker archive now selects only the original environment and error objects. The comparison fixture still links the two original assembler objects directly. |

The RTL reduction removes two objects totaling 4,536 bytes from the worker
archive inputs and does not edit the mirrors. Published NTVDM is 2,407,936
bytes, down 1,536 bytes from the prior 2,409,472-byte image. Package
`072A06B4-91F0-4023-954E-D83A35BBD23D` matches all 26 image hashes across
both publication destinations. The worker's final link map identifies
NTDLL as the provider of each of the three reached RTL symbols.
Receipts are under `build/t492-s10`.

Cached full compilation and the worker's TIB ownership check passed.
The 561 mandatory unit executions and export-ordinal gate passed against
the published package. DOS4GW is outside the Product gate selection, so
the standalone DOS4GW integration entry ran on the same published
manifest. It verified the 640×400 NESticle menu, Escape dismissal and
restoration to the original menu image. No Full suite pass is claimed.

The same-name census joins current product maps with eight installed
x86 system DLL export tables. It records 44 map matches for 33 distinct
spellings across 11 source identities. Object basenames shared across source
files require disambiguation by the build graph. The file dispositions below
account for all 33 spellings. The original RTL assembler inputs removed in
P1 were evaluated separately.

| Source and reached spellings | Evidence and disposition |
| --- | --- |
| `base/ntos/rtl/environ.c`: RtlCreateEnvironment, RtlDestroyEnvironment, RtlSetEnvironmentVariable | Retain the environment family. The x86 worker and both launcher builds select the original block allocator and mutators. Clone and implicit-block operations use the private process-parameter environment under its lock. The local objects also supply the companion query/set paths. Exchanging a subset would change the PEB or block ownership contract. |
| `base/ntos/rtl/error.c`: RtlNtStatusToDosError | Retain. Eight linked image maps select the original entry. It updates the project's thread-local NT status, which the native call would store in the host TEB. The x86 host lookup also differed on four of 835 original mapping entries. For example, `STATUS_NO_SUCH_DEVICE` maps to 2 in the original table and 433 in the installed NTDLL. WOW32 consumes the worker's existing export. |
| `base/win32/client/vdm.c`: BaseIsDosApplication | Run16 and the x86 worker already import KERNEL32 GetBinaryTypeW through the shared lib-win32 classifier. The x64 hook map separately shows `OpenNtBaseGetBinaryTypeW` and its local helper. That helper accepts a UNICODE_STRING plus the section result and classifies suffixes at the original decision point. Retain that hook binding under its existing admission and force-DOS semantics. |
| `windows/core/ntuser/client/clres.c`: CreateDialogIndirectParamA/AorW/W, CreateDialogParamA/W, CreateIconFromResource, DialogBoxIndirectParamA/W, DialogBoxParamA/W, LoadBitmapA, LoadImageA | Retain. The dialog variants funnel into the selected InternalCreateDialog or InternalDialogBox flow and carry the guest resource/template and callback contract. The icon and bitmap resource paths work with legacy resource bytes and conversion helpers. LoadImageA is already backed by the native W API, with a WOW32 export at ordinal 23. See the binding experiment above. |
| `windows/core/ntuser/client/drawtext.c`: DrawTextExA, DrawTextW, GetTabbedTextExtentW, TabbedTextOutW, UserLpkPSMTextOut, UserLpkTabbedTextOut | Retain the client object. The original wrapper and tabbed operations share the formatter, the LPK function-pointer interfaces and the original text conversion. The WOW32 map distinguishes the native DrawTextA/DrawTextExW imports from the local drawtext family. A direct replacement solely for the ANSI thunk would leave this object in the graph and require separate proof of the exported ABI and writing behavior. |
| `windows/core/ntuser/client/editec.c`: EditWndProc | Retain. The local procedure accepts the original PWND and dispatches through the selected single- and multi-line edit state. A native window-procedure export cannot consume that object graph. |
| `windows/core/ntuser/client/mngrayc.c`: DrawStateA, DrawStateW | Retain. The W body and the original DrawStateW alias share one address in WOW32; both A and W decorated exports remain published. The client draw-state projection also supplies the selected drawing and callback helpers. |
| `windows/core/ntuser/client/winmgrc.c`: GetAppCompatFlags, GetAppCompatFlags2, IsWindowUnicode | Retain. These bodies read the guest-sensitive application/thread flags and the ANSI-procedure bit of the project's window view. USER32 queries the host context. IsWindowUnicode is also a published WOW32 export. |
| `windows/core/ntuser/rtl/chartran.c`: MBToWCSEx, WCSToMBEx | Retain. Reached WOW resource, edit and text code uses the original sentinel counts, code-page selection and allocation/writeback contract. The private same-name system exports are insufficient to replace the selected C1 conversion family. |
| `windows/core/ntuser/rtl/draw.c`: DrawFrame | Retain the RTL body. Buttons, edit controls and their peers call the rectangle/thickness/brush helper. The WOW DrawFrameControl thunk already calls the different public USER32 DrawFrameControl ABI. |
| `windows/core/ntuser/rtl/winmgr.c`: GetTopLevelWindow | Retain. The dialog manager passes a PWND and the body follows rebased parent pointers within the original window graph. The host window API cannot return that object. |

The x86 API comparison is recorded under `build/t492-s10` in
`native-provider-probe.c` and `native-resource-probe-x86.txt`. This is a
host API check, separate from the product gates. The provider audit adds
zero mirror points and lines. P1 is the production footprint change.

### S10 closure

The cached full build and dual publication for P1 are the final product
inputs. Both destinations matched all 13 recorded image hashes before
the closure run. [Full verification](../evidence/t492-s1/s10-full-verification.json)
passed 30 of 30 gates in one unfiltered run, including all 561 unit
executions, Win3.0 enhanced and Win3.1 standard startup, the Win3.1
enhanced and Win95 desktop/audio and full-screen round trips, WOW
and the DOS4GW/NESticle menu. The measured wall time was 1,430.967
seconds. The outstanding 600-second target is tracked in S13.

## S11 Audit and simplify existing C tools

Inventory standalone C and C++ tools in repository DIR order and trace
their actual callers. Migrate implementations outside `src/` and `test/`.
The owner excluded both source trees from migration and kept the installed
patch prerequisites. Keep original generators, released patch utilities
and native test fixtures in their source trees. Tool callers and verification
may be updated to exercise the migrated boundary.

For each tool, record source paths, executable and build target, live
callers, input/output and exit contract, disposition, and evidence. Check
manual and packaged entrypoints as well as scripted and generated callers.

1. Retire unused or redundant tools after checking their consumers and any
   unique coverage. Reuse an existing tool when it already provides the
   required behavior.
2. Prefer CMD/BAT for orchestration and CMake for generation and build rules
   where the existing contract can be preserved simply.
3. Use JavaScript only when CMD/CMake cannot express the required behavior
   cleanly. Reuse shared runners and record the reason and runtime inputs.
4. Keep a native implementation where a concrete requirement warrants it,
   such as a real native ABI or OS facility. Record the requirement and
   evidence. Respect original-mirror and guest-source rules.

Keep install and recovery behavior, binary outputs where relied on, error
reporting, and test assertions. For changed tools, verify their actual
entrypoints and affected consumers with targeted tests. At closure report
the inventory total and counts retired, converted to CMD/CMake, converted
to JavaScript, or retained with evidence. Apply the current verification and
publication rules to the files actually changed.

[S11 closure](../evidence/t492-s1/s11-tool-migration.md) records the scope
review, tool dispositions, targeted tests and passing Full verification
for the unchanged formal binaries.

## S12 Complete production-component unit coverage

S12 is closed. The admitted scope accounted for every tracked production owner under `src`,
including addon drivers and tools. Check the actual default registry,
distinguish focused fixtures from default coverage, and add deterministic
success and failure assertions under their implementation owner. Preserve
the original guest and assign its public behavior to external fixtures.
Record component, contract, fixture, default execution and measured run cost.
See the [unit coverage ledger](../evidence/t492-s12-unit-coverage.md) for
component order and contract ownership. The [final receipt](../evidence/t492-s12-final-verification.json)
records 597 unit runs and Full 30/30 on the unchanged published package.

## S13 Finish integration test restructuring and Full timing

S13 is closed. The [final Full receipt](../evidence/t492-s13-final-verification.json)
records both the unfiltered timing qualification and the closure run.
Use the [S8 receipt](../evidence/t492-s8/final-verification.json)
for the initial coverage and reuse work, and the [S12 receipt](../evidence/t492-s12-final-verification.json)
for the latest single-run timing baseline with the complete unit gate included.

Review remaining integration cases in directory order. Record the wall time
spent in unit execution, each integration gate, and runner preparation and
cleanup. Merge compatible guest scenarios in one session with independent
readiness, assertions and cleanup, and preserve startup, failure and isolation
coverage where a fresh process is required. Apply the earlier S8 coverage
and environment rules to every change. Keep the complete unit gate in both
delivery modes. Accept the unfiltered Full suite at at most 600 seconds
end to end on equivalent inputs, including units, setup and cleanup.

Map all thirteen shipped host images and each addon to the cross-component
behavior it owns. Use one witness for shared behavior and keep distinct
loading, device, protocol or failure boundaries where they can regress
independently. Separate exhaustive deterministic permutations from the
required integration set and record which focused or diagnostic runners
remain outside Full and why.

Carry forward the [baseline audit](../evidence/t492-s12-integration-audit.md)
and [DIR-ordered candidate index](../evidence/t492-s12-integration-index.tsv).
Record reviewed entries and measured batches in the
[S13 execution record](../evidence/t492-s13-integration-execution.md).

## Owner-directed rename delivery

[Closed S9 evidence](../evidence/t492-s1/s9-addon-rename-delivery.md).
