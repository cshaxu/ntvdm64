# S26 file44: vddsvc.h

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89, public/sdk/inc/vddsvc.h.
Nonerror16/28 ->10/22; reduction6points/6lines, format only. Three excluded arms retained;104 logical line checks pass.

## Ordered dispositions

X07589-592 and X07603-604: six inserted #line directives eliminated by original physical excluded extents. No selected tokens changed.
X07593: setEAX/setAX; X07594-602: setEBX,setECX,setEDX,setESP,setEBP,setESI,setEDI,setEIP,setES. Ten points/eleven declarations preserve explicit WINAPI; all remain pending owner decision.

## External ABI and actual consumers

Pinned original public/sdk/lib/i386/ntvdm.lib SHA256 b351b0b7bd5d3a6121c22dde3b58422dd0bf4fed10129b14fcc5e1e36b7025d1 provides all eleven _setNAME@4 symbols. Exact import evidence: build/t485-s26/vddsvc/original-imports.txt. This is an original external binary ABI, not a claim based only on current autonomous implementations.
Production direct includes are mvdm-host/vdd/vjoy/vjoy.c and mvdm-host/vdd/mscdex/vdd/vcdex.c. Actual VCDEX compile flags use default calling convention. Current object imports _setAX@4; all-original-declaration candidate compiles but imports _setAX, inconsistent with original ABI. Both object results are retained; compile success alone is not ABI success.
Global /Gz was tested as an alternative: _setAX@4 is restored but _setCF becomes _setCF@4 and _VDDInstallUserHook becomes _VDDInstallUserHook@20. Current generated product export bindings retain direct cdecl providers for those symbols; selected setters use debugger/register_exports.c explicit stdcall adapters. Therefore a global flag is not a local equivalent fix. This exposes a broader mixed ABI boundary; this review does not claim all current VDD exports match XP or silently expand/change provider semantics. A wider ABI normalization would need its own affected-provider audit and tests, not a second wrapper inserted just to move this diff.
No production behavior changed. Calls keep current ABI; only redundant logical anchors are removed. Host/guest and lib-nxvm untouched. Format-only recovery accumulates to next substantive batch; no Full.
