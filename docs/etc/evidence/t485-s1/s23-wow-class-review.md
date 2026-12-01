# S23 P93 WOW ToolHelp table and class procedure review

This packet follows P92 in the existing mvdm-host DIR cursor: files411-412.
The reference is the raw XP SP1 Git object from the fixed migration baseline.
It does not modify or rebuild original guest code.

| File | XP blob | Nonerror before | Nonerror after | Delta |
| --- | --- | --- | --- | --- |
| wow32/wthtbl.h | 8ed69201d95bf0c5294f8008a5c623b230037a68 | 1/1 | 0/0 | -1/-1 |
| wow32/wuclass.c | c88df15036340e81c74717c44d8a0f17d001a4ab | 8/26 | 7/22 | -1/-4 |

Counts are points/changed lines, byte-sensitive after supported error-body
exclusion. Raw wthtbl.h changes2/3 to1/2; raw wuclass.c9/33 to9/32.
Original-length blank layout inside the excluded OLD_WAY arm remains visible
in the raw diff. It is not hidden by newline normalization. Neither source
adds a condition or changes the original selected/excluded branch framework.

## Restored units and line mappings

wthtbl.h removes its redundant final line directive and keeps the original
table declarations. Its18 retained original lines map exactly.
wuclass.c restores the original OLD_WAY exclusion span, removing redundant
line153 correction. Both added early breaks after failed class procedure
replacement are removed, together with the now-unnecessary line corrections.
The original common return path already returns zero: FindPWW may return null;
if it supplies words, GetThunkWindowProc checks a null procedure before using
those words or creating a thunk. No second failure-return algorithm is needed.
714 retained original nonblank lines have exact original diagnostic mappings.
Line mapping is an obligation after editing, not evidence that a functional
deviation must remain.

## Seven residual points and actual providers

X07187-X07189 form the getter boundary; X07190-X07193 form the setter boundary.
Their current sizes are2,2,6,2,2,2,6 lines respectively,22 total. The pending
register keeps each point, including the partially restored setter points.

The responsibility is to convert the previous/current class procedure between
guest segmented identity and native USER identity. Original XP assumes its
integrated USER provider understands MarkWOWProc and native call-procedure
handles. The independent modern host instead stores an actual native class
entrance in USER and retains the guest dispatch target in the existing class
binding. An untyped SetClassLong cannot convey whether its numeric argument
is an encoded guest procedure or a native procedure/CPD. It is not enough to
show that the present adapter expects a BOOL: the full-original control below
actually loses the guest identity through the original WU32 setter.

The existing `wow_user_get_procedure` and `wow_user_set_procedure` providers in
compat/wow_user_private_access.c retrieve/exchange that existing target. The
setter explicitly receives native or guest intent and returns the previous
identity with its value. The getter returns the same pair. For unowned native
classes, native USER still owns its procedure slot; guest replacement is
rejected before altering that slot. No algorithm, callback, dispatch queue,
or lifecycle state is added by this packet.

The original MarkWOWProc/UnMarkWOWProc operations remain unchanged. Their
encoded values can have high wordFFFF, also used by native CPDs; the caller
must consult provenance before choosing the original unmark or thunk branch.
The remaining changes are limited to two local provenance variables, one get,
two sets, and their conversion conditions. The native setter path supplies
FALSE, the guest setter TRUE. Removing both variables would discard the very
identity that the consumer must return correctly. The original conversion
bodies remain in place instead of moving their complexity into compat.

## Counterexamples and verification scope

The checked-in class fixture links the actual WU32GetClassLong and
WU32SetClassLong, actual alias/page-domain services and native USER windows:

- Current pre-change source: WOW_TYPED_PROCEDURE_CALLERS errors0,
  WOW_CLASS_PROCEDURE errors0,40 callbacks, lifecycle exit0.
- Complete raw XP wuclass.c compiled with the same product flags and linked
  against the same fixture/providers: build/link succeed, runtime exit1.
  The typed caller's line51 assertion fails because after the original class
  setter the procedure value no longer carries guest provenance. This is
  an actual identity failure, not a compile-only or name-based argument.
- A diagnostic full-source candidate removing only the two early breaks:
  the same typed and class lifecycle checks pass, exit0.

Controls and exact compile/link inputs are retained under
build/t485-s23/p93: prepare-class-controls.py, original/no-guards command and
response files, logs and exit receipts. The product file was not replaced
with the negative control. These are native boundary fixtures, not claims of
running an original guest application.

The checked-in typed caller fixture additionally verifies failed class
replacement on a null window and an unowned native STATIC class; the latter
must return zero and leave its native procedure unchanged. Final-code and
published-package results are recorded at delivery, not inferred from the
earlier controls.

## Delivery and progress

412/429 files audited and delivered;17 remain.
7193/7321 initial points examined;128 remain. Pending1282.
Batch reduction2points/5lines; cumulative5998/7687.
Global1340non-guest files,798byte-identical,1058nonerror-identical,
282different,2298points/39394lines (deleted32360/added7034).
All3086 source hashes reconciled; original guest1746 unchanged.
Cached full build0,dual26 hashes,final class/failure lifecycle0 and
published-package Product8/8 passed. [Receipt](s23-p93-result.json).
P92 Full remains historical evidence for that package; no repeated Full.
