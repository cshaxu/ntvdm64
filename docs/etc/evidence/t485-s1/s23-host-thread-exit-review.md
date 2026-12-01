# S23 P76 original thread exit review

Original source restored; cached build, dual publication, x86/x64 terminal
fixtures and final-package checkpoint310 Full passed.
[Delivery receipt](s23-p76-result.json).
[Fixed object and hash evidence](s23-host-thread-exit-points.json).

nt_thred.c is original differing file310. X06053:1point/3lines becomes0/0.
Raw3points/7lines becomes2/4, consisting only of the two original MONITOR
error exclusions. No new exclusion, guest or outward dependency.

## Full-chain review

The added declaration and opennt_prepare_thread_exit call made the host binding
finish before ccpu386exitthread released its TLS simulation buffer and list
entry. The original latter function still owns that CPU release. The existing
ExitThread binding invokes opennt_exit_thread, which already finishes the host
binding before native ExitThread. Thus ownership release itself needs no
additional call; the only question was ordering relative to CPU release.
The removed local declaration does not change the selected x86 cdecl call:
the original no-argument call ignores the result and links to the same CCPU
provider in the full product build. No ABI thunk or alternate export is added.

Historical T447 evidence imposed pre-CPU order and a fixture witness encoded
it. Later terminal lifecycle changes invalidate that as a universal necessity:

- compat_host_thread_finish marks terminal intent while running the sole WOW
  binding hook; wow_user_session_binding passes that to terminal_exit.
- wow_user_task_lifecycle_unbind calls retire_task. Its actual cleanup rejects
  live windows; wow_user_cleanup_bound uses native no-callout procedure storage
  and original non-xxx cleanup, not a guest callback.
- task_provider DestroyTask is the original taskman.c implementation. It frees
  TDB/shared task records, releases the scheduling owner and signals another
  task. It neither frees nor uses the retiring thread's CCPU sim buffer.
- The client_context terminal-exit branch clears borrowed callback scalars and
  deliberately skips page-domain callback context exchange. Debug retirement,
  message disposal and handle releases also do not enter this CPU frame.
- Original W32Thread/WK32KillTask already invoke W32DestroyTask before reaching
  host_ExitThread; the final host unbind is not a substitute for that original
  guest cleanup.

Accordingly restore the complete original selected host_ExitThread body.
Delete the now-unused public prepare interface and wrapper; opennt_exit_thread
calls the existing finish_owner directly. Refused terminal cleanup remains
fail-fast; ordinary return and all thread-entry ABIs retain their existing
finish hooks. No replacement state machine or moved CPU algorithm.

## Test correction and acceptance boundary

The actual-source-projected exit fixture's CPU-release witness now expects the
original CPU-before-host-unbind order. Its final assertions still require one
CPU release, one terminal host cleanup, no leftover finishing intent and no
binding leak. Retain startup rollback for four ABIs, five normal/explicit exits,
refused terminal exit, exception reset and the real redirector DLL binding.
The witness does not execute CPU allocation/list cleanup; do not describe it
as that coverage. Checkpoint Full, including real WOW shared-task retirement,
must pass on the final package before delivery. Prior source order assertions
are superseded, not represented as proof of a current product failure.

## Delivery totals

310/429 original differing host files delivered;6060/7321 initial points
examined,1261 remaining. Nonguest1340/797 byte-identical/1002 nonerror-identical/
338 different;3020points/40225lines (32422 removed+7803 added). Batch-1point/
-3lines; cumulative reduction5275points/6854lines. Pending865 unchanged.
All3086 source hashes reconcile;1746 guest originals unchanged. Next Full320.
