# S23 P12 DPMI declaration and dispatch review

Fixed XP SP1: a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Files 29 and 30 in the current ordered host audit. This is source review;
final-package delivery evidence is recorded separately. Original guest unchanged.

## dpmi32.h

XP blob48f7629d2d40005a89ff21f20476bfc09c876923. Eight points/18 changed
lines remain. No source edit and no declaration moved into another component.

- X00159 selects the original emulator globals rather than the native kernel
  VDM TIB fields. data.c owns these globals; stack.c/DOSX initialization and
  interrupt returns consume them. Restoring only _X86_ selects different state
  storage because the host compiler is x86 but the guest CPU is CCPU.
- X00160/X00161 retain the original LDT definition for non-x86 and avoid a
  second definition on x86. The actual SDK10.0.22621.0 winnt.h:8334 defines
  _LDT_ENTRY. The original outer non-x86 arm did not include it on x86;
  admitting the emulator arm requires this narrow guard, not a copied type.
- X00162 must read the guest descriptor, not execute host LSL against the
  same numeric selector. Consumers: buffer.c and dpmiselr.c.
- X00163 must reload CCPU segment caches after descriptor changes. Original
  FlushSelectorCache in dpmiselr.c reloads CS/DS/ES/FS/GS/SS as applicable;
  restoring the native TRUE macro removes those updates. int31.c and
  dpmiselr.c are actual callers.
- X00164 exposes GetDescriptorMapping to CCPU. SetShadowDescriptorEntries
  uses it for guest DIB/WinG mappings that are not IntelBase-plus-offset.
- X00165 declares the shared explicit-width frame calculator. Software INT
  frame width comes from the registered handler, independently of application
  and stack widths; existing BuildStackFrame remains the original-ABI wrapper.
  Real fixture case187 covers all application/frame/stack width combinations
  and rejected frames. Removing the prototype loses the exact caller ABI;
  replacing the call with the wrapper loses independent handler width.
- X00166 selects FlushSelectorCache's VOID prototype in the opposite arm
  from DpmiSetX86Descriptor. It cannot be assessed as only the unused latter
  declaration: restoring the guard removes the actual cache-refresh prototype.

These are pending owner decisions, not owner-approved retains. Existing line
corrections accompany actual declaration insertions; line drift alone is not
necessity evidence. No broader SDK/type replacement is introduced.

## dpmiint.c

XP blob0893ad911182976ad213fba7f9917236cbb741a3.
Restore original nested exception-emulation dispatch, harmless formatting and
original excluded-body extent. Remove redundant diagnostic directives, unused
c_getVM declaration and added explanatory comments. Remove the extra local
CPU_40_STYLE/CCPU helper guard: the original enclosing emulator arm already
selects this implementation and its caller unconditionally uses the helpers.
This removes a redundant conditional, not a new supported CPU configuration.

Remaining functional groups and their concrete consumers:

- X00167: CPU/device declarations, single VdmTib storage and synchronous
  printer view. mvdm_standalone_worker binds the provider before worker entry;
  compat/mvdm_vdm_tib binds the current host TEB to that record and
  mvdm_monitor_printer consumes the typed view. Original private kernel TEB
  storage is not the standalone modern host provider. Case184 covers record,
  printer mode/buffer ownership and thread binding. No queue or second state.
- X00168/X00171/X00186/X00190/X00194: native kernel VDM registration,
  publication and fast-return paths are not CCPU providers. Keep original
  emulator callbacks/guest IRET path and the original conditional structure;
  excluded native bodies remain #error. Their guards remain measured diffs.
- X00170: original 32-bit fault reflector writes CS at frame+4 then overwrites
  it with FLAGS at frame+4. FLAGS belongs at +8 in the 12-byte IRET frame.
  Retain this concrete frame-layout bug fix, not a generic safety check.
- X00173/X00174/X00183/X00195: one DOSX ownership predicate shared by all
  three dispatch entries. LDT/IDT initialization and active GDT/LDT identity
  must match; WOW mapping ownership is resolved by its existing page domain.
  Initial DOSX setup alone does not give it ownership of a later guest VMM.
  Case185 exercises uninitialized/mismatched contexts through all entries;
  original Win31/Win95 desktop and fullscreen regressions are Full gates.
- X00175-X00180: preserve registered-handler frame width, full stack-pointer
  result and defer FLAGS updates until frame acceptance. The original wrapper
  uses CurrentAppFlags, which is a different width source. Rejected dispatch
  must leave CPU state untouched. Existing case187 validates the calculator;
  Full supplies actual guest transitions, not just synthetic frame evidence.
- X00184/X00185/X00196/X00198/X00199: delay FLAGS mutation until acceptance;
  successful instruction emulation keeps pre-fault FLAGS semantics. A failed
  nested fault frame restores saved ESP because EndUseLockedPMStack restores
  the outer stack only at depth zero. Case185 covers rejected frame/state.
- X00202-X00213: bounded fetch from the active guest code mapping; decode
  complete scalar CLI/STI/IN/OUT before side effects, use existing CPU/device
  providers, advance the actual decoded length and preserve IRQ/debug boundary.
  A contiguous host alias is not guest paged instruction memory. Real DOS4GW
  CPL3/IOPL0 STI is documented by the earlier GOOD/BAD experiment; the original
  emulator lacks the needed scalar handling. Existing cases181/182 cover48
  scalar combinations and16 boundary/rejection cases, including cross-page
  fetch, length15, unsupported/LOCK instructions and no premature port I/O.
  Cases177-180/183 cover completion/trap/IRQ semantics; actual NESticle menu
  is required in Full. Unsupported string I/O and privileged instructions are
  still rejected; this review does not claim newly implemented capability.

All residual line directives are metadata attached to retained adaptations,
not independent justification for retaining functional differences. The audit
removes the now-redundant ones after original control-flow/layout restoration.
The original emulator implementation and eight #error arms remain; no guest
change, new outer dependency, queue, duplicate implementation or ABI added.

## Verification boundary

Initial builds/publications preceded the final redundant-directive sweep and
are intermediate candidates only. The sealed source, runtime-sealed package,
census-sealed and final Full receipt are the only final-delivery identities.
No complete Full was run on the intermediate candidates.

## Final verification

Cached full build0; dual26 installed hashes match runtime-sealed. Core61cases
and Full28/28 pass without whole-suite retry. Original guest1746 byte-exact;
all3086 source hashes agree with census. dpmiint.c47/256 to34/224, net-13/-32;
raw51/346 to55/352 because excluded-body extent was recovered. All eight
exclusion mappings resolve. Header8/18 unchanged. Cumulative audit reduction
89points/233lines; review30/429files and213/7321initialpoints. Remaining42
points in these two files are pending owner decision, not approved retains.
[Receipt](s23-p12-result.json).

## P13 files31-34

No audit restart: this continues the existing DIR cursor. Current EXECUTION
clarification is synchronized into S23-S25 and CURRENT; old normalized metrics
are historical reconciliation only, not the primary byte-sensitive census.

- dpmiint.h XP888670dbd19438fdbba88196e8bcf0e8dcb8adb6:3/6 unchanged.
  X00214 admits the original register tables to the CCPU build; DpmiOp0f
  consumes them. X00215/X00216 correct register-index3 from ECX to EBX;
  x86 ModRM encoding3 denotes EBX. Original restoration writes/reads the
  wrong register. Existing real instruction cases exercise this table.
- dpmimemr.c XP91f681de005a657430673d065823ebac4cd62c46:4/25 unchanged.
  X00217-X00220 select ExtMemSA for allocation/free/reallocation/query as one
  ownership domain. Actual current XMS compile flags omit i386; original
  XMSInit first reserves the configured XMS span through VdmAllocateVirtualMemory,
  then suballocates it. The generic Vdm provider's exhausted result is NO_MEMORY,
  not NOT_IMPLEMENTED, so original DPMI calls cannot fall back to that reserved
  pool. Redirecting shared Vdm APIs also changes WOW/EMS consumers; it is not
  an equivalent smaller fix. No new allocator or copied fallback algorithm.
  Historical T407/S9 evidence is reused only after checking current XMS flags,
  XMSInit and nt_mem provider bodies. Four operations must remain coherent.
- dpmimscr.c XP5054639bf1a45674dc2f45be031f812a105c223e:1/2 unchanged.
  X00221 selects original emulator zero BX/DX/ES rather than native kernel
  GetFastBopEntryAddress. Actual CCPU initialization invokes it; P11 checked
  the same consumer. No new investigation of the already-proved boundary.
- dpmiselr.c XPe8641305844f909e98746e223cd577272c6437b6:9/62 to8/51.
  X00226 removed; X00225 reduced. Restore excluded native-body extent and
  remove redundant line directives in one whole-file pass. Added explanation
  comments are recorded here instead. Selected executable/preprocessor token
  sequence remains identical after stripping comments/line metadata.
  X00222 supplies exact CPU/cache prototypes and emulator mapping-list guard;
  X00223/X00227/X00228 select original CCPU mapping/cache algorithms instead
  of native kernel operations. X00225 retains native LDT-publication exclusion.
  X00224/X00229/X00230 publish/rebind separate DOSX GDT/process LDT images.
  Original dxboot moves/frees descriptor storage; GDT0040 is the fixed BIOS
  data selector; process LDT free-list words must not become present CPU
  descriptors. Existing descriptor-domain and monitor cases186/187 exercise
  these actual providers and widths. No second algorithm or outer dependency.

All16 residual points remain pending owner decision, not approved retains.
No original guest changed. Source review34/429files,230/7321initialpoints;
remaining7091. P13 local delta-1point/-11lines; cumulative would be90/244
once final package tests and delivery complete. Non-guest1340/801/823/517,
8125points/45470lines. Two error arms remain correctly paired.

### P13 final verification

Cached full build0 and dual26 hashes pass. Rebuilt descriptor-domain fixture
and61 real CCPU/DPMI cases pass; final-package Win16 directory/startup/exit and
actual NESticle menu/Escape pass. All3086 current source hashes and census agree.
Guest1746 byte-exact. Current non-guest1340/801/823/517,8125points/45470lines;
P13 delta-1/-11; cumulative delivered90/244. Original excluded-body layout
accounts for raw10/68 to9/59; nonerror9/62 to8/51. Governance is rechecked
with final receipt. [Receipt](s23-p13-result.json).

## P14 file35: dpmi32/i386/dpmi386.c

Fixed XP blob: 2d55fb7da5272e46bc20f8e53580b244e95b7eea. Whole-file
review covers X00231-X00233; it does not restart prior files. Before raw and
nonerror measures are 3points/219lines; the final candidate is4points/131lines
(delta+1point/-88lines). There are no error exclusions. The added point is a
small diagnostic boundary inside a recovered complete function, not a new
exclusion or a declaration-fragmentation strategy. Standing approval for a
single small added point applies; residual necessity remains registered.

### Complete-unit dispositions

- Restore DpmiSetX86Descriptor (XP lines33-123). Previous S7 compilation lacked
  three types. Two VDMSET types now exist in the migrated vdm.h; the remaining
  PROCESS_LDT_INFORMATION declaration is copied verbatim from fixed XP
  public/sdk/inc/nti386.h:492-496 into the existing C-consumed dpmi_host.h.
  No new type layout, kernel provider, function signature or algorithm is
  invented. Its native caller remains in the already-excluded native branch;
  lack of a selected caller does not justify deleting a compilable original.
- A real complete-file cached build failed with C2065 VDP_LEVEL_ERROR and
  C4013 VDprint (build/t485-s23/p14/build-attempt1.log). Those macros are under
  original softpc.h's i386 branch, and VdmDebugLevel has no product definition.
  Bind only this diagnostic to existing DbgPrint; keep the original error,
  free and return order. This drops native log-level filtering in an unselected
  native LDT helper; it does not claim kernel LDT service availability.
  NtVdmControl's existing STATUS_NOT_IMPLEMENTED boundary remains unchanged.
  Adding a second diagnostic state/global merely to retain the macro is larger.
- Sim32pGetVDMPointer, ExpSim32GetVDMPointer and VdmMapFlat remain omitted as distinct complete units. Selected
  softpc.new/host/src/sim32.c already defines all three production symbols
  (169,192,229). The native originals return identity linear addresses / the
  native FlatAddress table and BIOS address0x400. The CCPU provider instead
  resolves emulated address/video/mapped-memory domains. Restoring both gives
  duplicate definitions; replacing CCPU with native addresses violates the
  actual memory contract. No filename-specific behavior or new pointer path.
- DpmiSetDebugRegisters keeps the original body with the existing B service
  binding. DpmiGetDebugRegisters uses the actual CCPU capture provider at
  c_main.c:4686, preserving DR0-DR3/DR6/DR7 ordering. Original
  ThreadGetDebugContext belongs to native v86 monitor state and has no selected
  implementation. Its sole current DPMI caller supplies a six-DWORD local array
  (int31.c:1079); remove the extra NULL guard with no original contract need.
  The pending output remains required by the actual capture callback. Moving
  these same lines into an additional wrapper would only hide the difference.

X00231 retains exact existing setter/getter interfaces plus the original line
mapping. X00232 shrinks to the three proved native-pointer omissions. X00233
shrinks the getter. New X08219 records only the diagnostic binding. All residuals
remain pending owner decision, not approved retains or unfinished investigation.
#line31/114/243 map the preserved original lines after the three insertions or
omissions; their necessity is bookkeeping, not an independent retention reason.
No original guest, exception ownership, CPU privilege or descriptor algorithm
changes. Final-package validation and delivery are recorded in the P14 receipt.

### P14 final verification

Cached full build0, dual26 hashes, debug binding and descriptor fixtures,61
CCPU/DPMI cases, real Win16 startup/exit and NESticle menu/Escape pass.
All3086 source hashes agree; guest1746 exact. Non-guest1340/801/823/517,
8126points/45382lines. Delta+1/-88; cumulative net reduction89/332.
[Receipt](s23-p14-result.json). No complete restoration is claimed for the
three partially reduced original points.

## P15 files36-37: INT21 and mode transitions

Both whole files were reviewed before one cached build. This batch preserves
all selected functional tokens and all original branch conditions/error exclusions.
Original-body extent is retained as blank space inside the already-excluded
bodies, allowing redundant diagnostic directives to disappear. No new exclusion,
function deletion, queue, wrapper or runtime provider is introduced.

### int21map.c: 30points/60lines to19points/48lines

XP blob f796bbff2c998c5fe87a226253054498d832e261. Raw40/99 becomes32/100;
nonerror delta-11/-12. Raw lines grow by one because excluded-body padding is
counted raw; it is not a functional increase. All ten original error arms remain
paired. Prior S9/S38 evidence is rechecked against current consumers, not treated
as fresh final-package passes. Remaining points have these specific contracts:

- X00234/X00244-X00246: AH59 returns ES:DI, not ES:BX. The original
  NoTranslation table entry loses the protected descriptor conversion. The
  existing ReturnESBX translator now selects the correct width-specific DI
  setter only for AH59. S38's real error-pointer and poisoned high-EDI witness
  prove the required pointer result; no copied translation algorithm.
- X00237/X00240/X00242: AH06 and AX0C06 with DL=FF report empty input in ZF;
  original PASS_CARRY_FLAG_16 restores only CF, discarding DOS's ZF. S38 recorded
  FLAGS3246 returning3202. AX6300 similarly needs existing ReturnDSSI even with
  non-DBCS build selection; S38 compared the real and protected returned pointer.
- X00238/X00239/X00241: save DS/ES and reload unchanged selectors after the
  real-mode call. CCPU load_pseudo_descr replaces their hidden attributes;
  DpmiSwitchToProtectedMode restores CS/SS, not those hidden data-segment caches.
  Do not overwrite selectors deliberately changed by a return-pointer API.
- X00248-X00250: EXEC AL1 returns eight bytes of SS:SP and CS:IP in the
  parameter block. Copy only successful load-only results back to their original
  owner before freeing the bounce buffer. S38 observed A5 sentinels remaining
  without this copy, and valid returned entry/stack values after it.
- X00257: IOCTLMap2Bytes must use DS:DX/EDX. Original DS:0 discards the actual
  caller offset. X00258/X00259/X00261 admit the existing DOS metadata pairs
  46/66 and47/67 and map their25/2-byte packets. X00262 initializes format42's
  length to5/7 based on packet flags rather than using uninitialized Length.
  test/integration/observation/dpmi_ioctl_boundary.c records actual buffer lengths and
  balance around the real translator, with a test-only device token and no disk
  writes. These are packet-contract fixes, not application-name exceptions.
- X00263: a32-bit track packet's selector at+13 lies outside the13-byte
  BufferedPBlock copy. Read it from the original ParameterBlock instead; the
  offset still comes from the copied bytes. Retaining the original read would
  access outside that copy. The existing controlled track witness checks transfer.

Removed X00235/X00236/X00243/X00247/X00251-X00256/X00260. One explanatory
comment is recorded here instead. All19 residual points remain pending.

### modesw.c: 22points/68lines to18points/59lines

XP blob ffcdfdb86acae2f1daee0686a70b5b190e099fea. Nonerror delta-4/-9.
Two original kernel-i386 arms remain excluded, with no predicate expansion.
The retained contracts were checked against current CCPU, DOSX and page owner:

- X00264/X00265: exact prototypes and B page-domain leave operation. The
  actual callbacks at ntvdm-exe/softpc/mvdm_dpmi_binding.c register B's
  mvdm_softpc_wow_page_domain.c implementations. Leave restores DOSX GDT and
  disables PG before real-mode access; reenter restores CR3/PG and WOW GDT.
  This is an existing selected address-domain boundary, not F forwarding.
- X00266/X00267/X00268/X00272/X00285: host _X86_ does not mean native V86
  monitor. Retain original software branches for CCPU. c_setMSW changes CR0;
  it does not reset CPL or all data/stack caches. load_pseudo_descr resets
  limit/write/read/expand-down/default-width/DPL; original SS-limit-only update
  leaves other protected attributes live. The callback path also retains the
  original emulator IOPL handling. Two positive and two negative guard checks
  continue validating selected/rejected branches and original error lines.
- X00271/X00276: RF/NT must clear before PE. Existing PM-entry contract checks
  131074 flag combinations/order cases; it is a sequencing fixture, not proof
  of CPU execution. Existing real CCPU and DOSX package tests supplement it.
- X00277/X00278: select DOSX GDT/IDT and enter PE before loading protected
  selectors; then restore WOW page ownership. Reuse the current IDT-provider
  and separate GDT/LDT shadows. S6 real WINMINE trace and selector-domain
  counterexamples prove native descriptor/identity assumptions insufficient.
- X00279-X00284: change mode before selector loads, and SS before ESP when
  returning protected. CCPU load_stack_seg checks PE/VM and either loads a
  paragraph base or validates the protected descriptor. Ordering therefore
  changes address/validation semantics; moving only line directives is safe,
  restoring native ordering is not. Existing PM-entry/descriptor cases apply.

Removed X00270/X00273-X00275. X00269 retains only the rejected-arm line anchor. Inline register-index comments were
removed without changing function tokens. The guard fixture generator formerly
matched exact redundant #line strings. It now extracts each actual condition
through its endif and verifies the named rejection, supplying the known original
start line to the generated fixture. No test is removed or weakened to a pass.
All18 residual points remain pending owner decision.

The local proof and census are under build/t485-s23/p15. File review37/429,
285/7321initial points,7036 unreviewed. Pending181 audit+12audio=193;
approved retains0. Final net-15points/-21lines; final package verification
and publication identities belong to the P15 receipt. Guest1746 unchanged.

The first negative guard check correctly rejected the native branch but reported
116 rather than110: a #line in a skipped arm is ignored by the preprocessor.
Restore that arm's own #line110 and shorten its blank span; the selected code
and selected logical lines stay unchanged. Initial text-only mapping was
insufficient; the actual failed compiler output is retained. This is metadata
for the already-proved kernel boundary, not independent justification to keep
any functional difference. Final guard checks use the corrected source.

### P15 final verification

Final cached build0,dual26 hashes,actual branch guards2positive/2negative,
61CCPU/DPMI cases,real Win16 startup/exit and NESticle menu/Escape pass.
Existing131074-case PM-entry and descriptor fixture passes are retained after
metadata-only correction. No full-suite repeat. Non-guest1340/801/823/517,
8111points/45361lines;delta-15/-21;cumulative delivered reduction104/353.
All3086 hashes agree;guest1746 exact. [Receipt](s23-p15-result.json).

## P16 files38-40: DPMI declarations, state and stack

This is the40-file Full checkpoint. All three files and their coupled existing
fixture changes are complete before cached compilation. No original guest change.

### precomp.h / X00286

Fixed XP blob eb50c9f2e37aba6e61b37457d1eb94d3a520f307. Nonerror1/11 to1/7.
Remove the CCPU-only outer guard and the redundant local-context ifndef: CCPU is
the sole selected CPU for this DPMI component; there is no alternate product
provider to select. The complete cached product build verifies this simpler
binding rather than preserving an unused conditional configuration.

The remaining getMODE override is necessary because original nt_vdd.h:258 tests
PE alone. In VM86, PE=1 and VM=1; passing VDM_PM to VdmMapFlat would interpret a
paragraph as a protected selector. Current CCPU state supplies both bits. The
empty DECLARE_LocalVdmContext replaces the native TEB/VDM_TIB macro that is not
provided by the selected non-i386 SoftPC branch. No host TEB emulation is added.
The three declarations name data.c's GDT/LDT shadows, dpmiselr.c's existing
binder, and data.c's DOSX IDT descriptor reader. Actual consumers are dpmi32.c,
dpmiint.c and modesw.c. P12/P13 descriptor ownership evidence proves why native
host descriptor identity cannot replace them. Moving declarations elsewhere
would not remove the ABI obligation and would obscure this shared owner.

### savestat.c / X00287

Fixed XP blob656631660f6b85303bb7144bdcb86c1e904617c1. Nonerror1/1 to0/0.
Preserve the original literal #if0 exclusion; restore its eight-line body extent
using the existing error marker and blank lines. The following #line128 is then
redundant and removed. Save/restore function tokens, segment order and state
stack are unchanged. Raw2/10 to2/14 includes the excluded body's padding;
this is not restoration of that excluded diagnostic code or a functional growth.
File is now identical after its one proved error-body exclusion.

### stack.c / X00288-X00292

Fixed XP blob53b1683f878c7d4584330006c4d3d389806dde90. Nonerror5/20 to3/17.
X00288/X00289 retain one width parameter around the original stack algorithm.
The old BuildStackFrame wrapper still uses CurrentAppFlags. The software
interrupt entry instead passes the handler's VDM_INT_32 flag. Application bitness,
handler frame width and SS default size are separate axes; using app flags for
all three corrupts mixed-width frames. Existing dpmi_swint_selected_fixture.c
checks all eight combinations, actual frame contents, and descriptor limits.
No duplicated stack algorithm or second state machine is introduced.

X00290 is minimized: restore the original *pNewSP assignment and VdmMapFlat
ordering, remove the extra !rc early return, and retain only a NULL-map check.
The original code already returns rc for invalid limits, and every actual caller
uses the stack outputs only after TRUE. Those outputs are caller-local variables,
not CPU/guest state. Original output writes on failure are not themselves a bug.
The modern CCPU VdmMapFlat can actually return NULL for absent memory, invalid
mode/selector, failed page translation or an out-of-range physical address;
without the remaining check a TRUE result leads callers to write through NULL.
This is a real provider boundary, not generic defensive hardening.

The existing selected dispatcher fixture now separately returns NULL from its
VdmMapFlat provider and asserts FALSE with CS/EIP/SP/FLAGS unchanged. Obsolete Sim32 alias cases were removed: the selected stack path no longer calls that provider. The fixture establishes actual DOSX descriptor ownership. Case187 retains invalid-limit/unmapped-stack rejection and CPU-SP checks; local outputs on FALSE are not a consumer contract.
X00291's deleted original statement is restored. X00292's trailing line anchor
is replaced by the immediate original247 mapping in the remaining check point;
there is no independent reason to retain a trailing fragment. No error exclusions
exist in stack.c. Selected function ownership and original diagnostic mapping
remain coherent; restoring output order does not weaken frame-limit rejection.

Pending residuals are X00286/X00288/X00289/X00290, not approved retains.
Removed X00287/X00291/X00292. Source review40/429,292/7321initialpoints,
7029 unreviewed. Local delta-3points/-8lines; delivery and the final Full result
are recorded separately. Current non-guest1340/801/824/516,8108/45353.

P16 delivery evidence is [the final receipt](s23-p16-result.json). Full28/28 is a
consolidated result: retain guest-media/Win31 passes, run outstanding24 gates,
and rerun only Win95 with documented controls. Current installed registry fails
both P16 and unchanged P12 before the guest probe. SYSTEM.DA0 and USER.DA0 match
P12's SYSTEM.DAT and USER.DAT hashes exactly. Only in the owned test copy, those
two inputs are restored and relocated by the existing PATH95 tool. Current P16
then passes desktop/probe, actual window/fullscreen roundtrip and accepted exit1.
This identifies the changed pair of registry inputs as sufficient to explain the
observed startup failure; it does not identify an individual registry value or
claim O:/WINDOWS repaired. No guest binary or product code changed for this retry.
The first duplicate-output preparation rejection and q95 ownership conflict are
recorded as tests not started, separately from genuine guest protection errors.