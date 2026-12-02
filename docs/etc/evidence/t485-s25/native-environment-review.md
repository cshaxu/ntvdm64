# S25 native environment contract review

Reviewed at P17 `5eea65efa`, against raw Git object
`a2f6d7c93aa4f11efc51147566d5961c59a8ef89` in the pinned XP repository.
This is a source-verified unchanged group, not a new product delivery.

## GUI thread connection

XP `windows/core/ntuser/inc/user.h:3384-3389` checks the current native
Win32ThreadInfo and calls USERTHREADCONNECT when absent. XP
`windows/core/ntuser/client/winmgrc.c:2093-2104` exposes the same connection
operation through IsGUIThread(TRUE). Thus the public native USER provider in
`src/compat/wow_native_environment.c` owns the correct resource: a host GUI
thread, not a guest task or an autonomous connection flag.

The current implementation queries actual GUI state after conversion instead
of accepting any nonzero conversion result. It preserves incoming LastError
on success and reports failure without publishing a cached connected state.
The direct consumers are window-client state creation and task lifecycle
initialization; control-client/precomp.h also binds ConnectIfNecessary to it.
The selected mirrored client calls in dlgbegin.c and winmgrc.c pass zero as
their failure result, matching the binding's return zero. This conclusion
does not license that binding for arbitrary nonzero failure-result callers.

Reading fixed XP TEB offsets in a modern process would not improve this
contract. Keep the native API boundary; no copied private USER implementation
or outward project dependency is needed.

## Highest user address

XP `windows/core/ntuser/client/clinit.c:116` initializes gHighestUserAddress
from SYSTEM_BASIC_INFORMATION.MaximumUserModeAddress. XP
`base/win32/client/process.c:6580` uses that same field for
GetSystemInfo's lpMaximumApplicationAddress. The current provider queries the
host's value and preserves LastError, with no guessed 2GB constant or cache.
The control-client header binds both gHighestUserAddress and
MM_HIGHEST_USER_ADDRESS. Original edslrare.c and edmlonce.c use the former to
classify the incoming create-string value. Keep the current-process API;
substituting the physical host's architecture is not required by this caller.

## Coverage and disposition

Existing wow_dialog_native_owner_probe checks connection, repeated connection,
LastError preservation and nonnull address limit. It is part of the current
wow-controls target. wow_edit_native_fixture additionally contains a fresh
thread connection check, but this review does not claim that historical
fixture is currently a built gate. Source review is sufficient to classify
this bounded group unchanged; no new runtime run is claimed here. Allocation
failure injection and exact address-limit equality are not asserted by the
listed native probe.

Both functions remain unchanged. Product, mirror and original guest delta:
zero files, zero points, zero lines. Existing P17 publication is unchanged;
no rebuild, republication or repeated Full is warranted for this record.
Register total becomes19 delivered repairs and12 unchanged verified groups;
1873 production inputs remain the inventory scope, not a completion count.
Seven changed production files remain since P13 Full. S25 is still active.
