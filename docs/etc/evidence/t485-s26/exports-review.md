# S26 file99: server/exports.c

Source review complete; final P47 build, dual publication, BaseSrv lifecycle and Full acceptance passed. [Receipt](p47-result.json).
Non-error differences:2 points/24 lines ->2 points/11 lines (0/-13).

Restored original comments and hdrstop. The complete _UserSoundSentry body
was tried with its original NtUserSoundSentry declaration and function-level
packaging. The actual native-service link failed LNK2019 on NtUserSoundSentry.
Object inspection confirms _UserSoundSentry is COMDAT, and the actual link
already uses /OPT:REF: the unprovided private service is still required.
Thus a declaration and normal dead-code elimination do not make this restore
linkable. Removed that unsuccessful declaration/build candidate entirely.

The eight-line original helper calls XP's private USER service; modern BaseSrv
has no provided binding for it. It is not enough to add an empty stub or return
success. This remaining complete-function omission is supported by the actual
link failure, not merely by absence of callers. Adding a private system service
binding solely for this unused wrapper would expand the current interface
boundary; no such implementation is hidden in this audit. The original token
helper and all surrounding harmless text remain present.

The original LATER condition remains excluded by its existing #error. Restored
arm extent removes both redundant line resets without changing any code or
condition. Retained code follows original source line numbers directly.

The other residual is precomp.h -> base_interactive.h. Original server/precomp.h
imports the winsrv CSR server, usersrv, console routing and server heap/debug
environment. This object is used by the current BaseSrv composition, not loaded
as the XP winsrv DLL. Its actual modern binding supplies the existing explicit
interactive logon scope and typed NTDLL token query. The complete original
_UserTestTokenForInteractive body remains intact: token-size probe, allocation,
query, optional LUID output, status and LocalFree are unchanged.

The provider base_interactive.c captures a trusted process token only for a
visible windowstation, rejects SYSTEM_LUID and compares the bound authentication
identity. It does not accept a caller-supplied identity as the trusted scope.
The original private win32k/windowstation provider is not available as that
standalone BaseSrv implementation. Restoring the original broad precompiled
environment cannot supply its kernel-owned identity; the single finite include
is the integration boundary. No algorithm was moved to reduce the mirror diff.

Existing original_server_lifecycle.c covers invalid token/output preservation,
wrong scope, SYSTEM scope rejection, bind/unbind, impersonation restoration and
shared WOW creation using the actual original helper. Final build/link and Full
must validate the unchanged consumers; this review alone
does not claim that SoundSentry is an enabled product capability.

Evidence: build/t485-s26/p47 original/before bytes, XP object identity in
exports-file-before.json, exports-census-final, initial build.log (LNK2019),
exports-object.txt (COMDAT), and final delivery receipt.
Guest source and binaries unchanged. Residual remains owner-pending.
