# S23 WALIAS review

File347, src/mvdm-host/wow32/walias.c; pinned XP SP1
Source/XPSP1/NT/base/mvdm/wow32/walias.c,
blob0918bb2c9085bdb974c7998927155a2cb13da540.
[Measurement](s23-walias-points.json).

## Restored units

X06458-X06459: remove standalone numeric line compensation, padding the two
original DEBUG exclusions to their original extent. Conditions and #error
remain. Diagnostic drift is not a reason to retain a source difference.

X06460-X06462: restore the complete original GetIClass function. Its existing
WW input already carries fnid. The production FindPWW/GWL_WOWWORDS boundary
calls wow_user_borrow_window, which refreshes registered windows through
wow_window_words_refresh_info. Its C1 provider wow_original_refresh_window_state
in getset.c copies state->fnid into words->fnid. Guest-backed generations use
the existing read_window_words_view/restore_words path. The extra HWND lookup
is therefore not established as a necessary modern integration boundary.
Original callers in wmsg16, wumsg, wuwind and wuclass obtain those words before
classification; GetThunkWindowProc's named-class alternative does not use WW.
Remove the now-unused wow_user_window_fnid declaration and implementation from
B; do not add a second synchronization or projection path. Runtime verification
must exercise window-borrow, standard-class and Product WOW behavior.

## Remaining adaptation

X06463: two scalar table providers,12 added lines, remain pending owner decision.
The real DLL entry bridge binds them to wow_standard_class_provider. B's
wow_standard_classes_prepare and wow_standard_class_describe use the name and
atom to import modern native classes, validate matching native class properties,
and compose recovered control registrations. The original GetStdClassNumber
maps name/atom to an index; it does not expose the reverse name or cached atom.
Deleting these providers leaves the production composition without these
operations. Duplicating STDCLASS/table in B violates the existing ownership
boundary; moving the same functions to a shim only relocates complexity.
Keep the original table and lazy atom owner, with synchronous scalar reads.
No new table, queue, state machine, guest modification or broad USER import.

## Counts and verification

Nonerror6points/22lines (19added/3deleted) becomes1point/12added lines:
delta-5points/-10lines. Raw8points/157lines becomes6points/268lines because
the excluded DEBUG body now retains its original line extent. Selected XP
code is byte-identical through the original EOF, apart from the two excluded
bodies; all other local content is the appended provider group.

Reviewed347/429, delivered343; initial6468/7321 examined,853unreviewed.
Pending917, approved0. Global1340files,798byte-identical,
1027nonerror-identical,313different,2662points/39811lines.
P83 reduction9points/14lines; cumulative5633points/7268lines.
Source review complete; cached build and final-package tests pending. This
record does not claim runtime acceptance or delivery.

The first targeted run passed Product8/8, then failed to link the lifecycle
fixture: its shared worker inputs omitted softpc-sb-pcm.lib and softpc-pcm.lib,
although its host fixture roots already use both production providers.
Add these two existing archives to the shared lifecycle input list, including
the generated dependency groups. No substitute sound implementation or product
change. Preserve the failed build.log and retry only the three unexecuted WOW
cases in separate retry directories; the final receipt records their results.
The first retry then exposed the PCM implementation's native COM imports;
add ole32.lib to the shared WOW lifecycle link list. Both attempts stopped at
linking. Retry2 ran all three cases successfully, without product-source or
published-image changes and without rerunning Product8.

## P83 delivery

Cached full build0,dual26 hashes,Product8/8 and window-borrow,standard-class,
class-procedure passed. [Receipt](s23-p83-result.json) supersedes local delivery
status above.347/429 delivered; batch-9points/-14lines. Three residuals pending.
