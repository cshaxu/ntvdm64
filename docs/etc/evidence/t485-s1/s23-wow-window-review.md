# S23 P101 WOW window review

Ordered file425: src/mvdm-host/wow32/wuwind.c. Fixed XP SP1 blob
5eeb3ca29ccd771a0a4ce0ef43791d03fad226b1, original SHA256
bf4bb05193d389503e5dcc05e1f4a9b427df397c31e7996f1297455208c51619.

Nonerror15points/71lines becomes12/70 (-3/-1). Raw16/80 becomes14/84:
original-length blank padding inside the existing DEBUG exclusion accounts
for raw growth. Its original guard and #error remain; no new exclusion.
Diagnostic mappings are checked after restoration, not evidence for retaining
an adaptation. No original guest change or rebuild.

## Restored units

X07292 restores GetWindowDC with original HWND32/GETHDC16/StoreDC ownership.
The extra wrapper canonicalized HWND then handed off scheduler/publication;
the original public USER carrier suffices for this DC operation. A candidate
using original GetWindowDC links the actual complete WU32 body and passes both
class-procedure and window-borrow CCPU fixtures. The latter calls the original
entry, checks WindowFromDC and retires via original CacheReleasedDC and
ReleaseCachedDCs. This is not inferred from GetDC/GetDCEx's earlier passes.
X07291/X07301 remove standalone line fragments while restoring original
layout and correcting retained-line maps. No selected algorithm was moved.

## Necessary residuals and complete-chain evidence

X07290/X07293-X07299 convert window/dialog procedure identities. Original XP
USER understands WOW marked guest pointers. Current public USER needs a callable
native entrance, and a guest FFFF selector can overlap native CPD values. A BOOL
provenance accompanies values; native thunk and guest assignment remain distinct.
The original conversion branches and native CPD policy are retained. Dialog slots
use native Get/SetWindowLong via existing providers and decode only owned carrier
addresses. Guest entrance allocation precedes mutation; allocation failure keeps
the original cleanup path. No independent dispatcher or state is introduced.

This is not justified solely by the adapter's signature: full raw XP wuwind.c
compiled/linked with actual product flags and current providers, then crashed
with C0000005 in the actual WU32 typed-procedure cohort before its success marker.
The same raw file passes window-borrow; the DC-only restoration passes both.
The typed fixture deliberately uses guest FFFF procedure encodings, checks actual
WU32 getter/setter round trips, and includes current native USER windows. This
establishes a concrete failure of wholesale restoration, not exhaustive proof of
all arbitrary subclass sequences. Class-side identity evidence is also recorded
in the P93 review; it is not substituted for these window-side controls.

X07300/X07302-X07304 preserve successful parameter-map acquisition, stable guest
key and exception cleanup in WU32SetWindowText. The original function's native
pointer lookup cannot guarantee ownership after failed acquisition, and normal
tail cleanup does not run on an exception. A raw-original function control using
the unchanged existing map/fixture fails API_OPTIONAL and API_ABORT (2/54); current
code passes. The fixture doubles lower mapping/native failures, so this is a
precise service contract counterexample, not claimed real guest fault injection.
The original map keeps only16 native aliases: nested view relocation can evict the
initial native pointer while the original guest key remains stable. The existing
fixture is extended with this bounded remapping case to test the actual API cleanup.
No alias-table expansion or second lease mechanism is added. Error is preserved
around cleanup. Required semantic changes remain in pending decisions, not approved.

## Controls and delivery

Controls are in build/t485-s23/p101 with exact source bytes, command/response files,
exit codes and output. The first link attempt used a stale pre-P100 class fixture
object referencing the retired timer wrapper; it was preserved separately, then
the existing fixture was refreshed. That link failure is not product evidence.

Final cached full build0,dual26 hashes,actual class/window CCPU fixtures,
parameter-map55/0 and published Product8/8 passed. The expanded original
SetWindowText control fails3/55: API_OPTIONAL, API_ABORT and expired-native-alias
cleanup. This separately supports successful acquisition, exception cleanup
and stable guest-key ownership. [Receipt](s23-p101-result.json) records scope.
425/429 reviewed/delivered,4unreviewed;7304/7321 initial points examined,
17unreviewed;1356 pending. Cumulative reduction6035points/7724lines.
Global1340files,799byte-identical,1064nonerror-identical,276different,
2261points/39357lines (deleted32346/added7011);batch-3points/-1line.
