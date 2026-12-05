# T490 S15 explicit host installation target

Owner reports missing PATCH after first-stage installation at O:/drived/WINDOWS,
with guest C mapped to O:/drivec and D to O:/drived. Actual
O:/drivec/SETUPLOG.TXT names the WINDOWS directory on guest drive D, with FileCopy=Passed,
RootFilesRenamed=OK and Restart=Passed. The old host-volume scan cannot find
that log; treating its guest target as a host path would also be wrong.

Owner selects the simpler Win31-style contract: after original Setup returns,
ask for the host Windows directory. SETUP.CMD now validates WININIT.EXE/INI,
WIN.COM and SYSTEM.INI, then uses its existing configuration routine to deploy
PATCH. No volume scan, log hashes, mapping query or automatic target inference
remains. Empty/missing/incomplete targets are rejected. The restart launcher
code remains diagnostic, not sole evidence of installation completion.

Run16 audit: launch_options.c accepts only leading --wait. main.c also has a
separate --resolve-guest-path query added by T490 S9 commit801c8c135. It is a
project addition, not an original parameter, and is unused by this repair.
--win16-style and --win16-style-all are explicitly rejected historical options.
Target arguments are forwarded. No Run16 or host-component change is made.

The existing workflow test now uses explicit stdin target selection and actual
PIF/INI tools with a mocked original-launcher return233. It validates empty,
missing, incomplete and completed host targets; a misleading guest D: log
cannot select a destination. No SUBST or path-query implementation is used.
This is script acceptance, not a new guest installation or second-stage run.
The first local candidate used LF and CMD failed label lookup; restored the
existing .gitattributes CRLF contract and reran final workflow successfully.
Final PIF/profile tests pass default /IS, explicit skip and invalid-option cases.

Delivered source SETUP.CMD to O:/pwin95/PATCH and repaired the owner's existing
O:/drived/WINDOWS/PATCH through --install plus the existing FATADD pair copy.
All12 payload hashes match; original WININIT.INI is unchanged and remains
pending for the next launch. SYSTEM.INI receives only existing adapter
configuration. Original guest executable bytes are not modified or rebuilt.
Prior local configuration evidence remains under build/t490-s15.

PACKAGE.CMD rebuilt the selected tool package, archived with native CMake ZIP
support. All24 archive files (including SHA256SUMS.TXT) match staged inputs.
No publication to O:/WINNT or its packages directory. The corrected ZIP is in
assets/release; live entrypoints remain tools/win95-setup. [Receipt](result.json).
Mirror delta0 points/0 lines. Tools-only targeted delivery; no host build or
Full rerun. S14 host Full35/35 remains historical acceptance of unchanged host
images, not a test of this script. Reviewed commit/push closes this follow-up;
unrelated performance files and their shared index are preserved.
