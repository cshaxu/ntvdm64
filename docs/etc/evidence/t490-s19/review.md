# S19 LFN time necessity review

## Scope and inputs

Initial read-only production review against main 2c12d1c49 and the uncommitted
win95-lfn-adapter worktree rooted at commit 2b178e5fe. No addon import,
original guest modification, build or publication was performed in that initial
review. The owner subsequently authorized the implementation recorded below.

## Necessity verdict

A correction is necessary at the independently authored LFN enumeration
boundary. Main search_request copies native WIN32_FIND_DATAW timestamps
unchanged; its VxD accepts SI=0 and copies that metadata to the guest.
The original DOS file-date route exposes local DOS dates. Guest Windows
interprets those dates using its own timezone. Passing host UTC directly
bypasses that guest interpretation and disagrees with the original route
when host and guest timezone assumptions differ.

Source anchors: src/addon/lfncmp95-vdd/lfncmp95.c search_request;
src/addon/win95-drv/lfncmp95-386/lfncmp95.asm search_output;
src/mvdm-host/dos/dem/demlfn.c dempLFNConvertFileTime and
src/mvdm-host/dos/dem/demhndl.c file-time handling. The original DEM function
explicitly distinguishes DOS local fields from Win32 UTC; it does not prove
that host UTC may replace the guest's own conversion policy.

Neighbor time-provider-control.json records the same installed-control,
TIME95 and runtime with driver selection as control variable. With LFN,
DDEML/MCICDA/WINASPI report local next-day01:50 against DOS09:50; without
LFN, all report09:50. Guest AX71A7 agrees with the latter. This is cross-API
observable inconsistency, not merely a failing fixture or a preferred display.
The side evidence identifies runs77/79; invalid run78 is excluded.

## Candidate disposition

The candidate keeps one search provider, packs host-local DOS dates in the
private request and invokes the existing guest AX71A7 conversion through
the previous protected-mode handler. It does not set guest timezone or add
an offset cache. The three changed product files are lfncmp95.c, request.h
and lfncmp95.asm, all addons; mirror delta would be0 points/0 lines.

The direction is appropriate, but source necessity is not blanket acceptance
of every candidate detail. Before import verify pre-1980 clamp differences
from original DEM (UTC threshold versus local-year threshold), dates beyond
2107, hundredths/odd seconds, zero timestamps, all three timestamp fields,
client-frame restoration, partial output and search-handle cleanup on failed
conversion. Main accepts only SI=0; private action1 must not alter that public
selection. Original DEM DOS packing rounds and clears the high DWORD;
candidate flooring plus hundredths is a separate preservation choice, not
byte-identical recovery of that original implementation.

## Evidence limits and next step

Neighbor run81 and run83 confirm agreement after conversion. Odd-second
native test first failed, then passed after flooring the even-second base.
Run83 uses revised DLL68717963 and VxD2D5748BF; current neighboring release
VxD remains58399CF2 and its DLL is7E377F8A. Thus current release assets are
not the tested pair and must not be copied as an accepted whole.
These are reviewed side receipts, not new main-tree runtime results.

At the initial review boundary production was unchanged. The later authorized
implementation and its verification are recorded below, superseding that status.

## Implemented shared provider (owner-authorized continuation)

The owner explicitly authorized implementation with identical DOS/LFN
logic and semantics. The final production route is:

host FindFirst/Next metadata -> original worker dempLFNConvertFileTime(dtfDos)
-> original guest AX71A7 -> caller FILETIME.

The original function is already compiled from demlfn.c and its epoch is
initialized by DemInit/dempInitLFNSupport. private-exports.def exposes that
same function; no mirror source, initialization or original algorithm changes.
The VDD resolves it alongside existing worker providers and refuses an older
worker without the export. It reuses its existing native_error status adapter.
No new timezone state, host date algorithm or provider registry is introduced.
The neighboring dos_find_time implementation is NOT imported. Its clamp,
flooring and hundredths behavior are replaced by original DOS enumeration
precision. Private action0 remains the old native representation; the VxD
requests action1 but still admits only public SI=0. All three timestamp fields
use the original provider before the result is copied out. A failed first
conversion closes the newly allocated search; a next-result failure does not
close the caller's existing search. Guest-frame save/restore and conversion
calls derive from the neighboring authored VxD candidate.

This is parity with the original DOS LFN enumeration contract, not a promise
that every original DOS API has identical range handling: the original
ordinary AH57 handler has its own unchanged error path. Sub-two-second host
precision is deliberately not advertised as original DOS enumeration behavior.

## Main verification

- Cached full host build passed (build/s19-host-build.log); addon/VxD builds
  passed. Host13 images were staged and published to both canonical locations;
  addons only to assets/release. No original guest image changed.
- The native contract projects the actual original function from current
  demlfn.c rather than maintaining a copied test algorithm. It checks odd
  second rounding, earliest date, native-format preservation and invalid
  format. Actual DLL dispatch compares all three packed fields to that
  provider; invalid time confirms first-search failure cleanup. Final native
  contract and32 failed-load repetitions passed on published LFNCMP95.DLL.
- The restricted execution environment first failed the existing directory
  rename case with error6. The same code passes in normal host execution;
  this is not a time-provider regression or a reason to alter production.
- An authored Win16 probe is imported with its parser and normal build wiring.
  The parser now requires byte-equivalent FILETIME from enumeration versus
  original DOS/AX71A7, as well as matching local conversion, not only API success.
  Main isolated Win95 produced all three matching rows (DDEML, MCICDA,
  WINASPI), local09:50. Observer cleanup is bounded, not natural Windows exit.
- Final-package Full35/35 passed: six initial passes plus29 failed/unexecuted
  gates in the unchanged-package retry. The initial FATADD Win95 case entered
  the desktop but timed out before accepted exit/disk assertions; retry passed.
  The initial failure remains recorded, not recategorized as success. Raw logs
  and receipts are under build/t490-s19; result.json retains both gate lists.
- The ordinary Win32 LFN witness passed file, directory and relative-path
  assertions. Its first run stopped at phase1/iteration0 (CreateProcess),
  without LFNEXIT.BIN. This is a failed witness, not a guest exit code.
  A same-host/input comparison with the previous LFN pair passed both normal
  and forced child termination. The unchanged published pair then passed
  both cases too, including open-search/file cleanup. Retain the initial
  timeout as un-attributed; the retry does not prove its cause or justify a
  speculative product fix. Evidence: lfn-guest, lfn-old-control and
  lfn-final-repeat plus lfn-*-retry.json under build/t490-s19.

Mirror source delta remains0 points/0 lines. No original date algorithm was
copied into compat or addons to conceal a mirror change.

Final26 host publication hashes were rechecked after Full. Addons remain only
in assets/release; no authored addon/tool is installed into O:/WINNT or the
original guest archive. S19 completes with governance, reviewed commit and
push. No next task is admitted automatically.

## P2 remaining-worktree follow-up

Owner approved only the useful DisabledVxd runner correction and current
authored-source provenance synchronization. Neighbor has no unmerged commits;
its separate date algorithm, historical probes and diagnostic logging are not
imported. The runner now updates the owned WIN.CMD setting as well as removing
the SYSTEM.INI entry, so regeneration cannot undo the negative control. It
requires exactly one matching launcher setting, accepts case-insensitive names
and refuses ambiguous/missing controls. Direct mode leaves the launcher alone.

`test/integration/private-drives/verify-disabled-vxd.ps1` executes the actual
runner control block and real WIN.CMD --install/DRVCFG/INI configuration chain
in owned fixtures. The prior runner fails with "Driver re-enabled:
LFNCMP95.386". Final direct/profile/multiple-driver and missing/duplicate/
invalid-name cases all pass, preserving unrelated drivers. No guest executes;
this proves configuration semantics, not new guest runtime acceptance.
Raw outputs: build/t490-s19/p2-before.log and p2-control/result.json.

The VDD source/header and VxD source hashes in the two provenance records now
match the current S19 source. No product source/binary, original guest or mirror
changes; delta0 points/0 lines. Targeted tests and governance suffice for this
test/metadata-only follow-up; prior host Full35/35 is not rerun or relabeled.
