# Win95 IOS TSR external-adapter research

Owner-directed research, 2026-12-03. This supporting record does not replace
S26. The earlier sections retain research chronology; the delivery section
below records production acceptance. Constraint: original IOS bytes and
runtime instructions remain unchanged. Ordinary VMM service hooking and
ordinary loader relocations remain distinct from an instruction patcher.

## Established path

The registered original IOS queries INT 21h/AH=52h, saves the real DOS linear
base in LCODE+21e5h, reads a far pointer at DOS+1328h, converts that pointer,
and saves the result in ICODE+3968h. The conversion does not dereference the
table. Subsequent Device_Init code processes RMD entries, then registers the
INT 2Ah handler using Hook_V86_Int_Chain (VMM service 10041h).

A candidate static VxD hooks this service through Hook_Device_Service at
Sys_Critical_Init. At the qualified IOS registration it can replace only the
cached TSR data pointer with a driver-owned writable table. It must preserve
registers/flags and chain the previous service. There is no fake DOS base,
DOS memory write, rewritten return address, or original instruction write.

The registered IOS ICODE offsets are registration return 1a58h, handler
2ef9h, cached table pointer 3968h. Thus handler minus return is 14a1h and
cache slot minus return is 1f10h. These are version-specific bindings, not a
published TSR registration ABI. The four discovered table readers use a
32-bit linear pointer. A resident writable VxD data buffer is therefore a
candidate; it need not be a fake DOS low-memory segment. Empty-table support
is limited to the existing profile with no recorded relevant TSR hooks.

## Evidence and limits

The local research workspace is `build/vmm-external-study`.

- `tsr-boundary2.json`: actual original IOS instructions after normal LE
  relocations, plus independently assembled hook, pass under Unicorn with
  mocked VMM services. Covers query, actual Device_Init postquery calls for
  one provider-shaped character RMD, first empty-table consumer, unchanged
  original DOS memory and executed instructions, and four exclusion cases.
- `runtime-observer`: real Win95 desktop/mode witness passes with a read-only
  VxD observer; two INT 2Ah registrations are seen. Known exit status 1 is
  accepted by the existing Win95 boundary test; normal exit is false.
- `runtime-qualified`: same runtime passes with a read-only observer checking
  handler/return distance and 14 bytes at the return site, with a page guard.
  Exactly one registration qualifies. Return C0374C98h, handler C0376139h,
  observed cached TSR pointer C14050FCh; observer had received Device_Init.
- The runtime source is the existing patched `O:/tmp/r95`, copied to the
  task-owned `O:/tmp/i95`. Neither runtime result demonstrates an original
  unpatched IOS boot. The observer never changes the IOS data pointer.
- The runtime uses the frozen `build/setver-xp/package`; package/input hashes
  are retained in the receipt. This is not current-host release acceptance.

The analyzed expanded original was reconstructed in research memory by
reversing registered deltas and checked against the original expanded hash
BAE0A8C385DA1E1E5F0DF920E54ED0FCB72EF1255234763B7AA8A0A643AF1C0C.
`build/rmmcompat/original/SYSTEM/VMM32.VXD` was found already patched despite
its directory name. The reconstructed analysis image was not installed or
represented as pristine media.

A rejected fake-DOS-view prototype exposed an incorrect DOS-base cache to
an injected original IOS status-reader call. That demonstrates an unsafe
interleaving if reentry occurs, not proof that Windows actually schedules
that interleaving. The new data-pointer approach avoids that fake-base window.
The combined adapter has now passed synthetic nested-entry and post-initialization lifetime checks below. Full caller coverage and all possible RMD branches are not yet complete.

## Reproduction and remaining work

All execution was in hidden owned background processes, using a private
desktop for Windows. `tsr-boundary-run.ps1` assembles/runs the machine harness.
`runtime-observer.ps1`, `runtime-observer-retry2.ps1`, and
`runtime-qualified.ps1` retain the concrete runtime preparation and calls.
Initial preparation failures are retained: omitted INSIGNIA configuration,
then an existing CREATE_NEW candidate. They occurred before guest launch;
the corrected preparation restored INSIGNIA in the isolated copy.

Next: complete full caller coverage and unsupported-image admission. The combined data-only adapter tests below establish aligned one-shot publication and hook-failure behavior for this profile. Real original-IOS validation must also account for the separate
IOS disk-vector adaptations. Do not silently remove only the TSR deltas from
a binary and call that an original-file test. No production addon, patch95
behavior, release payload, or user installation was changed in this research.

[Machine-readable observations](win95-ios-tsr-external-study.json).

## Combined data-only adapter

`tsradapt.asm` is a research-only static VxD, not a published component. Its
qualified hook writes a 256-byte resident `_LDATA` buffer address into the
aligned IOS cache slot, once. It preserves flags/registers, disables
interrupts only for the short publication sequence, rechecks the one-shot
state inside that sequence, and calls no services there. Subsequent calls
chain before reading the original IOS caller. The table is never freed;
its writable lifetime extends through the static VxD lifetime.

`tsradapt-machine2.json` executes the combined adapter with the original IOS
query and postquery call path. Unlike the earlier flat body, matching now
uses the actual signature and relative handler address. DOS base and
executed original instructions remain unchanged. The same four negative
cases pass. `tsradapt-lifecycle2.json` adds nested entries at every observed
interrupt-enabled instruction boundary, verifies exactly one publication
and correct prior pointer, verifies restored caller flags, and unmaps the
original ICODE before a repeated call. Hook installation success and failure
also preserve the original cache and return the expected carry flag.
These are synthetic interleavings, not a claim about observed VMM scheduling.

`runtime-adapter` passes the real desktop/mode witness with the data-writing
adapter. Exactly one replacement is reported: prior table C14050FCh,
driver-owned table C0201968h; both boundary canaries remain intact. This
still uses the previously patched VMM32, not an original-IOS boot. The test
accepts the existing Win95 exit-1 boundary; it does not claim normal exit.
The original source installation is not changed and runtime VMM32 bytes
match the preceding read-only observer test.

The first lifecycle attempt found a diagnostic artifact collision: Windows
case-insensitive paths caused `TSRADAPT.BIN` diagnostics to overwrite the
flat test binary. The names are now `tsradapt-diagnostic.bin` and
`tsradapt-machine.bin`; assembly and original-IOS machine checks were rerun
before the passing lifecycle run. This was a harness issue, not a guest fix.

## Original media and first external-IOS attempt

The original media CAB directory contains `ios.vxd` (68289 bytes) and
`vmm32.vxd` (411132 bytes) in WIN95_04.CAB. Windows expand.exe failed with
80070032. The [official 7-Zip download](https://www.7-zip.org/download.html)
provided portable 26.06 Extra; its CAB reader extracted these two files into
`build/vmm-external-study/media-original-7zip` without modifying the media.
The tool is research-local, not an installed product dependency. Archive
SHA256 is 396C180F12D2247C24B0B1FCD482C6FC2A2700F61211FFEDE1061DD971F5E104;
7za.exe SHA256 is DD3757F31C97E33776F2590317D4FB12F2DA075DB3DBB1E3F94D0F2A01D84FFA.

Original IOS SHA256 is
0AEC8880C4C0A984452460321775468CA22E2A2163EB3617B5BAB6B191DC4548.
Its objects 1-6 are byte-identical over their virtual sizes to the registered
reconstructed merged original; object 7 differs at its last byte (ABh), so
this is not a claim of whole-image equality. The complete fixup page table
and 5475-byte fixup records match. `tsradapt-media-machine.json` reruns the
combined hook test loading bytes directly from this extracted media IOS,
with its normal relocations, and passes. No reconstructed code is needed
for that run. Both examined installed VMM32.VXD.BAK copies are already
patched (expanded DD800EF4...), not original inputs.

Microsoft [KB Q174018](https://jeffpar.github.io/kbarchive/kb/174/Q174018/)
describes duplicate VxD selection from SYSTEM/VMM32 in preference to the
combined image. `runtime-original-ios.ps1` adds the exact media IOS to the
previously empty IOS slot in the owned i95 copy and uses the data-only
adapter. It does not edit VMM32 or IOS bytes. This run fails to reach the
Win16 witness: the console says it cannot load the named external IOS.VXD
and requests a key. The observer times out. No new TSR diagnostic file was
produced. This is a loader/initialization-stage failure, not evidence that
the TSR hook ran or that the TSR table was rejected. Original IOS and VMM32
hashes remain unchanged, recorded in `runtime-original-identities.json`.

Next investigate external IOS loading and real-mode initialization, including
its separate DOS disk-vector assumptions. The original external IOS remains
only in the task-owned test copy for that investigation. No user installation,
production source, release asset, or existing Microsoft file was patched.

## Verified pre-TSR loading barrier

Three subsequent probes run under the real isolated NTDOS configuration,
not mocked DOS services. All are independently authored, exit successfully,
and retain stdout/observer records. The first uses INT 2Fh/AH=13h to install
a temporary valid test entry and then restores both returned original
vectors, exactly following the exchange service contract. It never writes
the fixed low-memory slots. Before/during values are:

| Location | Before exchange | During exchange |
| --- | --- | --- |
| 0070:00B0 | 20202020 | 20202020 |
| 0070:00B4 | 007000C6 | 007000C6 |
| 0070:0106 | 80001110 | 80001110 |
| COMPAT95 read/restore entries | 04A407E1 / 04A407E1 | 148901A1 / 148901A1 |

Both COMPAT95 entries return to 04A407E1 after restoration. This proves that
the installed provider exchange works but does not satisfy the fixed DOS7
layout used by original IOS. `ios-low-diagnostic.json` records the values.

`ios-rcode-probe.asm` reads the unchanged original RCODE object (AA8h bytes)
from the media image into independently allocated DOS memory and executes
its 006Ah..00FAh check under the real provider. An authored return trampoline
is placed at B00h, outside the original object; no original instruction is
changed. The return is AX=1, recorded in `ios-rcode-diagnostic.json`.
Microsoft VMM.INC defines this as Abort_Device_Load (line2328 of the pinned
local DDK include); without No_Fail_Message, it matches the loader prompt.
This is direct execution of the check, not an instruction trace proving
which branch the earlier whole-Windows run took. The optional initialization
before 006Ah was not executed in this targeted probe.

A separate strictly read-only 512-byte BIOS snapshot confirms ownership:
0070:A2 is the LPT3 device header, so B0..B3 are its trailing name bytes;
0070:B4 is the COM2 header's next-device far pointer, leading to COM3 at C6.
The named resident device chain also appears in the original
`src/mvdm-guest/dos/v86/doskrnl/bios/msbio1.asm`. These are live NTIO device
fields, not a vacant compatibility area. Writing the expected disk vectors
there would corrupt other DOS device metadata. We did not perform that write.

## Interim evidence audit (completion claim withdrawn)

| Goal requirement | Evidence and outcome |
| --- | --- |
| Research external replacement of TSR group | Combined authored VxD and actual original-media IOS instruction tests pass; real VMM data substitution also passes on the existing patched baseline. |
| Preserve original files and instructions | Exact original IOS extracted read-only; original-IOS attempt records unchanged IOS and VMM32 hashes. No addon code writes executable bytes. The RCODE harness returns through memory outside the original object. |
| Service hook and timing | Two real INT2A registrations; one qualified IOS call. Static original Device_Init sequence and machine execution locate it after cache assignment and before the tested table consumer. |
| Data ownership and lifetime | Writable 256-byte static VxD data; canaries survive real startup; no DOS-base alias. One-shot guard chains even with original ICODE unmapped. |
| Reentry and failure behavior | Synthetic nested entries at all tested interrupt-enabled boundaries publish once; flags/registers preserved; hook-install failure leaves IOS data unchanged. No claim of exhaustive Windows scheduling or all RMD configurations. |
| Reproducible isolated validation or explicit barrier | Concrete scripts/receipts above; original external IOS load fails. Independent real-DOS execution proves its fixed-vector test rejects the current provider, and read-only snapshot proves those slots belong to NTIO devices. |
| Do not alter user installation/unrelated code | All experimental drivers and originals are staged only in owned i95 copy and build directory; the source installation's complete before/after hash list is checked. No production/release patch is removed or published. |

The earlier completion claim was premature and was withdrawn after owner correction. This records a verified remaining barrier,
not with a claim that original IOS or VMM32 now boots. A production removal
of the TSR deltas remains unaccepted. To reach an entirely original IOS,
the separate real-mode disk-vector interface must first be adapted with
proved ownership and runtime semantics. The data-pointer prototype remains
research-only; unrestricted TSR populations and unknown IOS versions are
not supported by these results.

## Owner-corrected acceptance goal

The goal is removal of IOS modifications from patch95/win95-launch with original IOS boot and relevant I/O verified through external drivers. A loader barrier or passing prototype does not complete that goal. Work remains active. Investigate relocating the two occupied resident device headers to owned storage, preserving device service entry semantics and rejecting or correctly migrating outstanding references, before reusing the original slots. The relocation was subsequently prototyped and verified in owned test copies as recorded below; production integration is still pending.


## Original IOS boot through relocated device headers

Work remains active toward removal of IOS deltas from the production patcher.
The following are prototype results, not delivery acceptance.

`iosview.asm` first validates the known NTIO LPT2/LPT3/COM2/COM3 chain and
names/attributes, walks the current DOS device chain to its predecessor,
and rejects any live local-device SFT referencing either header to move.
It copies LPT3 and COM2 into resident owned storage, with authored far-jump
strategy/interrupt entries to the original NTIO routines. It atomically
redirects the predecessor link. Original header bytes are not changed by
this first prototype. Six machine cases cover success, both live-handle
refusals, wrong name, chain cycle, and duplicate load.

Real NTDOS comparison (`iosview-base.bin` / `iosview-view.bin`) finds both
devices under their original names and attributes after migration. Their
native unsupported-command request status remains 8103h in both cases.
Thus the forwarding entries execute the original device handlers, rather
than silently returning authored success.

`iosview-vectors.asm` subsequently gives the detached old B0/B4 slots to
the IOS disk vectors. The original real-mode check selects its alternate
restore-slot path (flag4), so 0070:0106 keyboard parameters remain untouched.
It intercepts the ordinary AH13 exchange; a stack-local far-transfer thunk
lets the existing COMPAT95 callback read the current B4 pointer without
clobbering target registers, flags or caller stack. A reboot interceptor
synchronizes the B0 restore pointer before the existing COMPAT95 handler.
Only independently authored provider data is rebound; Microsoft instructions
are not written. Provider identity/layout is pinned for this prototype.
Production should expose this binding through a versioned provider interface
rather than retaining its hard-coded private field offsets.

Seven machine initialization cases pass, including bad-provider rejection;
a separate machine check executes the actual far-transfer thunk with varied
32-bit register values and confirms preservation of caller state and stack.
The real vector-view device probe also preserves device lookup and native
8103h status (`iosview-vectors.bin`).

`runtime-original-vectors` loads the media-original external IOS and passes
the Win95 desktop/mode witness. TSR diagnostics record exactly one pointer
publication, C1400000h -> C0201968h, with intact canaries. The known exit-1
boundary is accepted; normal exit is not claimed. Original IOS, VMM32 and
package NTIO disk identities remain unchanged.

`tsradapt-original.asm` adds checks of the original AH52 query setup bytes
before any write. The old patch95 query replacement is rejected in the
negative machine fixture. Original-media machine execution and nested-entry,
one-shot, post-ICODE-lifetime and hook-failure checks pass with this gate.
`runtime-original-verified` then boots with this gate enabled and still
records exactly one successful publication. This distinguishes the loaded
original IOS query from the patched module retained inside VMM32.

Remaining: production component/API integration; reject/rollback and device
reference coverage; original IOS plus relevant file/disk behavior across the
supported launch configurations; patch95 output with no IOS deltas; launch
packaging/build/publication and appropriate regression. Neither the goal nor
the removal of IOS modifications is complete yet.

## Production delivery, 2026-12-03

The main worktree now builds and publishes `ioscmp95.sys` and `ioscmp95.386`.
The DOS driver's internal character name is `IOSCMP$`, distinct from the
VxD filename. The first integration attempt used `IOSCMP95` and DOS opened
the character device instead of the VxD file; that failed attempt is retained
as `runtime-production-packed`. The corrected run `runtime-production-packed2`
passes with no external IOS.VXD override and no original IOS instruction patch.

COMPAT95 now exposes version 1 of E7A4, returning the live vector-field
addresses only after initialization and before RMD snapshot creation. The DOS
consumer no longer contains provider-private 7C1/7C5/7E1 offsets. Its native
header validation, open-SFT refusal and atomic publication remain in force.
The TSR VxD retains its original-query guard, resident table, one-shot
publication and register/flags-preserving service chain.

patch95's active delta list contains only seven CurrentPDB byte changes.
Exact legacy input identities are restored in a private buffer in reverse
application order, then receive only these seven changes. No legacy IOS
patch is applied forward. Expanded output SHA256 is
`A0BCF1F8CB8AF72DC3F329F86829311B6277652FB5806571754947EF604499BA`.
Compared with the original expanded image, the only differing byte offsets
are 3AD0C, 8B974, 199181, 19C01B, 19F129, 19F16D and 1AF265. All lie outside
IOS. The IOS object sizes, query, helper space, real-mode and protected-mode
instructions are the original bytes. The packed output used in acceptance is
`9CBFDDDE8E943DEEBE0B9F13C4E1731F64565379B1E00B5D1B355D7BFA327EE3`.

The released launch package copies both companions, always enables the VxD,
and loads the SYS after COMPAT95. Four profiles were generated by the actual
WIN.CMD, then run with independent physical stages of a snapshot of the
current published host package. All four DOSONLY/multitask combinations pass
startup, Program Manager/mode observation, exactly one TSR publication, and
canaries. The Win16 file witness passes creation, 512-byte write, seek and
four-byte overwrite, close/reopen, exact readback, EOF and missing-path refusal;
host readback independently matches the expected final 512 bytes. This tests
the file-level profile, not raw physical disk support or arbitrary TSR history.

Released APPLY and UNAPPLY ran on a second owned copy. The prepared VMM output
matches the above identity, published drivers are copied exactly, kernel/RMM
stay unchanged, and uninstall restores all original tested files and removes
PATCH. Separate fixtures pass profile switching, INI preservation, repeated
patch95 preparation, unsupported input/retired-command rejection, refusal and
rollback. Native LPT3/COM2 lookup still returns the original names and native
8103 unsupported-command status through the relocated headers.

Reproducible instruction tests are
`test/integration/ioscmp95_dos_machine_test.py` (SYS binary argument) and
`test/integration/ioscmp95_vxd_machine_test.py` (flat TSR_TEST binary argument).
They require Unicorn; the VxD input is assembled with NASM `-w-other -f bin
-DTSR_TEST=1`. These mocked tests cover refusal, header ownership, bridge
register/stack preservation, nested publication, discarded ICODE and hook
installation failure. Actual original-media execution remains separate
research evidence. The file and device runtime probes are retained under
`test/integration/observation/win95_ios_*`.

Known boundary: all accepted Win95 cases retain the existing exit code 1;
normal shutdown is not claimed. No user installation or original media was
modified. This is owner-directed addon delivery, not closure of the active
S26 host packet. Detailed hashes, runs and final verification are in the
adjacent JSON evidence record.
