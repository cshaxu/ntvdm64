# S26 file94: rtl/help.c

Source review complete;2points/8lines unchanged, both pending owner disposition.
No source change or new verification claim. Original bytes and the complete
two-point diff are preserved in build/t485-s26/p45/help.original.c and help.diff.

X08179 supplies the standalone unit's original WND/layout macros, the typed
native state provider and original userrtl declarations (including dialog
enumeration data). The original file assumes the enclosing USER compilation
environment. Removing these dependencies does not restore that environment.
The line reset preserves mapping but is not the reason for this boundary.

X08180 replaces only the per-window private property lookup, preserving the
entire original parent/owner traversal and desktop stopping rule. XP _GetProp
uses gpsi's private atomContextHelpIdProp and PROPF_INTERNAL. These are private
USER property ownership, not a portable public property name or native HWND
query. The current borrowed WND is a host projection, not the native kernel
property list, so raw _GetProp cannot interpret it as an XP server object.

The actual input provider wow_native_window_capture queries the documented
GetWindowContextHelpId for the real HWND and stores its local scalar in the
existing window observation. wow_window_client_context_help pins the exact
borrowed generation, reads that scalar, releases it in finally, preserves
LastError and leaves any lock it acquired. It never invents a missing ID or
performs a second ancestor walk. This is the native property boundary; moving
the XP algorithm into a shim or inventing a private atom would be larger and
incorrect. No new state or queue is needed.

Existing wow_dialog_navigation_fixture covers local ID, child inheritance,
owned popup inheritance, mixed CHILD/POPUP flags, missing owner and desktop
termination. It verifies the original algorithm with a finite scalar provider,
not the production generation pinning. Production provider/lifetime source
review is recorded above; no fresh runtime pass is inferred from fixture code.

P45 delivery: cached full build, dual publication (26 hashes), six related control fixtures and real SOL Options passed. [Receipt](p45-result.json). Earlier pending statements above describe review-time state.
