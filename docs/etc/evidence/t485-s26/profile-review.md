# S26 file86: kernel/profile.c

P39 whole-file source review and final build, publication and targeted acceptance
passed; see [receipt](p39-result.json). This does not approve the residual differences automatically.

Original: a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
Source/XPSP1/NT/windows/core/ntuser/kernel/profile.c,
blob b9f10cb901fd5eed0ecb35cffd46c439c86df844,
SHA256 0c505f4536aabdaa37080c178d71d8418a2c13f496b5fecdf661cb28b2608578.
Evidence: build/t485-s26/p39, including raw original/start copies, actual
product flags, restoration compile logs and final-census.

## Restoration and measurement

Restore the complete original PROFILEUSERNAME declaration, XP151-154, with
the original MAXPROFILEBUF=256 extent from userk.h. It stays in its original
C owner. Its lack of a selected caller is not a reason to delete it.
Keep every original registry-map row, root, string and cache-state declaration.
Remove the duplicate nt.h include: the real product and profile fixture
compiler contexts already force-include that same header.

Keep both original DBG conditions and their #error bodies. Preserve the
original excluded-body extent with blank lines, removing three redundant
diagnostic resets. Diagnostic line numbers are not a justification for code
omission. No condition is invented to conceal unconditional omissions.

Nonexcluded differences: 11 points/781 lines ->9/775, -2 points/-6 lines.
Final raw differences:11 points/783 lines; two proven excluded arms,
zero unresolved exclusions. These measurements include endings and #line.
The declaration restoration is partial restoration of the large omission,
not restoration of that entire historical point.

## Complete omitted units

| Original unit/range | Specific restoration boundary |
| --- | --- |
| InitPreviousUserString108-150 | Uses current/System process LUID and the global USER critical-section contract to maintain impersonated-user cache identity. The native worker's current-user registry binding cannot supply that server identity or locking ownership. |
| CreateProfileUserName156-178; FreeProfileUserName179-184 | Allocate and release through the original THREADINFO/TL thread-locked pool and the preceding identity cache. These are not plain heap allocation aliases; retaining the bodies requires the kernel thread-lock lifetime. |
| OpenCacheKeyEx204-377 | Uses PsGetCurrentProcess and CSRSS/init process identities, session policy, OBJ_KERNEL_HANDLE, object references and AccessCheckObject. Modern process-local HKEY access does not implement those kernel handle/object semantics. The whole-original compile explicitly undefines the current OpenCacheKeyEx macro, so that rename is not used as circular failure evidence. |
| CheckDesktopPolicy390-450; CheckDesktopPolicyChange463-528 | Depend on Winlogon identity, kernel USER policy resources and shared policy/timestamp state under the original server ownership. Adding worker-local replicas would not restore the original system policy owner. |
| FastGetProfileIntFromID1010-1059 | Requires the kernel USER message-ID catalog and original gpsi display metrics for TWIPS conversion. Neither the client message catalog nor an invented fixed DPI is equivalent. |
| FastGetProfileStringFromIDW1072-1093 | Resolves a kernel USER message ID before calling the retained original string reader. Its resource-provider boundary is described below. |
| FastWriteProfileValue1102-1156 | Accepts both strings and integer resource IDs; the complete function requires that resource provider and original write/policy key ownership. The selected native key provider explicitly rejects writes. |
| FastGetProfileValue1167-1276 | Also accepts integer IDs, not just strings. Its complete restoration trial fails at the missing kernel resource contract; omitting its ID branch or manufacturing an empty string would not be original restoration. |
| FastGetProfileIntsW1287-1309; FastUpdateWinIni1322-1342 | Both resolve original kernel message IDs. The latter also requires original write ownership. No substitute loop or fallback is introduced. |

These are unconditional omissions, kept visible in the diff. The finite
native registry adapter does not contain duplicate implementations of these
server identity, resource or policy algorithms.

## Resource-chain evidence

ServerLoadString in userk.h calls RtlLoadStringOrError; it ignores its hmod
argument. Do not cite hModuleWin being undeclared in profile.c as the root
problem. The actual provider is original kernel/base.c:32 and uses
RtlFindMessage on hModuleWin's RT_MESSAGETABLE with language and message ID.
The selected tree declares but does not implement that provider.

The existing product resource build (tools/build/wow32/units.cmake) generates
strid resources from client/strid.mc. It is a different catalog: for example,
STR_BORDERWIDTH=136 belongs to original kernel/strid.mc, not that client
catalog. Calling public LoadString on the executable/client resources would
change both lookup format and ID namespace. Whole restoration therefore
requires the paired original kernel resource/module owner, not just macros
or an existing equivalent B helper. No such owner is introduced for this
finite modern read-only integration.

## Retained algorithms and actual binding

FastGetProfileDwordW, FastGetProfileKeysW, FastGetProfileStringW,
FastGetProfileIntW and FastWriteProfileStringW retain their original bodies.
The uncalled write body is deliberately retained even though the selected
native provider rejects write access. Do not remove code for lack of a caller.

The WOW32 entry bridge binds wow_original_task_profile and
wow_original_profile_int through the existing typed B profile interface.
EDIT preferences use the integer callback for desktop LeftOverlapChars and
RightOverlapChars. B wow_profile_native.c opens only the selected native
read-only section keys, explicitly chooses the machine registry view for
compatibility values, and rejects impersonation, policy requests and writes.
It neither creates absent keys nor synthesizes values.

The task string wrapper preserves the existing bounded-buffer contract:
nonzero destination/capacity, valid key, supported section, no byte-size
overflow and fallback shorter than capacity. Original FastGetProfileStringW
calculates the byte allocation and copies the fallback; deleting this wrapper
would lose those boundary checks. The integer wrapper preserves fallback
initialization and the original algorithm. Neither adds an asynchronous
handoff, a second cache or an identity state machine.

## Verification scope

The unchanged starting unit compiles successfully with real product flags.
Complete-original and individual value-reader restoration trials fail and
their full diagnostics are retained. The declaration/line candidate compiles
successfully; final duplicate-include removal passed the final cached build.
Both existing profile fixtures and final-package SOL Options passed on final
inputs. No Full is due before all99 S26 files are completed.
