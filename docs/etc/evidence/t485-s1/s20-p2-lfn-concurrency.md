# T485 S20 P2: concurrent LFN and closure gate

Final disposition: all27 Full gates pass on runtime2, using eleven retained
initial results plus sixteen resumed results. See [closure](s20-closure.md)
and [final receipt](s20-final-result.json). In-flight observations below are
retained chronology, superseded by this final disposition.

Scope: extend the existing COM/NE test, not product code, to overlap two
workers' LFN searches and verify search handle lifetime. Original guest,
mirror source and ZIP remain unchanged. Full gains one guest-lfn gate,
including x86/x64 counted OEM contracts and real guest execution.

The final targeted run uses one isolated runtime1 package and broker. DOS
and WOW each open two distinct searches, publish their handles, and wait.
The runner proves both are ready before releasing either. Each guest then
checks EOF18, closes one handle, checks repeated close returns6, confirms the
other search still works, closes it, deletes the file and directory, and
returns0. Both retain exact OEM bytes and matching renamed-file contents.
Evidence: build/t485-s20/p2/targeted-ready, including concurrency.json and
READY.BIN for each guest. This covers independent workers, not a claim about
arbitrary third-party multitaskers within one CPU/worker.

Earlier attempts are retained. Two isolated package roots conflicted with
the helper's live-broker ownership check. The first shared-root attempt
started both launchers before establishing the broker and returned FFFFFFFF
and1722 before any guest output. That startup result is not attributed or
claimed fixed. The accepted test establishes the first guest/broker, then
starts its peer while the first still holds its searches. It proves actual
LFN overlap, not simultaneous cold broker-start acceptance. Failed owned
stages were removed through the checked-in marker-verifying helper after
recording their files; failed logs remain.

Coverage summary:

| Requirement | Evidence/state |
| --- | --- |
| DOS original INT21/71 and WOW original KERNEL entry | Both execute the shared independent probe successfully. |
| Long directory and filename create/write/rename/read | Exact payload comparison in guest, actual long-name enumeration. |
| Non-ASCII names | CP437 e-acute byte82 round-trip, exact byte assertion; fixture supports CP437/850 only. |
| Enumeration and errors | First result, EOF18, missing-file2, closed-search6; both live handles remain distinct. |
| Concurrent requests and cleanup | Two ready workers, two handles each; both exit0 and remove their own directory. |
| Counted conversion boundaries | P1 x86/x64 contracts; also registered in Full guest-lfn. |
| Final coherent package | P2 cached build exit0; all26 dual-location host hashes independently rechecked. Runtime2 Full27 remains in flight; no closure claim yet. |

Self-review: test-only polling has a finite runner budget; no product queue,
state machine or deadline was added. One shared probe prevents DOS/WOW
operation drift. Keep failure evidence, reject early exits, compare actual
bytes and guest-owned reports, clean only owned processes/stages. Existing
Full gates remain; no broad rerun is allowed on unchanged failed inputs.

Non-guest mirror census remains1340/801/812/528 files and8192points/45674lines;
this P has zero mirror delta. S20 closure requires final Full and committed,
pushed delivery. Audio belongs to S21; S22-S25 remain later diff-audit work.

Final identity recheck is recorded in
build/t485-s20/p2/final-identity-check.json: all26 publication hashes match,
no host or guest mirror file changed in P2, and assets/winnt.zip remains
85442cff142348cf20f4fef15ada4567d116c03713faa3828e239165a0c8d586.
This identity check is separate from runtime acceptance. The existing Win95
normal-exit boundary remains explicit; desktop-gate success does not resolve
that boundary or the separately queued restart-to-DOS work.

The final runtime2 Full run has now passed guest-lfn: both x86/x64 counted
OEM fixtures pass, and both COM/EXE guests report phase7, exit0 and exact
CP437 enumeration bytes. Its concurrency.json records two simultaneously
ready workers with two search handles each. These results live under
build/t485-s20/p2/completion-full/guest-lfn. Remaining Full gates are still
running; this is final-package LFN evidence, not yet whole-suite closure.

The initial Full supervisor PID5932 subsequently disappeared without a
terminal receipt. Process inspection found neither that supervisor nor its
observers or disposable-runtime product processes. The last output stopped
during wow-frontiers (SOL observation); its cause is not attributed to the
product. Eleven earlier gates have persisted passing evidence and completed
sequentially before that point. They are retained, not rerun.

The build-owned resume-verification.ps1 is an exact copy of the current
Full runner except for the fixed repository root and an explicit early return
for those eleven completed gate names. It does not mark skipped gates as new
passes. resume-identity.json records the checked-in runner hash, unchanged
runtime2 identity and new supervisor PID16032. The remaining sixteen gates
run under resume-full; final closure must reconcile both runs and cannot
claim the interrupted initial run completed normally.
