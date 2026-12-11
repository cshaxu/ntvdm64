# T495 S5 installed-profile NLS initialization

Owner authorizes the shared Win95/Win98 WIN.CMD to read the installed copy's
SYSTEM.CB and apply DOS country/codepage after unchanged XP initialization.
The owner subsequently accepted S5 closure at this bounded NLS/startup scope
and requested cached full build, publication, Full, commit and push. Delivery
is recorded in the final result below; complete Win98 installation is not claimed.

## Contract and implementation

The XP cmdconf filter still discards supplied COUNTRY lines and generates one
from host user country/GetOEMCP. No NTDOS or host mirror changed. Original
NLSFUNC.EXE and COUNTRY.SYS remain in the selected runtime SYSTEM32.

WIN.CMD reads SystemLocale/OEMCP from its parent SYSTEM.CB through existing
INI.EXE, validates the fields and queries the explicit locale's default country
with LOCALE.EXE. Host user overrides/default identifiers are not substituted.
No SYSTEM.DAT parser, locale table, Chinese constant, new VxD/SYS/DLL or
first-stage installation change is introduced.

NLSSET.COM calls original DOS38FF/6602, verifies38/6601, then DOS EXECs pending
WININIT.EXE and WIN.COM. Numeric syntax, missing provider, API failure/readback
mismatch or child failure prevent subsequent programs. It preserves the original
system codepage and installs no hook. Native batch dispatch is deliberately
not used for guest startup: the initial test showed a BAT could reach host CMD
in DOSONLY0. Final COM tests map all26 letters into private directories.

LOCALE.EXE is a generic explicit-locale country query. NLSSET.COM is a generic
DOS NLS setter and sequential zero-argument program launcher. Both are published
under assets/release and deployed by APPLY/SETUP; tools stay under tools.

## Initial verification

[Results and hashes](t495-s5-nls/result.json) identify the new images. Cached
addon build and publication succeeded; existing executable images are unchanged.
The complete maintained SPC486 unit checkpoint passes607 cases with97 recorded
outside-selection cases. New locale unit covers five locales plus default,
neutral, invalid and malformed controls. NLSSET instruction units cover numeric
overflow, provider/settings/readback failures, memory resize, EXEC parameters,
segment restoration, child error propagation and suppression of successors.

`test/integration/nls/verify.mjs` uses the frozen official runtime at
build/t495-lfn-final/runtime and all26 private mappings. Eight real DOS cases
pass: country/activeCP1/437,49/850,86/936; original systemCP437 retained;
Chinese DBCS A1-FE returned; unknown country/codepage, overflow, invalid child
and missing NLSFUNC cannot execute the successor. COUNTRY.SYS is the original
runtime file, SHA256c20bf3630fb9deee8ae444209b1442652961922e78b4c00e64b9a538a06e2792.

Updated setup-profile tests pass normal preparation/recovery and missing,
ambiguous, host-default and malformed SYSTEM.CB controls. Rejection preserves
the last PIF and does not call the launcher. First-stage behavior is unchanged.

`test/integration/nls/run-windows.mjs` copies inputs into O:/tmp and uses only
native observers. The initial O:/drivec/WINDOWS input retained an O: mouse path
that was absent from the private mirror; both original and new WIN.CMD failed
before desktop, so neither is treated as product failure evidence. The explicitly
selected previous isolated O:/tmp/w95jft1/WINDOWS C:-root input reaches a real
Win95 desktop with DESKBOOT/DESKRDY Win16 witnesses and a nonzero USER desktop
handle. The Welcome window remains; the observation times out, so normal
shutdown is not claimed. [Win95 frame](t495-s5-nls/win95.png).

Win98 uses a fresh copy of O:/tmp/w98formal01/drivec/WINDOWS and a private copy
of its source media. Original SCANREG repairs its registry; the observer sends
Enter only after the explicit successful-repair/OK text. Original second-stage
Setup reaches hardware driver-database initialization with legible Chinese
labels. [Win98 frame](t495-s5-nls/win98.png). This is startup/initialization
progress, not completed installation or desktop acceptance.

## Limits

Non-error original mirror delta:0 points/0 lines. No source-install mutation, CAB replacement change or mouse-path change occurred.
The owner-requested final cached host build is published to assets/release and
O:/WINNT/SYSTEM32 as package6301F166-327B-4CC4-A0B4-A9A1A830EE62;26 image
hashes match. Addons remain only in assets/release. Initial Full attempts are retained in build/t495-s5-nls-final; the final
consolidated result below identifies the refreshed addon units and retries.
Modern explicit-locale defaults can vary from historical locale data; unsupported
COUNTRY/codepage pairs fail through original DOS APIs. This delivery does not
qualify arbitrary locales or all non-ASCII DOS file/console conversions; it does
not change host OEM conversion policy. Full Win98 installation remains open.

Build/evidence details, including failed fixture attempts, remain under
build/t495-nls-apply. The final setup checks and runtime identities are recorded
there; failed attempts are not counted as passes.

## Final delivery preparation

The cached x64/SPC486/addon build completed and the original thirteen host
components were transactionally published to both destinations. No host source
changed. The final package is6301F166-327B-4CC4-A0B4-A9A1A830EE62;
build/t495-s5-nls-final/publication.json records26 matching hashes and retained
prepublication copies. Owner manual testing was invited immediately afterward.

The first Full entry rejected a test-input mistake before any gate: it was given
stamped images where inputSha256 requires original build products. The corrected
entry uses those original products and the unchanged published package.

The installed-profile fixture additionally exposed a PIF argument-length limit
when both WININIT and WIN used full installation paths. WIN.CMD now uses relative
WININIT.EXE/WIN.COM from the PIF's already explicit installed working directory.
The final setup-profile and installed LFN profile checks pass; no binary rebuild
is required for this script-only correction. Real Windows startup is rechecked
against the final package. The earlier initializer fixture input lacked
WININIT.INI and correctly failed; it is not an initializer pass.

## Final corrections and retained controls

Relative program names fit the PIF tail but did not preserve Windows startup:
the same frozen host and Win95 source reached a fatal exception with relative
WIN.COM and reached a witnessed desktop with the full-path control. Win98 also
showed an exception with the relative-only candidate. These are failed
candidates, not acceptance. NLSSET now calls original DOS60 to canonicalize
each program before EXEC; it fails closed on canonicalization failure. The PIF
retains short relative names and its explicit installed working directory.
The final32 addon unit groups include absolute EXEC paths and resolution failure.

Full also exposed two maintained fixture gaps: the launch selector omitted
LOCALE/NLSSET, and desktop validation required the old direct WIN.COM PIF.
Both now check the actual NLS startup chain while preserving installation,
CONFIG/AUTOEXEC, DOSONLY and desktop/lifecycle assertions.

Owner explicitly approved pinning the nine existing LFN private exports to
their observed ordinals, including142/146, and retiring the contradictory empty
slot assertion. No exported function was added or changed. The resulting
thirteen build products differ from their preceding inputs only in precisely
classified COFF/export/debug timestamps. Final packageFC337648-88EB-4E6E-BB0E-A2F6F42BEE00
is dual-published with26 hash matches. The exact comparison and publication
receipts are under build/t495-s5-nls-release.

The original Full attempts retain all failures: wrong stamped cache input,
missing Terminal observer argument, outdated export/launch contracts, missing
selector payload and a concurrent broker ownership refusal in WOW native launch.
Passed gates are retained. Final-package targeted retries cover the failed or
unexecuted gates; a rejected test start is never counted as a product pass.

## Accepted delivery result

[Consolidated Full receipt](t495-s5-nls/full-result.json):36 integration gates
passed, plus607 unit cases (unchanged575 and the final32 addon groups). This is
combined evidence across the two explicitly identified packages, not a claim of
a single unfiltered final-package run. [Input equivalence](t495-s5-nls/input-equivalence.json)
classifies every differing byte as a PE timestamp; executable code, data and
relocations are unchanged. NLS-sensitive Win95 gates run on the final package.
[Publication](t495-s5-nls/publication.json) verifies26 hashes.

The first final-package Win95 audio attempt passed WAV, desktop, LFN, fullscreen
and the registered exit1 boundary but missed the MIDI endpoint frequency
witness. A separate run with no other research guests active passed the whole
Win95 desktop/audio gate; the first failure remains in the receipt. This does
not establish its root cause.

Final real-DOS NLS controls pass8/8; final Win95 startup has a desktop witness.
Final Win98 startup again reaches hardware driver-database initialization with
legible Chinese. It is not an installed Win98 desktop or completed installation.
The owner closes S5 at the addon/setup/NLS scope, with that remaining acceptance
explicitly deferred. Non-error mirror delta remains0 points/0 lines.
