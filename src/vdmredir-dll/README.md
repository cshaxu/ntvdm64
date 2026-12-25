# VDMREDIR DLL target component

This directory owns only the non-mirror binding edge of `VDMREDIR.DLL`.
Original source, resource, definition and export ownership remain in
`src/mvdm-host/vdmredir/`.

`mvdm_redirector_dll_entry.c` contains the x86 stdcall loader entry to original
`VrDllInitialize`. The worker copy exports live in `src/ntvdm-exe/redir/`.
Compat owns bounded guest copy, asynchronous staging and unavailable
remote RAP bindings. The DLL does not own session, TLS, CCPU executor,
guest-memory lease or BaseSrv state.

The OEM copy boundary accepts capacity in encoded bytes including NUL and
returns the existing LAN buffer-too-small status before any guest write. Its
caller preserves the original unchecked BX=0/CX=0 cases. Original VrGetCDNames
owns sequential conversion and writes; the binding reads one packed far target
at a time and copies bounded bytes. Each target is read after the preceding
result write, preserving aliasing order. Converted names include their encoded
terminating byte, including under DBCS. These are
project-boundary corrections, not new guest error or atomic-write semantics.

The public server-enumeration route is owned by original
`non-mvdm/ds/netapi/xactsrv/apisrv.c`: `XsNetServerEnum2` calls public
`NetServerEnum` for the NULL transport supplied by original `VrNetServerEnum`.
The former unavailable Xs handler is removed. Only its private
`I_BrowserServerEnumForXactsrv` import remains unavailable in B compat;
its WORD/cdecl signature is declared in `../compat/include/remote_browser.h`.
The raw RAP transaction, remote password and Lanman session-key providers
still return `ERROR_CALL_NOT_IMPLEMENTED`; no SMB or credential implementation
is synthesized. Public enumeration reports actual native success/failure,
not the old blanket `STATUS_NOT_IMPLEMENTED`.
