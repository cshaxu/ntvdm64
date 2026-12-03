# S26 file90: userk.h

Source review, cached build, dual publication and targeted acceptance complete; [P43 receipt](p43-result.json).
XP blob7ee4335799af86fa2de42c04c883cf60abd48ffa.
Nonexcluded105points/299lines ->40points/234lines (-65/-65).
Raw241points/1994lines includes91 original excluded bodies; larger raw padding
is recorded separately and does not hide any nonexcluded omission. No new
exclusion condition; all91 original arms pair exactly, unresolved0. Matching
retained-code diagnostic mappings have0mismatches.

65 numeric line fragments removed by preserving original excluded-arm extent.
Eight XP function declarations restored with parenthesized names only; their
original ABI and existing native call bindings are unchanged. Full original
function/type groups were tested in actual taskman/queue/cleanup contexts.
Compile success alone was rejected where unresolved providers or pointer
warnings showed incomplete semantics. No whole file was withdrawn or shim
state added. All residuals remain pending owner disposition, not approved.

Evidence: build/t485-s26/p43: trial-results.json (26 bounded trials),
final-trial-results.json (24 trials), declarations-{taskman,queue} logs,
final-current-cleanup log, original-header and guard-separated logs,
kernel-header-inputs.json (fixed Git bytes), candidate2-census and line mapping.
Original includes were tested with their actual direct dependencies rather
than treating an absent repository file as proof. Shared _GLOBALS_ guard was
separately isolated; remaining concrete kernel type/macro errors are retained.

| ID | XP line | -/+ lines | Remaining necessity and smallest choice |
|---|---:|---:|---|
| X08037 | 47 | 1/3 | Original unguarded WOW callback declarations are already included once with producer-correct WINAPI binding; a second raw include causes duplicate structures and callback modifier conflicts. |
| X08071 | 3716 | 7/2 | Native waiter owns a HANDLE; original KEVENT-pointer waiter layout conflicts with the live per-worker waiter view (C2371). |
| X08072 | 3727 | 9/2 | Native TDB links use the native scheduler thread and waiter views. Replacing only the original struct changes linked object layout/ownership; the original group compile fails. |
| X08073 | 3859 | 1/1 | Native send/reply state uses wow_task_order_message, not a private kernel SMS object; original PSMS redeclaration fails C2371. |
| X08074 | 3977 | 13/2 | Native event handles and per-worker execution ownership replace global win32k process state; original WOWPROCESSINFO type conflicts with its live view. |
| X08076 | 4238 | 2/1 | Journal recording/playback is owner-accepted unsupported. Original macros require kernel pDeskInfo hook lists; restoring them fails queue compilation and would replace the explicit unsupported provider. |
| X08078 | 4350 | 2/2 | Original hook-list expression needs private thread/desktop hook state; taskman uses the native idle-hook provider. Restoring the macro fails taskman compilation. |
| X08081 | 4551 | 8/1 | Original keyboard helper requires kernel Q.spwndActive/ptiKeyboard, unavailable in native scheduler queue view; C2039. |
| X08082 | 4560 | 7/1 | Wrapper depends on the preceding kernel keyboard helper; cannot independently provide the original helper contract. |
| X08083 | 4568 | 8/1 | Original mouse helper requires kernel Q.spwndCapture/ptiMouse, unavailable in native scheduler queue view; C2039. |
| X08084 | 4577 | 7/1 | Wrapper depends on the preceding kernel mouse helper; cannot independently provide the original helper contract. |
| X08087 | 4946 | 1/1 | Original GetClassPtr kernel CLS/PROCESSINFO ABI conflicts with the real native metadata lookup context in cleanup (C2371). |
| X08088 | 4953 | 2/2 | Original macro compiles but calls unimplemented xxxReceiveMessage. Actual native provider uses PeekMessage send-only observation; retaining the macro would bypass that provider and introduce an unresolved symbol. |
| X08089 | 5036 | 1/1 | XP parameter/return declaration restored with parenthesized name to prevent host function-like macro expansion. No new provider; calls retain existing host binding. Current taskman/queue/cleanup profiles all compile0. |
| X08090 | 5038 | 1/1 | XP parameter/return declaration restored with parenthesized name to prevent host function-like macro expansion. No new provider; calls retain existing host binding. Current taskman/queue/cleanup profiles all compile0. |
| X08092 | 5127 | 1/1 | XP parameter/return declaration restored with parenthesized name to prevent host function-like macro expansion. No new provider; calls retain existing host binding. Current taskman/queue/cleanup profiles all compile0. |
| X08093 | 5129 | 1/1 | XP parameter/return declaration restored with parenthesized name to prevent host function-like macro expansion. No new provider; calls retain existing host binding. Current taskman/queue/cleanup profiles all compile0. |
| X08095 | 5370 | 16/1 | Menu-state helpers dereference private thread pMenuState absent from the native thread view; concrete compilation failure. Native USER owns menu loops. |
| X08096 | 5402 | 7/1 | Dependent modeless-menu helper gives undeclared GetpMenuState and int-to-pointer warnings if restored alone; full provider restoration fails on private thread state. |
| X08098 | 5759 | 1/1 | XP parameter/return declaration restored with parenthesized name to prevent host function-like macro expansion. No new provider; calls retain existing host binding. Current taskman/queue/cleanup profiles all compile0. |
| X08100 | 5824 | 1/1 | XP parameter/return declaration restored with parenthesized name to prevent host function-like macro expansion. No new provider; calls retain existing host binding. Current taskman/queue/cleanup profiles all compile0. |
| X08101 | 5999 | 1/1 | Explicit scheduler operand is needed to park previous native execution owner while TLS is bound to callback receiver; see delivered taskman-review.md. |
| X08102 | 6010 | 0/2 | Cleanup has only original thread declarations, not executable scheduler context. This existing guard excludes callback-bearing inline bodies from that context; no new guard added. |
| X08103 | 6018 | 0/2 | Execution handoff must exchange the existing guest callback/client-view and debugger ownership; client_context is the typed provider in wow_user_task_lifecycle.c, not a second scheduler. |
| X08104 | 6035 | 0/2 | Execution release withdraws the same existing client/debugger view before clearing scheduler owner; paired with entry and existing teardown. |
| X08105 | 6041 | 0/2 | Closes the existing cleanup-context guard; original surrounding code and line mapping retained. |
| X08107 | 6253 | 1/1 | XP parameter/return declaration restored with parenthesized name to prevent host function-like macro expansion. No new provider; calls retain existing host binding. Current taskman/queue/cleanup profiles all compile0. |
| X08109 | 6303 | 6/2 | Original shell-process helper requires private rpdeskStartup/pDeskInfo unavailable from native process view; C2039. |
| X08115 | 6857 | 1/1 | Existing registration provider has explicit process ownership, unlike kernel-global original two-operand declaration; original prototype would conflict with the actual provider ABI. |
| X08117 | 7088 | 1/1 | Original inner class lookup declaration conflicts with the actual native metadata entry type in cleanup (C2371). |
| X08119 | 7115 | 1/1 | XP parameter/return declaration restored with parenthesized name to prevent host function-like macro expansion. No new provider; calls retain existing host binding. Current taskman/queue/cleanup profiles all compile0. |
| X08120 | 7429 | 1/1 | Original macro targets kernel-global gdwPUDFlags. Actual startup updates the owning process shared policy; raw restoration fails queue compilation and substituting a global would change ownership. |
| X08121 | 7487 | 2/16 | Kernel and client globals.h share _GLOBALS_. Raw original direct dependencies were fetched and compiled, then guard-separated: native expression bindings conflict and kernel cursor/driver/timer/file-object types are unavailable. Keep finite declarations rather than importing kernel ownership or adding a parallel state model. |
| X08122 | 7500 | 1/1 | Original ntuser.h expands the private syscall surface; actual profile compilation fails on omitted kernel/private contract types and existing native bindings. Current consumers retain their required original declarations directly. |
| X08123 | 7548 | 7/1 | Original client-delta rebasing needs kernel desktop mapping ulClientDelta; modern guest/client mapping is owned by the established page domain, not native thread TEB assumptions. C2037/C2039. |
| X08124 | 7556 | 8/1 | Original shared-heap rebasing needs pClientBase/gpvSharedBase; native process view has neither and compilation fails. |
| X08130 | 8188 | 8/1 | Capture lock helper dereferences kernel Q.spwndCapture and kernel handle locks, not native USER capture; C2039/C2198. |
| X08131 | 8197 | 16/1 | Remaining capture lock/unlock body shares the same unavailable private capture and handle ownership. |
| X08140 | 8645 | 8/1 | Original ThreadLockMenu requires kernel thread ptl linked lock records; native thread view has no ptl (C2039). Native cleanup owns its actual borrows. |
| X08141 | 8654 | 8/1 | Always-lock menu variant has the same private ptl ownership requirement and fails C2039. |
