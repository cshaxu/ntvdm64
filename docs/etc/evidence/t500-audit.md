# T500 host dependency decisions

## S1 inventory

[Opening identities](t500-s1-admission.json) and [inventory](t500-inventory.json)
use the same product tree. Compared 81a1caee4 to ff8fe1499 outside docs
and release assets. No build, source, fixture or test change since the
[covered Full](t499-closure-results.json). Reuse it for S1 through S5.
Only S6 may integrate code. Build and run Full again at final delivery.

Of 4152 tracked src paths, 111 addon and 1746 guest paths are producer
populations. Of the remaining 2295, 1871 appear as absolute src inputs in
Ninja commands or as MSVC includes of selected objects, 121 are additional
template, assembler, include, resource or export inputs, 245 other data
and support paths, 58 C or header paths without direct edges (listed).
The latter include Linux backends, library alternatives, generators and
reference headers. Absence is not evidence of dead code. No removal based
on that list. Checked 214 build/selector paths (CMake lists, cmake and
cmake.in, tools/build and tools/build.cmd). Product selection follows the
worker units, generated CMD and Ninja dependency closure, including
prerequisite EXEs of DLLs. Target tuple gives distinct absolute source
paths, object switches, matched source headers and objects without matched
source headers. Includes can be absent for generated or system-only units.
Counts overlap across targets. No missing product target. Commands and
includes do not prove linked reachability or inactive preprocessor arms.
No exhaustive disassembly of indirect guest calls or third-party payloads.

Parsed named PE exports with their ordinal tables for all 13 images. The
inventory records counts and SHA256 of sorted compact JSON name-to-ordinal
maps. Crossed worker lookups in all three addon VDDs with strings in their
released binaries and actual exported ordinals. Scanned released 386 files
for immediate EAX signature, ECX operation and C4 C4 B1. Cross-checked
assembly macros, comments, binding slots and test-only observer dispatch.

| Trigger and owner | Host dependency and XP control | Risk and check |
| --- | --- | --- |
| COMMAND service byte and MLTITASK callback | MS_bop_4 precedes XP CmdDispatch | Lost current VM on native execution. Compare registered, absent and DOS paths in S2. |
| VMM client and INSIGNIA | B1 signature selects Compat over original virtual_device_trap | Queue and callback lifetime, investigate missing 16 in S3. |
| W9XLFN initialization | DEM bindings plus VDD registers, handles and filesystem projection | Missing exports prevent attachment. Check PSP and conversion in S4. |
| W9XFAT initialization | VDD state and mapped CreateFile, FindFirst, drive mask and type | Host drive leakage if bypassed. Check matching projection in S4. |
| SP3 REDIR installation | XP interrupt operand in vdmredir.h | A completed pipe can lose its guest callback. Check vector and completion in S5. |
| WOW startup and legacy INSIGNIA | Guest environment and original NIDDB | False positives. Check default dispatch and paths in S3 and S5. |

The name sweep included historic and current driver names, OS labels,
guest SYS/EXE names, VDD lookups, BOP constants, environment projections,
version and selector inputs. No extra version-specific host switch
established by those leads. Unknown external consumers are outside the
released set. Keep published interfaces stable.

## S2 COMMAND

At XP a2f6d7c93, softpc.new/host/src/nt_bop.c MS_bop_4 maps one
byte at CS:IP, advances the 16-bit IP once and calls CmdDispatch.
dos/command/cmddisp.c maps 08h to cmdExec and 0Ah to cmdExecComspec32.
cmdexec.c starts a process thread, waits on the child and uses
GetNextVDMCommand for re-entry and global shell state. That interface
has no VMM handle, per-VM wait or completion token. It cannot tell the
scheduler which waiting VM to resume. A wrapper around CmdDispatch
would need the same decision and the same post-byte IP.

Keep X05134 and X05136 together. With no registration, after reset, outside
V86, for other commands and for a direct DOS child under 08h the original
dispatch still runs. With an active executor and notification channel,
MLTITASK registers its V86 callback via 15. The selector snapshots it under
ICA lock, releases the lock and uses the CPU FAR call for the return frame.
VMM supplies identity before 11 admits work. The per-VM wait and 12 consume
the matching result (including re-entry and error) before return. Retirement
invalidates outstanding work. Removing the gate would also bypass the only
production admission path for registered native children. No XP service
table duplication or pre-dispatch IP rewrite is justified.

On the unchanged cached x86 and x64 trees CTest selected ntvdm-vm-executor,
mvdm-vm-execute, text, ingress, wake, notification, guest-launch and command
capture, 8/8 per architecture. Ingress uses a substituted CPU to check
registration rejection, duplicate, reset, DOS fallback, service 9,
both FAR targets and saved IP. Executor covers cross-VM isolation, failure,
cancellation and rundown. These are model and real provider checks, not
a live guest activated for every callback permutation.

## S3 B1

The standalone worker initializes the BIOS B1 slot only if it is still the
expected virtual_device_trap or already bound. The DPMI CPU binding supplies
the same XP handler for other signatures. The original INSIGNIA protocol
in base/bios/virtual.c consequently survives. For EAX 4E544D56h, VM services
require protected, non-V86 ring zero. Other callers receive access denied,
unknown operations invalid function. EAX receives status, EBX value, EDX
and ESI the serial or payload and carry reflects failure.

| ECX | Released producer and actual responsibility | Decision |
| --- | --- | --- |
| 0,1,2,3,4,5 | MLTITASK opens, arms, posts, snapshots and acknowledges the PIC doorbell, then closes. Close revokes ingress and on success clears wakes and continuations. | Keep host IRQ and guest VPICD ownership separate. Acknowledgement is not completion. |
| 6 | INSIGNIA initializes VMM instance items from DOS directory location and size. | Keep DOS pointer resolution in host. No copied layout offset in driver. |
| 7,8,9,10 | MLTITASK registers and retires VM generations, publishes and takes wake records. | Keep generation checks and invalidate outstanding continuations on retirement. VM handles can recur. |
| 11,12,15 | MLTITASK admits, consumes and registers the S2 callback. | Keep one pending owner per VM and exact token. |
| 13,14 | MLTITASK applies host output and reports actual application error. | Keep separation between publication and guest completion. |
| 16 | Old eight-DWORD pretranslated key. No released producer, ordinal or documented public entry. | Retire at integration. Reserve the number as unsupported. |
| 17,18,19 | MLTITASK supplies seven-DWORD BIOS input, returns unread keys and reports mouse input. | Keep BIOS conversion and held-key pairing, VM token checks, bounded FIFO and mouse record conversion. |

[Early experiment](../operations/m0-t479-s6-io-audit.md) explicitly
distinguished translated-record unit tests from a real producer. The
release has 20 signed immediate calls in MLTITASK and one in INSIGNIA.
The extra signature constant in MLTITASK is a client identity result.
No computed private selector found. The observer's 16 trace is a diagnostic
interposition, not a shipped call. Its host-continuation fixture separately
injects translated keys directly. Keep that sender local to diagnostics.
Move cancellation and retirement checks to real 17. Old private callers
outside this inventory would get invalid function and must use 17.
No public export or driver rebuild. Baseline checks as in S2.

## S4 VDD interfaces

Eight W9XFAT, twenty W9XLFN and three W9XTIMER named worker lookups all match the released
PE and addon strings. No other production consumer of the six new names
was found. W9XLFN resolves them at DLL attach because BOP58 registration
alone does not enforce initialization carry. Removing any one prevents
attachment. Shared VDD register, pointer, DOS handle, mapped file and drive
exports remain general host services. A direct native filesystem call in
either DLL cannot reproduce worker drive mappings. Time conversion and
handle UTC policy stay with the original DEM providers.

| Ordinal | Endpoint after guest request decoding | Why retain |
| --- | --- | --- |
| 317 | directory | DOS LCDS/CDS/TDB and current drive own cwd. Convert before OEM narrowing and expand on read. |
| 318 | path | Reuse DEM full, short and long forms with expansion semantics. |
| 319 | search_close | Normal cursor belongs to DEM. A volume label owns a slot only. XP demWOWLFNCloseSearchHandle unconditionally calls FindClose even after freeing an invalid cursor. |
| 320 | search_result | DEM filters by attributes and current PSP. Addon supplies one label with 0808 and no cursor. Subsequent search must report exhaustion. |
| 321 | short_name | Original DEM generation uses TEB scratch. Restore the borrowed descriptor on return. |
| 322 | subst | Create, remove and query the same DOS drive mapping, never a second addon table. |

XP LFN search management in dos/dem/demlfn.c validates the masked
index and current PDB before use. Cleanup walks the same table and skips
FindClose for invalid cursors. Moving only label close into the addon
would require exposing table internals or a parallel PSP lifecycle.
Keep label construction in W9XLFN, the slot contract in the worker.
Reviewed first-error cleanup and the explicit close route. Both guest
front ends share the provider. Unchanged addon, VDD and DEM sources
since [installed API tests](t499-s5-consumers.md). Those are prior
Win32 observations on 95, 98 and Me. Repeat with the final host.
The Full guest LFN fixture is separate from installed Win16 Setup.
No new claim of live Win16 Setup, arbitrary vendor VDD or cross-PSP
fault injection.

Final reverse sweep added W9XTIMER. Its BOP58 operations use XP
RegisterModule, dispatch and unregister. DLL attach resolves setEAX,
setEDX and setCF (240, 245, 229). QPC lifetime and timer conversion
belong to the addon. No timer-specific host API. W9XCORE uses BOP52
service 05h only after XMS reports unsupported. The addon converts the
configured extended memory bound and orders the free counts. The XP
XMS dispatcher stays generic. No mirrored timer or XMS changes.

## S5 redirector and negative controls

WINNT/SYSTEM32/REDIR.EXE in the archive is 3338 bytes, SHA256
8ecf05026ec3b12b93a0809040e45a43902b16f4a392305be21b2a8417850126.
Offsets 3127 and 3143 contain B8 73 35 CD 21 and B8 73 25 CD 21,
getting and setting INT 73h. The equivalent 72h sequences are absent.
XP SP1 inc/vdmredir.h selects slave 2, NEC master 5. Keep X00338
(slave 3, one replaced line), leave NEC unchanged. vrnmpipe.c queues
VrNmPipeInterrupt and vrinit.c raises the PIC line. Correct pipe data
alone cannot prove guest notification. [Paired control](t485-s1/h032.md)
observed PONG without completion on the mismatched line. Restoring 2
would require a different guest. No detection code or second route.

Ran the cached async publication (28 assertions each), async contract,
guest copy and lifecycle fixtures on both x86 and x64. All eight passed,
including partial reads, write completion, publication errors, cancelled
and stale owners, lease release and DOS cleanup. CTest in compat-tests
had no matching redirector tests. These were direct fixture runs.
Full selects netapi only. Require separate async and async-write on the
final package. No new live forced-disconnect or NEC claim.

guest_environment.c projects SYSTEMROOT for the guest and keeps the
native saved environment. The drive-root separator rule follows module
lookup for any projected root. No addon filename or guest release switch.
Original NIDDB names found in virtual.h and virtual.c describe an XP
protocol, independent of the new signature. No changes to these controls.

## S6 joint review

- Architecture. Retired only the private, pretranslated 32-byte keyboard
  selector. Real keyboard ingress is 17. The production switch and default
  error route handle all requests. No new protocol, alias or fallback.
- Complexity. Removed one switch arm, descriptor validation and a second
  token search from production. The diagnostic sender is file-local.
- Defensive code. No guard for the retired selector. It follows the same
  unknown-operation path as other unsupported requests after privilege
  checks. BIOS input validation, key pairing and queue limits remain.
- File organization. No new production files. The diagnostic stimulus
  now lives beside interactive_input in host-continuation.c. Its real
  mode still forwards the entire 16 through 19 range to the worker.
- Size. Production +0/-51 in three Compat files, tests +41/-56 in two
  C files. XP and non-MVDM mirror delta 0 files, 0 points, +0/-0.
  382 named exports including 323 worker exports match by name and
  ordinal before and after. Release restamping changes all 13 files.
  Only ntvdm.exe has a different input digest.
- Measurement. No shipping request used the removed branch. No throughput
  claim. Compare gate and unit timings in the final receipt only as test
  costs. Focused executor CTest elapsed 0.21 s x86 and 0.14 s x64.

The first local build command selected a CTest subdirectory without a
Ninja graph. Reissued from the profile root. Before editing production,
the updated x86 executor test failed the unsupported-selector assertion
at line 785. After the change x86 and x64 passed. The test sends real
seven-DWORD BIOS descriptors through the production handler for wrong VM,
wrong token, concurrent commands, closing, finishing and removed jobs.
An unknown VM now exercises the handler's job lookup (not found). The old
translated helper's null-VM parameter rejection was private to that helper.
The normal BIOS suite continues to check invalid spans, release identity,
overflow, modifier transitions, copying and queue ownership. The negative
16 test checks ring-zero refusal, nonprivileged denial and no queued event.
