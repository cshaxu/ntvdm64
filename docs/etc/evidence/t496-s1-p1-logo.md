# T496 S1 P1 Win9x Setup artwork

Base 716f535e0. No mirror, guest or host implementation changed. Non-error
mirror delta 0 points and 0 lines. This verifies media preparation and boot
artwork only. Installer INF selection and complete Me installation remain open.

## Selection

PREPARE-CABS checks loose and CAB sources. WINLOGO decodes WINBOOT.SYS first.
If no usable stream exists, validate and copy SULOGO.SYS without recompression.
No usable source means no generated LOGO.SYS. Conflicting valid images, I/O
errors and ambiguous encodings fail preparation. APPLY and SETUP tolerate
absence. WIN already omits /LOGO when absent.

The Me sample contains a PKCS#7 CTL named CATALOG.CAB. CAB scan recognizes
that container by type, leaves it unchanged and still rejects malformed CABs.
The supplied Me WINBOOT.SYS had no supported DS image. SULOGO.SYS in WIN_20.CAB
was a 129078-byte 320x400 indexed bitmap with the same 236 palette boundary.
The released COMPAT95.SYS already supports this format. No driver fork or
format relaxation was needed.

## Medium checks

Local evidence under build/win9x-logo-p1. Cached tools/build.cmd and
compat95-logo-tests succeeded. Host A9370029-5320-4E4F-87A8-225E0764A267
verified at both targets (26 component checks and four manifest checks).
publish-addons verified 16 driver images and 12 utilities in assets/release.
Nine other utilities differed only in two copies of the link timestamp,
checked by byte comparison. The release transaction includes their hashes.
The audited unit checkpoint passed 878 runs including both CPU profiles.
The checkpoint lists 198 cases outside its selection.

verify-win95-setup-media used isolated media copies, applied and reversed the
patches, tested damaged input refusal and verified original hashes. The initial
Me check assumed one new folder across both edits. PRECOPY1.CAB gains one
for payload and another for catalogues. Original compressed bytes were checked
across each step on all three saved sets. The revised Me run passed.

| Media | Members checked | Changed CABs | Artwork SHA256 |
| --- | ---: | ---: | --- |
| 95 | 1968 | 4 | D955E60ED9BFF8056DC3829832DE7AB35CCD33752DB4481287B4B1CA9524C62F |
| 98 | 5584 | 5 | 7F8208C282AD8387AEB699E73589E884EC67495A0B735AC62AFB07253F372409 |
| Me | 5807 | 3 | 11F6D51D04D01B7956BEFD1431F701B35817BA770D78A3DC35AAFF0ADEAC4E2B |

Results in media95, media98 and retryme. verify-setup-artwork passed missing,
invalid, fallback, primary preference and invalid CAB cases. The launch profile
suite passed with and without artwork. run-bootlogo passed five DOS sessions
using driver SHA256 44DE21034C9D4B6023D8AD657FB64FFE33EC33F11491081B1F6D312D5E9A1AAD
and the three original images plus two negative controls. Checks cover palette
animation, handoff and interrupt vector retirement (dos/result.json).
