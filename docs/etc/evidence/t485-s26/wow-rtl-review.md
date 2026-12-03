# S26 file98: rtl/wow.c

Source review complete; P46 product delivery pending. Non-error differences:
7 points/379 lines ->4 points/204 lines (-3/-175).
XP object f41bc305fe60cec39e1cd7859c801ef31b859433.

## Restored units and composition

Restored the complete original PhkNextValid, the three original conditional
HMValidateCatHandle helpers, the original debug HMValidateHandleNoDesktop,
and their surrounding original comments/conditions. The existing four
_USERK_ exclusions still prohibit selecting this translation unit as a kernel
provider. No new exclusion condition was invented. Inactive original units
are retained rather than discarded for having no product caller.

Restored original #include "wow.h". The previous search order selected
mvdm-host/inc/wow.h (compiler log: CURSORRESOURCE redefinition). Prioritizing
the original USER inc directory for this one product unit and its existing
view fixture fixes resolution without a source rewrite or new facade. The
same real product-profile compile then passes. Original excluded-arm extents
are restored, removing four redundant diagnostic resets.

## Four residual complete functions

- HMValidateHandle, original150-233: validates shared handle index/uniqueness,
  rebases desktop allocation, enforces restriction flags, and sets type-specific
  invalid-handle error.
- HMValidateHandleNoSecure, original242-276: same original handle-table lookup
  and desktop rebasing without the secure-process check.
- HMValidateHandleNoRip, original353-383: validates and enforces restrictions
  without reporting the ordinary invalid-handle error.
- HMValidateSharedHandle, original419-468: validates shared allocation identity
  and reports invalid monitor/handle errors.

All four read original gpsi->cHandleEntries and gSharedInfo.aheList via the
original inc/wow.h macros. These are XP USER kernel shared-handle ownership,
uniqueness and object-address contracts, not an application handle collection.
The complete original-unit compile fails on cHandleEntries at all four call
sites. Merely adding the field cannot supply the real modern USER object table
or make its kernel pointers into borrowed application WND objects.

Current control consumers resolve HWND through wow_window_client_validate_window
and its no-rip variant, with native validity plus retained generation/borrow
ownership. The no-rip entry preserves LastError for ordinary invalid HWND,
but does not hide allocation/lifetime failures. Callproc resolution has its own
typed context provider in wow_class_register_bindings.h. Native hook and monitor
operations remain public USER operations; there is no valid XP private handle
table to install behind these four bodies. This is the concrete native object
boundary, not an argument that unused source may be removed. No duplicate table
or new dispatch mechanism is added. All four residuals remain owner-pending.

## Evidence

build/t485-s26/p46: original/before bytes, wow-original-units compiler failure,
wow-original-include failure and resolved-header trace, wow-include-order pass,
wow-candidate pass, unit dispositions and final raw-byte census. Candidate
compilation does not replace final product linking/acceptance. The current
view/navigation tests retain real original relationship algorithms. Guest
and native hook dispatch are unchanged.

P46 delivery: cached full build, dual publication (26 hashes), six related control fixtures and real SOL Options passed. [Receipt](p46-result.json). Earlier pending statements above describe review-time state.
