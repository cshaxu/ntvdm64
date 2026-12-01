# S23 P87 16-bit message conversion review

File379, wmsg16.c; fixed XP blob7457e666af0625dfe6e4fd09ed3e37a22e568228.
Nonerror48points/187lines to38/179 (-10/-8). Raw and hashes in adjacent proof.
All1488 matched original nonblank lines retain correct diagnostic mapping;
three original conditional exclusions and meaningful selected tokens unchanged.
Ten initial mapping-only points restored,38 residual points pending owner
decision, not approved retention. No functional change in this P87 edit.

Actual consumers: wumsg send/post paths and wowhooks inspect fThunkSucceeded;
wumsg owns native post result and consumes ddePostConversion/ddePostPacked.
wdde remains the alias-table and conversion provider. Original methods cannot
infer post rejection or the caller's nested borrowed COPYDATA ownership from
HWND or fWhoCalled alone. Original EXECUTE allocation-failure branch unlocks
inside its else and again afterward; preserving preexisting lock depth requires
one unlock conditioned on acquired vp. The existing38-assertion execute test
projects this exact production branch and covers seven outcomes.

Unconditional replacements are the8-line COPYDATA caller-kind lookup branch
and12-line native header/payload reread cleanup. Captured immutable keys replace
those operations because a callback can mutate/revoke the inputs. Conversion
and normal result values remain original. No whole function or declaration
group is dropped. The helper W16FinishDDEPack centralizes three actual packing
failure checks; moving it to a shim only transfers the same message-layout
dependency and does not reduce complexity.

Tests inspected: wow_dde_alias_fixture.c, wow_dde_execute_fixture.c,
wow_dde_conversion16_fixture.c, wow_dde_conversion32_fixture.c,
wow_copydata_lifetime_fixture.c, wow_message_construction_fixture.c, and their
production-body projections. Reuse P85 provider evidence; final batch tests
remain pending, not claimed by source review.

| Point | XP line | Remaining scale | Necessity and minimum choice |
| --- | ---: | ---: | --- |
| X06827 | 22 | +2/-0 | Shared ownership flags consumed by text and COPYDATA converters; actual fields remain call-local message scratch. |
| X06828 | 23 | +12/-0 | PackDDElParam can fail after alias conversion; release this conversion receipt on failure and tell actual PostMessage cancellation whether a packed lParam exists. Reuses P85 DDE rollback, not a second table. |
| X06831 | 163 | +2/-0 | ThunkMsg16 returns HWND; successful thread messages may have HWND0. Actual send/post/hook callers separately need converter success to reject partial conversion without rejecting valid HWND0. |
| X06833 | 232 | +2/-0 | Text map insertion may fail after guest pointer acquisition, and guest memory may move during callback. Record successful map ownership and delete by stable original16-bit key; preserve direct pointer fallback and release only acquired mapping. Construction fixture tests map failure/movement and transaction abort. |
| X06834 | 233 | +5/-0 | Text map insertion may fail after guest pointer acquisition, and guest memory may move during callback. Record successful map ownership and delete by stable original16-bit key; preserve direct pointer fallback and release only acquired mapping. Construction fixture tests map failure/movement and transaction abort. |
| X06841 | 742 | +1/-1 | Nested same-HWND DDE initiation allocation can fail; unconditional reverse delete would remove outer initiation. Record actual acquisition BOOL and release only that acquisition, reusing original list. P85 wdde review documents provider behavior. |
| X06842 | 765 | +3/-0 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06843 | 788 | +4/-0 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06844 | 799 | +1/-1 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06845 | 803 | +7/-1 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06846 | 805 | +2/-0 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06847 | 826 | +4/-0 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06848 | 855 | +6/-1 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06849 | 857 | +2/-0 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06850 | 876 | +4/-0 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06851 | 892 | +1/-1 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06852 | 896 | +7/-1 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06853 | 900 | +2/-0 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06854 | 925 | +4/-0 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06855 | 971 | +6/-1 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06856 | 975 | +3/-0 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06857 | 982 | +6/-1 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06858 | 985 | +1/-1 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06859 | 988 | +1/-1 | DDE conversion/register/pack/native post may fail independently. Reuse directional receipt to rollback this operation, free newly allocated native/duplicate guest blocks, and unlock the original guest handle exactly once only if locked. Original EXECUTE failure path unlocks twice. Exact execute fixture checks seven modes, preserved preexisting lock depth, allocation/registration failures; alias fixture covers rejected post and shared aliases. |
| X06860 | 1010 | +2/-0 | COPYDATA synchronous conversion must reuse a genuine header alias or construct one; POSTMESSAGE is not an ownership discriminator. Capture header/data and successful alias insertion before throwing copy, reject partial construction, distinguish nested payload from header. Exact lifetime fixture covers both directions, four stages, header revocation, embedded headers and copy exceptions. |
| X06862 | 1013 | +6/-1 | COPYDATA synchronous conversion must reuse a genuine header alias or construct one; POSTMESSAGE is not an ownership discriminator. Capture header/data and successful alias insertion before throwing copy, reject partial construction, distinguish nested payload from header. Exact lifetime fixture covers both directions, four stages, header revocation, embedded headers and copy exceptions. |
| X06863 | 1015 | +3/-0 | COPYDATA synchronous conversion must reuse a genuine header alias or construct one; POSTMESSAGE is not an ownership discriminator. Capture header/data and successful alias insertion before throwing copy, reject partial construction, distinguish nested payload from header. Exact lifetime fixture covers both directions, four stages, header revocation, embedded headers and copy exceptions. |
| X06864 | 1016 | +3/-0 | COPYDATA synchronous conversion must reuse a genuine header alias or construct one; POSTMESSAGE is not an ownership discriminator. Capture header/data and successful alias insertion before throwing copy, reject partial construction, distinguish nested payload from header. Exact lifetime fixture covers both directions, four stages, header revocation, embedded headers and copy exceptions. |
| X06865 | 1019 | +5/-1 | COPYDATA synchronous conversion must reuse a genuine header alias or construct one; POSTMESSAGE is not an ownership discriminator. Capture header/data and successful alias insertion before throwing copy, reject partial construction, distinguish nested payload from header. Exact lifetime fixture covers both directions, four stages, header revocation, embedded headers and copy exceptions. |
| X06866 | 1022 | +3/-1 | COPYDATA synchronous conversion must reuse a genuine header alias or construct one; POSTMESSAGE is not an ownership discriminator. Capture header/data and successful alias insertion before throwing copy, reject partial construction, distinguish nested payload from header. Exact lifetime fixture covers both directions, four stages, header revocation, embedded headers and copy exceptions. |
| X06867 | 1026 | +2/-0 | COPYDATA synchronous conversion must reuse a genuine header alias or construct one; POSTMESSAGE is not an ownership discriminator. Capture header/data and successful alias insertion before throwing copy, reject partial construction, distinguish nested payload from header. Exact lifetime fixture covers both directions, four stages, header revocation, embedded headers and copy exceptions. |
| X06868 | 1032 | +2/-0 | COPYDATA synchronous conversion must reuse a genuine header alias or construct one; POSTMESSAGE is not an ownership discriminator. Capture header/data and successful alias insertion before throwing copy, reject partial construction, distinguish nested payload from header. Exact lifetime fixture covers both directions, four stages, header revocation, embedded headers and copy exceptions. |
| X06869 | 1034 | +3/-8 | COPYDATA synchronous conversion must reuse a genuine header alias or construct one; POSTMESSAGE is not an ownership discriminator. Capture header/data and successful alias insertion before throwing copy, reject partial construction, distinguish nested payload from header. Exact lifetime fixture covers both directions, four stages, header revocation, embedded headers and copy exceptions. |
| X06870 | 1045 | +5/-0 | COPYDATA synchronous conversion must reuse a genuine header alias or construct one; POSTMESSAGE is not an ownership discriminator. Capture header/data and successful alias insertion before throwing copy, reject partial construction, distinguish nested payload from header. Exact lifetime fixture covers both directions, four stages, header revocation, embedded headers and copy exceptions. |
| X06871 | 1460 | +6/-2 | Text map insertion may fail after guest pointer acquisition, and guest memory may move during callback. Record successful map ownership and delete by stable original16-bit key; preserve direct pointer fallback and release only acquired mapping. Construction fixture tests map failure/movement and transaction abort. |
| X06872 | 1597 | +4/-1 | Nested same-HWND DDE initiation allocation can fail; unconditional reverse delete would remove outer initiation. Record actual acquisition BOOL and release only that acquisition, reusing original list. P85 wdde review documents provider behavior. |
| X06873 | 1609 | +1/-1 | COPYDATA unthunk must consume only captured successful acquisitions, not reread mutated native payload/header or infer ownership from fWhoCalled. Clear flags first, remove recorded aliases, then release original allocations. Existing lifetime fixture covers nested borrowed headers and exceptions. |
| X06874 | 1614 | +9/-12 | COPYDATA unthunk must consume only captured successful acquisitions, not reread mutated native payload/header or infer ownership from fWhoCalled. Clear flags first, remove recorded aliases, then release original allocations. Existing lifetime fixture covers nested borrowed headers and exceptions. |

Reviewed379/429,370delivered,9local. Initial points6874/7321,447remaining;
pending1166,approved0. Global1340files/798byte-equal/1041nonerror-equal/
299different,2501points/39639lines. Batch-58/-51;cumulative5794/7440.
Proof: build/t485-s23/p87/wmsg16.c-proof.json.

## File380 wmsg16.h

XP blob acdadc35296c2a2eb1fd7b30a30531981aa58fd8.
Two mapping directives X06875-X06876 restored:2points/2lines to0/0.
All39 original nonblank mappings and2 exclusions unchanged.
Proof: build/t485-s23/p87/wmsg16.h-proof.json.
Reviewed380/429,370delivered,10local;6876/7321initial points,445remaining.
Pending1166;local1340/798/1042/298,2499points/39637lines.
Batch-60/-53;cumulative5796/7442. Full checkpoint380 required.

## P87 delivery

Cached full build0, dual26 hashes, three targeted suites and Full32/32 passed.
[Receipt](s23-p87-result.json) supersedes local delivery status above.
380/429 delivered; batch -60points/-53lines;119 residual initial points pending.
