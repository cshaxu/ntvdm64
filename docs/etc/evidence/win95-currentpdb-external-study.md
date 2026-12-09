# Win95 CurrentPDB external-adapter research

Owner-directed static research, 2026-12-03. This is supporting evidence, not
a delivery or runtime acceptance record. No production code, original image,
installed Windows file, or runtime instruction was changed. No backup was
created. The preceding [IOS study](win95-ios-tsr-external-study.md) addresses
the already removed IOS patches; this record addresses the seven remaining
CurrentPDB operands in patch95.

## Question and inputs

Can the selected Win95 VMM32 run with all seven original operands, using
independent external drivers and data/service interfaces only?

Inputs read in place:

- `src/addon/patches/patch95/deltas.h`: seven DWORD 330h to 332h substitutions.
- `build/vmm-external-study/original-expanded.bin`, SHA-256
  `BAE0A8C385DA1E1E5F0DF920E54ED0FCB72EF1255234763B7AA8A0A643AF1C0C`.
  This existing research image reconstructs registered original contents from
  exact known deltas; it is not asserted to be a media-original packed file.
- `assets/winnt.zip`, member `WINNT/SYSTEM32/NTDOS.SYS`, 27866 bytes, SHA-256
  `66CDD0AB42E21058926A946DED7F19E080404DD703F801B4003DEAFEAC93BE85`.
  Read directly from the archive without extraction.
- Original NTDOS source under `src/mvdm-guest/dos/v86/`: `inc/const2.asm`,
  `inc/win386.inc`, `doskrnl/dos/getset.asm`, `doskrnl/dos/msdisp.asm`,
  `doskrnl/dos/msinit.asm`, `doskrnl/dos/dostab.asm`,
  `doskrnl/dos/mscode.asm`, `cmd/command/tcode.asm`.
- Local reference VMM headers in `O:/repos.external/winxpscodes/Source/XPSP1/NT/enduser/windows.com/iuengine/wubios/inc/vmm.inc`
  and `O:/repos.external/ms-dos-archaeology/v6.0-ms-dos-6/install/include/vmm.inc`.
  No new source import or network acquisition.

## Method and address convention

Read-only Python parsed the expanded W3/LE images and internal relocations;
ndisasm decoded selected instruction ranges. VxD calls were split at INT 20h
and their following service DWORD decoded separately. Offsets below are
expanded-image file offsets, not live linear addresses. Object-relative
globals require loader relocation before runtime use.

LE logical pages are reordered in VMM and DOSMGR. Target addresses were mapped
through the object page map. Fixup source pages in this registered merged
image use physical ordering: all 7246 VMM and 949 DOSMGR absolute type-7
operands matched their recorded target offsets using that interpretation.
Cross-object relative calls were resolved through fixups, not the apparent
ndisasm destination. Byte-pattern searches alone are not call-graph proof.

## The layout conflict is real

NTDOS binary offset 5215h publishes DMAADD=032Eh and CurrentPDB=0332h to its
host service (SVC_DEMSETDTALOCATION). This independently confirms the source
layout: 32Eh is the DTA offset, 330h the DTA segment, 332h CurrentPDB, and 334h
ConC_spsave. Get/Set DTA use DMAADD and DMAADD+2; PSP operations use CurrentPDB.

Consequently, a persistent PSP mirror at 330h corrupts the DTA. Hooking only
INT 21h/AH=50h also misses internal PSP assignments. A global DOS-base shift
of two bytes corrupts unrelated field accesses. DOSMGR's INT 2Fh/1607h,
BX=15h DOSVars negotiation supplies a 14-byte table with version and selected
DOS offsets, but no CurrentPDB field; SETVER or that table alone cannot fix
these hard-coded consumers.

## Seven-site disposition

| Operand | Consumer | Observed behavior | External route and remaining proof |
| --- | --- | --- | --- |
| 3AD0C | VMM | Saves DOS+330h into object 1:F240h | Correct the cached data pointer before instance construction; prove first-use ordering. |
| 8B974 | VWIN32 | Saves DOS+330h plus VM linear base into object 1:10F0h | Qualified initialization-service observation can correct the data slot; verify external shared-structure consumers. |
| 199181 | DOSMGR | Debug menu option 5, Display PDBs | Not a normal startup/application path. Keeping original debug behavior needs a separate debug consumer solution. |
| 19C01B | DOSMGR | Saves DOS+330h into object 6:4D0h | Correct the cache before use, at a qualified initialization service boundary. |
| 19F129 | DOSMGR | Direct PSP read in INT 2Fh/AX=1122h handler | Independent handler for the affected operation, selected through normal registration; preserve notification and chaining. |
| 19F16D | DOSMGR | Direct PSP read in INT 2Fh/AX=4810h DOSKey path | Independent affected-operation handler; preserve owner checks, command buffer, flags and chaining. |
| 1AF265 | DOSMGR | Direct PSP read in an allocated V86 callback | Substitute an independent callback at registration; preserve return simulation, VM ownership and downstream service. |

The correct classification is three cached pointers, three normal direct
consumers and one debug-only direct consumer. It is not seven interchangeable
PSP reads, nor four normal-runtime direct reads.

## VMM: retain original instance ownership

The cache store is at 3AD10h. Consumers include Get_Set_Real_DOS_PSP, service
10142h, at 24240h, and instance construction at 3F755h. The service can both
read and write PSP; leaving its pointer wrong can write the DTA segment.
Get_PSP_Segment (100B9h) returns a separate saved PSP and is not a substitute.

VMM derives object 1:F248h (mapped real-DOS pointer) and F244h (offset in saved
instance data) from F240h. Service 10142h selects real or saved state according
to VM ownership. Replacing it with a global word read/write would lose that
behavior.

Instance-construction call chain, resolved with relocations:

1. Control pre-dispatch table at 29794h, entry 3, points to 1E845h.
2. Entry 3 is Sys_VM_Init. At 1E847h it calls 57E90h with interrupts disabled.
3. 57E98h calls 3F5D6h; 3F5FAh/3F603h call 3F70Eh.
4. 3F755h tests F244h, finds the cached PSP in an instance range, maps its two
   bytes using _MapPhysToLinear, and calculates the saved-instance offset.

Thus this derivation occurs in the Sys_VM_Init pre-handler, after device
initialization, not necessarily before an external static VxD can execute.
The preferred candidate is to qualify and correct F240h early, while F244h is
still zero, then let original VMM derive both dependent fields. Runtime
observation must still prove the initial store has occurred and no erroneous
10142h read/write precedes correction. Blindly adding two to all three fields
after instance construction is not validated.

## Other cache and callback seams

DOSMGR Sys_Critical_Init starts at 19C000h. After the cache store at 19C01Fh,
it calls _Allocate_Device_CB_Area (100A7h) at 19C048h. An earlier-order static
VxD could observe this qualified call and correct only object 6:4D0h. A later
consumer at 1A402Dh compares the cached current PSP with saved state and may
execute DOS AH=50h; it must remain correct beyond boot.

VWIN32 stores its pointer at 8B978h and calls Get_Cur_Thread_Handle (10108h)
at 8B97Dh. This is another candidate post-store boundary. There is only one
direct relocation to 10F0h, but that does not prove the pointer unused:
8D573h exports the address of the aggregate starting at 10D8h through an
output structure. The pointer lies at aggregate+18h. External consumption
requires further tracing; omit this correction only with positive evidence.

DOSMGR Device_Init registers its INT 2Fh handler at 19C2EFh using
Hook_V86_Int_Chain (10041h); ESI resolves to 19F0F4h. Immediately afterward,
19C2FAh calls Allocate_V86_Call_Back (1000Bh) with ESI resolving to 1AF24Ah.
An early static VxD can use ordinary Hook_Device_Service (10090h) to observe
these registrations and supply its own qualified callback addresses. This
does not require writing original handler instructions. Unrelated calls must
chain through untouched, including other clients of these common services.

The replacement must implement the affected operation independently, rather
than temporarily changing the DTA word or jumping into an original handler
after its bad load. Callback ABI, registers, flags, nesting and lifetime need
verification before this becomes an implementation plan ready for delivery.

- AX=1122h: original checks system VM, reads DOS+334h and CurrentPDB, converts
  PSP to a linear address, calls service 15000Eh, then returns carry set.
  The adjacent 334h read also differs from the NTDOS source layout; its intended
  meaning must be settled, not copied blindly into an external handler.
- AX=4810h: original checks VM state and PSP ownership before DOSKey work.
  COMMAND source confirms the DOSKey operation. Its full buffer and state
  contract remains to be reproduced and tested.
- Callback 1AF24Ah: Simulate_Far_Ret, set VM-state bits 30h, initialize owner
  PSP if absent, calculate PSP linear address, tail-call service 15000Dh.
  Services 15000Dh/15000Eh initially point to RET stubs, but other devices may
  hook them. They cannot be discarded on that basis.

## Debug path

The read at 19917Dh belongs to DOSMGR's interactive debug menu (trace output,
In_Debug_Chr, selection '5', strings at 19A208h). Removing this offline delta
does not by itself establish that Display PDBs works correctly. Normal Win95
acceptance and complete debug parity are separate criteria. No debug handler
replacement has been established here; do not describe all seven sites as
fully externally replaced.

## Conclusion and bounded next validation

Static evidence supports a combined data-pointer and registered-callback
adapter. It does not support a SYS-only PSP mirror or a claim that original
VMM32 already works. No prototype or new runtime test was performed in this
research stage, and the current seven-patch release remains unchanged.

Before removing the release deltas:

1. Observe early cache initialization, first 10142h use, and Sys_VM_Init in an
   isolated test installation. Confirm F240h correction precedes both first
   use and derivation, with F244h/F248h subsequently owned by original VMM.
2. Validate the two post-store service boundaries against loaded identities,
   relocation and instruction context. Reject unknown versions or incomplete
   hookup rather than silently booting a partially adapted kernel.
3. Resolve the AX=1122h adjacent-field contract, full DOSKey branch semantics,
   downstream service hooks, and VWIN32 aggregate consumers.
4. Test independent callback behavior with PSP and DTA deliberately unequal:
   DOS EXEC/exit, AH=50h/51h/62h, DTA changes, DOSKey, multiple DOS VMs and VM
   switching. Check return codes, PSP ownership, DTA and guards, not desktop
   arrival alone. Include Win16 startup and file I/O regression coverage.
5. Verify VMM32 disk identity and executable-memory integrity accounting for
   normal loader relocations/service binding. Verify only documented candidate
   data slots and owned callback state change. Decide and disclose debug-menu
   parity before claiming complete compatibility.

These are remaining validation requirements, not reported passing tests.

## Implementation experiment (owner request following the research)

The owner subsequently authorized trying the implementation. Independent
prototype sources now live in `src/addon/pdbcmp95-386`; the preceding static
conclusions remain historical research, not a production acceptance claim.
The main S27 packet and published launch packages are unchanged. Working
test installation `O:/tmp/p95` was copied from the prior owned `O:/tmp/i95`
fixture, explicitly excluding old backup artifacts; O:/WINDOWS was untouched.

Important correction from real execution: Hook_Device_Service rejects the
Get_Cur_Thread_Handle (10108h) hook in this selected runtime. The VWIN32 seam
was changed to _Register_Win32_Services (10129h), return at 8B9B6h. The earlier
call at 8B991h resolves to 8ED3Ah, which allocates a thread structure and reads
PSP through VMM service 10142h, already adapted, rather than the VWIN32 cache.

`build/pdb-external-study/runtime-cache4` passed the selected DOSONLY=0 Win95
startup/Win16 probe with the registered original-expanded VMM32 hash unchanged.
Diagnostic readiness was 31 (all three caches and both callback registrations),
faults zero, stage 6, and 1357 calls through the original VMM PSP service.
This proves hookup and basic startup only. Normal exit is not claimed: the
existing approved Win95 exit=1 boundary remains. The observer's
graphics-handshake=none is not itself a startup failure; the established
guest probe and matrix reported started and desktop-and-mode true.

Earlier attempts are retained: initial copied profile selected DOSONLY=1 and
failed pre-launch checking; the first driver returned failure and was absent
from diagnostics; a resident diagnostic revision exposed readiness=3/fault=3,
stage=5, revealing the rejected 10108h hook. This is why the prototype keeps
diagnostics resident on qualification failure. It is not a production
fail-closed policy and must not be published as such.

Machine tests under `build/pdb-external-study` use the existing local Unicorn
dependency with mocked VMM services; they are not CCPU40 runtime acceptance.
They execute original PSP read/write instructions, check unequal DTA/PSP,
one-shot and rejected callers, register/flag preservation, callback ownership,
two VM high-linear addresses, exit notification and repeated DOSKey reads.
`callback-test2.log` passed. Real guest startup uses the existing selected
CCPU40 package recorded in the matrix inputs, not the Unicorn fixture.

NTDOS's source explicitly places Exit_Code at 336h after CurrentPDB at 332h
and ConC_spsave at 334h. `doskrnl/dos/msctrlc.asm` calls the network reset
environment multiplex operation 34 decimal (22h) during process exit;
`doskrnl/dos/msproc.asm` sets Exit_Code before that path. The independent
1122h handler uses 336h rather than retaining the old adjacent 334h assumption.
Its full runtime notification behavior still needs targeted acceptance.

No release binary, patch95 delta, launch package or user installation has
been changed for this prototype. The debug-menu consumer remains unresolved.

### Bounded prototype results

[Machine-readable results](win95-currentpdb-prototype.json) bind the final
prototype source and VxD hashes, raw guest witnesses and matrix verdicts.
The candidate source is `src/addon/pdbcmp95-386/pdbcmp95.asm`; the build output
is `build/.ninja/pdbcmp95-prototype/pdbcmp95.386`. Canonical authored probes
are `test/integration/observation/pdbcmp95_cache_test.py`, `pdbcmp95_dos_probe.asm` and
`pdbcmp95_tasks.inc`. No release entry or patch95 delta was removed.

- DOSONLY=0: two real DOS VMs (IDs 2 and 3) launched, queried PSP, changed to
  a real parent PSP, restored their own PSP, and retained a deliberately
  different DTA segment. They completed successfully and Windows reached its
  known exit=1 boundary. Diagnostic counts prove exit and DOSKey dispatch.
- An explicit test-only call through each VM's normally allocated V86 far
  trampoline also returned successfully; application callback count was 2.
  This tests mechanics, not the natural caller's full protocol.
- DOSONLY=1 with that artificial callback call completed both probes but
  timed out at Windows shutdown. The existing seven-patch baseline reached
  exit=1 without the injected call. The baseline wrapper subsequently rejected
  the intentionally absent PDBCMP95 diagnostic; its matrix itself passed.
  These are not identical callback inputs and do not isolate causation.
- DOSONLY=1 natural lifecycle, with no artificial callback call: two VMs each
  yielded 500 times while holding different PSP values (parent versus own).
  All 1000 checks passed, followed by PSP restoration and intact DTA checks.
  The matrix passed with the known exit=1 boundary. Readiness=31, faults=0,
  and 4338 PSP-service observations were recorded.

The real DOSKey requests returned AX=4810h, i.e. did not take the command
buffer success path. The success, repeat-read and owner-rejection branches
are currently supported by the mocked machine tests, not real success-path
guest acceptance. Forced callback shutdown behavior, natural callback
protocol coverage, debug display and production failure handling remain
open. This is a useful six-consumer implementation experiment, not authority
to replace the released package or claim complete Windows compatibility.

VMM32 retained all seven original operands and its registered expanded-image
hash during candidate runs. This is W3 expanded representation of the
registered original contents; no claim is made that it is byte-identical to
the original compressed installation file. Normal loader relocation and
service binding remain permitted; the addon writes cache data and owned
state only, never original instruction bytes.

Final prototype machine checks and both documentation governance/link checks
passed (`build/pdb-external-study/final-check2.log`, exit 0). The previously
unindexed concurrent S27 cmdexec investigation was linked without changing
its content or disposition. Unrelated worktree changes were preserved.

## Delivery successor

The owner extended this experiment to full publication and installation. See
[delivery evidence](win95-currentpdb-delivery.md); prototype limitations above
remain historical observations rather than final release status.
