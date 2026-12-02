# S26 files17-20: original XACTSRV declaration closure

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89. Evidence under
build/t485-s26/xactsrv-header: source identities, actual profile32 compiler
controls, byte-sensitive per-file measures, excluded-arm line restoration.

| Point | Original location | Removed/added before | Result |
| --- | --- | --- | --- |
| X07410 | apisvc.c:894 | 0/1 | Restore original excluded-arm extent and remove line anchor. |
| X07411 | xactsrvp.h:36 | 0/1 | Preserve DBG error arm at original length. |
| X07412 | xactsrvp.h:63 | 2/1 | Restore original smb.h and smbtrans.h; actual compile passes. |
| X07413 | xactsrvp.h:67 | 1/1 | Restore srvfsctl.h; bind original TIME alias in existing SDK type facade. |
| X07414 | xactsrvp.h:69 | 1/1 | Restore ntmsv1_0.h and original ntlsa.h/ntsam.h dependencies; bind PNTSTATUS. |
| X07415 | xactsrvp.h:86 | 1/1 | Restore XactSrv2.h after its original dependencies; actual compile passes. |
| X07416 | xsunicod.h:84 | 0/1 | Preserve existing error arm with original physical extent. |
| X07417 | ntddser.h:43 | 0/1 | Preserve three error arms with original physical extent. |

Each of the four files now has zero nonerror differences; batch reduction
8points/13lines. Six paired error arms remain, unresolved0. Seven original
headers imported at original paths have exact pinned bytes and zero diff.
No original function, runtime state, callback, queue or guest is added/changed.

The original declarations were not proved incompatible by their prior omission.
The current B SDK facade deliberately supplies native base types and marks
ntdef.h included. It omitted two original aliases: TIME is LARGE_INTEGER
(ntdef.h:632), and PNTSTATUS is NTSTATUS* (ntdef.h:559). Restore those aliases
in that existing facade, not a copied structure or a new provider. The native
types and layouts remain unchanged. srvfsctl initially fails on TIME; the
MSV declaration trial selects modern ntlsa.h and fails on PNTSTATUS/missing
ntsam. Supplying the complete original declaration chain and aliases passes
real apisrv compilation. Current XactSrv2 also compiles unchanged. These are
not stand-ins for final whole-product build or runtime verification.

The seven exact imports are public/internal/base/inc/smb.h, smbtrans.h,
srvfsctl.h, xactsrv2.h and public/sdk/inc/ntmsv1_0.h, ntlsa.h, ntsam.h.
They preserve unused declarations; no product admission of an SMB server or
authentication implementation is implied. B has no new outer dependency.

Source review20/99 files,96/881 original points plus4 replacement points;
52restored delivered,8local awaiting Full,40pending decisions,785unreviewed.
Non-mvdm281files:171byte-identical,193nonerror-identical,88different;
825points/30072lines. Local cumulative reduction56points/2848lines;
delivered48points/2835lines. P6 must complete the twentieth-file Full checkpoint.

P6 cached full build exit0; independent assets/release and O:/tmp/n85C
publication13 images/26hash checks pass. Final package
925EDBBB-AFC3-4E67-9224-C2A35EBE28B8. Full started, not yet acceptance.
All source-register and census SHA256 identities rechecked against final code.

## Owner verification cadence revision

Owner requires targeted five-step delivery per remaining batch and Full only
after all99 audit files. P6 Full stopped at owner direction after7 passing
gates; it is incomplete and not reported as Full acceptance. Final-package
XACTSRV Enum2/3 and real DOS redirector targeted tests are running.

## Final verification

[P6 receipt](p6-result.json) supersedes the pending verification above:
cached full build, dual26 publication and final-package targeted tests passed.
All8 restorations now verified; no main integration.
