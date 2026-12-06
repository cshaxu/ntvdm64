# Heartbeat lifetime candidate — rejected

## Owner disposition — 2026-12-04

The owner explicitly rejects the heartbeat patch, including H1–H4. Do not apply or re-request approval for this candidate. Its diagnostic directory was already cleaned. Preserve the bounded reproduction and measured costs as historical evidence, not a required performance repair or proof of a production use-after-free. Necessity of the exact patch was not established: post-stop resource access and outer lifetime protection were not fully traced; the proposed fail-closed policy was not uniquely justified. This rejected candidate does not block zero-mirror performance work. Any materially different future proposal needs new necessity evidence and separate authorization; it is not authorized by this record.

## Problem, scope and evidence

Baseline22235eee1, production source unchanged. [Source-function reproduction](heartbeat-stop.json) returned before the native exit tail in5/5 controlled interleavings. [Exact candidate patch](heartbeat-candidate.patch) is NOT applied. It shares the existing B event-thread lifetime mechanism with a separate heartbeat instance; it does not add a second implementation or move lifecycle policy into lib-win32.

Duplicate the handle before ResumeThread, prevent resume after shutdown, and wait without holding the lifecycle lock. Keep the heartbeat's10000ms wait ceiling; use a non-alertable native join so an APC does not masquerade as completion. A failed join retains its handle for diagnosis/retry. Concurrent joins return ERROR_BUSY instead of closing one another's handle. Normal repeated stop succeeds. A never-resumed original thread remains suspended until process exit, as in the current event-thread contract.

Candidate original callers fail closed with ExitProcess(GetLastError()) on resume/join failure, matching the existing nt_remove_event_thread failure policy. This changes the previous heartbeat behavior that ignored failures, and requires explicit approval. Self-stop returns ERROR_POSSIBLE_DEADLOCK and reaches that same fail-closed policy; no self-join. No new process-exit decision is placed inside B. No new queue or hot-path validation.

## Four individually reviewable mirror points

| Point | Original owner | Candidate change versus current source | Approval status |
| --- | --- | --- | --- |
| H1 | nt_timer.c, declaration adjacent to TerminateHeartBeat | +1/-0 declaration | Rejected by owner |
| H2 | nt_timer.c::TerminateHeartBeat | +2/-3; checked retained join replaces unchecked alertable wait; failure exits process | Rejected by owner |
| H3 | nt_reset.c, declaration after nt_sb.h | +1/-0 declaration | Rejected by owner |
| H4 | nt_reset.c::host_applInit heartbeat ResumeThread call | +2/-1; retain before resume, checked failure exits process | Rejected by owner |

These are4 declared semantic approval regions, not4 mechanical hunks. Full patch3 mechanical mirror hunks. No other point is traded off against these. Existing per-file divergence approvals do not authorize this growth.

[Exact original accounting](heartbeat-mirror-accounting.json): registered original blobs verified by Git object hash. LF-normalized mechanical whole-file difference for nt_timer is +83/-83(total166)→+86/-86(total172); nt_reset +123/-119(total242)→+126/-120(total246). Total2 files, current patch+6/-4, original-difference growth10 lines. These are mechanical line counts; raw newline drift and semantic ledger must be checked again at actual application. The older budget census used different diff segmentation; its174 for nt_timer is not reused as the current baseline. No claim of reducing mirror diff.

Pure B alternative without any caller change cannot reliably retain the heartbeat handle before it is closed: the available original creation/resume/termination boundaries are in these mirror functions. Duplicating only at stop is too late for the reproduced case. Generic owner reservation does not prove native tail completion. A new global interception of all thread APIs would expand scope and duplicate lifecycle responsibility.

## Candidate tests and quantitative costs

Only the B candidate and external fixture were compiled under build/t491-heartbeat-candidate, MSVC Win32/x86 /MT /O2. The original event shutdown fixture was linked against the shared candidate helper; a heartbeat adaptation of that fixture tested public-handle close plus blocked native tail. Additional failures cover invalid handle at resume, stop without successful resume, repeated stop and resume-after-stop rejection. [Fixture source](heartbeat-candidate-contract.c.txt) and [all15 results and binary hashes](heartbeat-candidate-results.json). Five repetitions per scenario, all exit0. These are native helper contracts; the proposed complete mirror TUs, self-stop, injected timeout/alert failure and real guest shutdown are NOT yet acceptance-tested. Those gates remain required after approval before production delivery.

| Scenario | Wall samples ms | Median ms |
| --- | --- | --- |
| Heartbeat retained-tail contract |176.001,18.750,15.569,17.513,15.673|17.513|
| Failure/idempotent stop contract |21.604,18.963,15.901,15.458,17.748|17.748|
| Existing event-tail regression |171.184,17.697,16.749,17.725,16.184|17.697|

Prior defect reproducer median15.341ms is NOT a comparable speed baseline: it returns prematurely and uses a test-double alert. No performance percentage is claimed. Correctness benefit:5/5 early-return reproductions versus5/5 helper trials that keep join pending until the native tail is released, under the respective specified harnesses.

Production steady-state CPU/memory query work change0. Startup adds at most1 DuplicateHandle per heartbeat, one lifecycle-lock acquire/release. Stop: old1 alert+1 alertable wait; running candidate1 zero-time wait+at most1 alert+1 bounded non-alertable wait+1 CloseHandle, two short lock regions; alert failure may require1 additional zero-time wait. No polling loop. Time/space remainO(1), excluding the required wait for actual completion. x86 helper state is16B per worker (SRWLOCK4, HANDLE4, two BOOL8), two instances32B versus existing event-only12B: net+20B project state, plus one retained heartbeat kernel-handle reference. There is one shared implementation rather than two parallel stop implementations. Holding a handle and waiting longer for genuine completion are intentional correctness costs, not a claimed speedup.

## Disposition and remaining gates

H1–H4 are rejected, not awaiting approval. The remaining validation listed above is historical candidate work, not authorization to continue implementing this patch. No production files or mirror registers were changed. Continue independent zero-mirror tasks; no shared publication or O:/WINNT writes.

Diagnostic cleanup completed:18 temporary files,314918 bytes removed; [receipt](heartbeat-candidate-cleanup.json). The diagnostic directory no longer exists. Patch and small measured evidence remain; reconstruct candidate sources from the patch before repeating tests.
