# Proposal — independent mirror-diff review and minimization

> Archived proposal: retained for historical rationale, not a current executable plan.

## Final disposition — 2026-11-22

[T483 is closed](m0-t483-closure.md). The admission, planned-S tables and temporary
exceptions below are retained history, superseded by the indexed S outcomes
and current architecture rules. They do not admit further work or approve
all remaining mirror decisions.

## Admission and objective

### Approved implementation-ownership correction — 2026-11-19

The owner approves actual inward relocation of the public host compatibility
implementations needed by C, together with their state and cleanup. Moving a
header or installing a B-to-F forwarding table is not completion of this goal.
Review both remaining outward edges and previously isolated service contracts.
Retain the six-layer architecture. B may use A and platform APIs; the later
S14 owner decision additionally admits reviewed CCPU/SAS and original USER/task
adapters in B with explicit C dependencies. It does not permit D/E/F private
implementations or a new C component. Original simulation algorithms belong in C; product
request, scheduling and lifecycle decisions remain with their product owners.

The approved [implementation migration plan](../etc/operations/t483-compat-implementation-migration-plan.md)
owns the sequential S worklist and detailed acceptance requirements. Current
owns the single active packet. The plan supersedes the earlier blanket S13
product-boundary/S14 original-owner allocation, without erasing its evidence.
No new guest code, second session state machine or mirror-diff increase is
implicitly authorized. A required net mirror increase still needs prior approval.

This proposal is admitted in the dedicated mirror-diff review worktree;
[Current](../states/CURRENT.md) owns its numeric admission and active packet.
The historical 2026-10-29 request and checkpoint below are retained as
evidence, not the current queue order or a completed review.

Independently review and minimize **all** original-source mirror differences,
including connected changes and the prior audits' admission, exclusion and
retention decisions. The shared goals are maximum justified original reuse
with ineligible originals excluded, and minimum necessary mirror differences
and autonomous implementations. Enter this review from each mirror diff;
correct prior audit or implementation mistakes rather than treating those conclusions as final.
For deciding whether a difference is connected, **runtime execution coverage
is not a criterion**: lack of a trace hit does not justify deleting a compiled
and linked path or its required compatibility change.

For a proven uncompiled file, unused header, disabled conditional branch or
unselected object/provider, restore the corresponding original bytes or
changed block where safe, subject to all consumers and applicable source
policy. For connected differences, determine whether original code can be
restored directly or with a smaller source-shaped boundary; retain only
evidenced necessary compatibility and proven original-bug fixes. Do not
delete original functionality, enable an unsupported profile to justify a
diff, or retain a change merely because a historical fixture uses it.
Preserve necessary connected changes in the same file.

## Independent second-review contract

Inherit the existing audits' and implementation task's stable finding/owner IDs, inventory, identities and
evidence, but independently inspect the actual source, build selection and
reasoning for every in-scope difference. Record the prior conclusion,
second-review decision, supporting evidence and implemented correction or
retention rationale. Previously valid measurements may be reused after identity
checks; changed inputs or counterevidence require renewed checks. Neither a
prior sign-off nor lack of a trace is a substantive independent decision.
This review may correct unjustified original inclusion or exclusion when
encountered; broader autonomous-implementation questions are recorded for
the separate project-wide implementation review, without deferring cleanup necessary to this task's repairs.

## Scope and method

1. Freeze the admission-time source identities, pinned original editions and
   actual supported production configurations. Begin with the existing MVDM
   mirror ledger, then inventory the other original-source mirror roots;
   identify any roots outside this package explicitly.
2. Enumerate each substantive diff hunk and format-only difference. Bind C
   files to actual compile commands and product input closure; bind headers
   and included C fragments to their actual consuming translation units.
3. Resolve conditional compilation using those actual commands and compiler
   preprocessing. Check all relevant consumers, not a guessed macro set.
   Cover added, removed and replaced text, macro definitions and nested
   branches. A changed conditional that selects required code is itself a
   connected change even when one of its arms is inactive.
4. Check object/library selection and linked symbols where needed. Do not
   confuse COMMON symbols, generated providers, included source fragments or
   a missing MAP file with exclusion. Do not count an unexpanded macro as
   proof of exclusion merely because ordinary `/E` omits its definition.
5. Restore proven unconnected differences to the pinned original; assess each
   connected difference against its original owner and contract, restoring or
   minimizing it where justified and retaining proven necessary fixes. Adjust
   historical test dependencies and divergence registrations as necessary.
   Keep historical audit snapshots as historical evidence, with a successor
   disposition rather than silently rewriting their meaning.
6. Report exact file/hunk counts, original/current hashes, compile/link
   evidence, restored line counts, independently confirmed/overturned prior
   decisions, retained rationale and any unresolved items separately.

## Planned S decomposition

| S | Scope | Exit requirement |
| --- | --- | --- |
| S1 | Freeze source editions, actual product graphs and prior audit/implementation records; independently inventory all mirror roots and differences. | Every hunk has a stable identity, consumer/connection classification or explicit unresolved investigation, and prior decision where applicable. |
| S2 | Independently review and restore proven unconnected file, header, branch and provider differences. | All consumers and conditional selections are checked; original restoration is verified without harming connected changes or supported configurations. |
| S3 | Independently review connected mirror differences by original owner and minimize each safely. | Original contract and smallest feasible binding assessed; necessary fixes and retained differences have evidence; relevant normal, negative and teardown tests cover changes. Split by complete owner as needed. |
| S4 | Reconcile reversed admission/exclusion decisions, affected tests, registrations and handoff to the project-wide review. | No prior decision is accepted solely on prior authority; related corrections are implemented and residual broader implementation findings have stable IDs. |
| S5 | Independently reconcile the complete hunk ledger and run applicable build, regression and delivery gates. | Every difference is restored, minimized or justified; source/build identities, limitations and evidence are recorded for the separate project-wide implementation review. |

These are proposed stages; admission may split them into sequential bounded S
packets without dropping review coverage or altering the active T.

Follow [source policy](../etc/operations/policy/source-policy.md), preserve
unrelated work and never modify or rebuild guest images. Do not introduce
runtime coverage requirements into this audit.

## Existing progress — side-conversation checkpoint

This is a checkpoint, **not a completed branch/link audit**. Rebind it to
the actual source and graph identities at admission; the main task continued
editing during the investigation. No candidate product was built or released
by this side conversation.

### File-level restoration already performed

Initial SHA-256 comparison found 203 differing MVDM host C/H files. Four were
restored byte-for-byte from `O:/repos.external/OpenNT/base/mvdm`, after checking
the source against `docs/etc/evidence/historical-audits/mvdm-audit/frozen-file-reconciliation.csv` and
checking that the destination had no unrelated textual edits. All four hashes
were verified after writing; the scoped `git diff --check` passed.

| Mirror-relative file | Finding and restoration | Restored SHA-256 |
| --- | --- | --- |
| `inc/vdmtib.h` | No occurrence in examined production include dependencies; restored original include and formatting. | `A5CE8099CC9F560EF1B4AB9C0AB9B338021D928B977545A09212E1E67A6703AA` |
| `softpc.new/host/src/nt_aorc.c` | Not selected into production; production uses generated `accessfn.c`. Restored original declarations/definitions and bytes. | `7816128FBD968703F2F7B478B0992902F522F9C6853CA166EB69A904CD965061` |
| `wow32/wkglobal.c` | Not selected into production; difference was newline-only. Restored original bytes. | `7B7E81EDAE26D68F6577A4928274FF7244637807805B268E62D4EE3CE3E7A1E9` |
| `wow32/wklocal.c` | Not selected into production; difference was newline-only. Restored original bytes. | `88FAEB38403ED790FF538383125B7BF1481A125D1F3F9C69F79BC1E6E1EF6ECB` |

Before restoration, the two substantive changes accounted for 40 added and
72 removed lines under Git's end-of-line-insensitive comparison. The other
two files were identical after CRLF normalization. The four restorations
reduced this C/H difference census from 203 to 199. This does not mean 199
files contain unconnected differences. Their submission belongs to the main
worktree delivery; this side conversation did not commit or push them.

`tools/build/Generate-T335S3WowCallbackCcpuNinja.mjs` still directly compiles
`nt_aorc.c` for a historical fixture. Its dependency needs reconciliation;
the fixture was not rebuilt here. It does not establish production selection.

### Compiler-based investigation performed

Read the current `build/.ninja/msvc-x86-release/worker` and `wow32` Ninja
graphs and the NTVDM/WOW32 MAPs. Checked `ntvdm.exe`, `wow32.dll` and
`VDMREDIR.dll` input closure; the redirector target is case-sensitive in Ninja.
The redirector link rule has no MAP output, so missing MAP symbols are not
evidence that its objects are unused.

Ran serial, read-only MSVC `/E /C` preprocessing with actual Ninja compile
commands for **149 directly compiled differing C translation units**, all
with exit code zero. No object or executable was produced. Collected emitted
source locations across 539 MVDM files and compared changed-line ranges with
the recorded conditional scopes. The census contained 199 differing C/H
files; included C fragments and headers are not independent translation units.

This scan produced candidates in the following **15 files**, not 15 proven
unused files. Most also contain necessary active changes. The output was
observed in the side conversation, not saved as a machine-readable receipt;
rerun a reproducible observer before using these counts as closure evidence.

| File | Candidate inactive change or check required |
| --- | --- |
| `dpmi32/dpmiint.c` | `i386` arm changing CX:DX publication of `VdmTib.PmStackInfo`. |
| `inc/softpc.h` | `i386` register declarations/calling conventions, `IntelBase` declaration and a macro continuation; verify all consumers and macro handling. |
| `softpc.new/base/ccpu386/c_main.c` | Decode-diagnostic block, non-PROD SAD event handling, and PIG setjmp change. |
| `softpc.new/base/comms/printer_.c` | Setup diagnostic call inside the MONITOR arm. |
| `softpc.new/base/keymouse/keybd_io.c` | Scan reported non-MONITOR `sas_loadw` changes absent: suspicious mapping result requiring manual preprocessing reconciliation, not an approved restoration. |
| `softpc.new/base/video/egawrtm0.c` | Prototype changes in the inactive alternative to `A_VID || CPU_40_STYLE`. Preserve active selection changes. |
| `softpc.new/base/video/egwrtm12.c` | Corresponding inactive alternative writer prototypes. |
| `softpc.new/host/inc/cfpu_def.h` | Big-endian FP64/FP80 layout changes; verify consumers and distinguish inactive-arm changes from necessary active layout selection. |
| `softpc.new/host/src/config.c` | MONITOR-arm candidate appears formatting-only in independent diff; do not count as a substantive defect. |
| `softpc.new/host/src/nt_bop.c` | Loader replacement in the `i386` arm of `SafeLoadLibrary`. |
| `softpc.new/host/src/nt_event.c` | X86GFX-arm change to blocked/fullscreen condition. |
| `softpc.new/host/src/nt_fulsc.c` | X86GFX-arm system-directory replacement. |
| `softpc.new/host/src/nt_msscs.c` | Non-CPU40 arm spacing change; separate formatting from the necessary changed selector. |
| `vdmredir/vrnetapi.c` | DBG-only changed diagnostic arguments. |
| `vdmredir/vrnmpipe.c` | DBG-only changed diagnostic format/arguments. |

No conditional-block candidate above was restored in this side conversation.
The scan is not exhaustive proof: deleted-only hunks, macro definitions,
partly active hunks, header consumers outside the changed-C sample and
function-level linker elimination need explicit checks. Do not turn this
candidate list into a final count without those checks.

### False positives already excluded

- `dos/dem/demdata.c` and `softpc.new/base/ccpu386/localfm.c` have linked
  COMMON symbols: `_dta_location`, `_current_pdb_location`, `_Cpu`, `_Video`.
  Absence of an object name beside those symbols is not a disconnected file.
- `vdmredir/vrnetapi.c`, `vrnmpipe.c`, `vrremote.c` have explicit objects on
  the `VDMREDIR.dll` link edge. They are not disconnected whole files.
- A header labelled `not-directly-compiled` is not thereby unused.
- Isolated XADD experiment changes under `build` were not production mirror
  changes and must not inflate this inventory.

## Delivery and closure

Produce a finite per-hunk disposition with no unchecked exclusions described
as complete. Restore confirmed unconnected differences, reconcile affected
tests and registrations, and verify exact original bytes for whole-file
restorations. Run appropriate cached builds and checks under the execution
rules; byte restoration of unselected source alone does not justify a new
product release. Any affected connected build requires its corresponding
validation. Finish with a truthful diff-reduction report and governed commit
and push when this candidate is admitted. Do not disturb the active T to
perform this queued work.
