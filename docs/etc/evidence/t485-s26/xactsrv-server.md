# S26 files15–16: XACTSRV message and server handlers

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89. Per-file
original objects, compile and byte-sensitive measures: build/t485-s26/net-debug.

| Point | Original location | Removed/added before | Decision |
| --- | --- | --- | --- |
| X07406 | apimsg.c:114 | 0/1 | Restore excluded ANSI arm length; remove redundant line anchor. |
| X07407 | apisrv.c:28 | 1/1 | Restore original lmbrowsr.h include; import exact original header at public/sdk/inc. |
| X07408 | apisrv.c:357 | 185/1 | Restore complete original XsNetServerEnum3 and its surrounding original text. |
| X07409 | apisrv.c:651 | 0/1 | Preserve debug error arm and original extent; remove redundant line anchor. |

apimsg.c1point/1line becomes0/0; apisrv.c3points/189lines becomes0/0.
Both retain one existing error arm and all nonexcluded original bytes and
physical line positions. New lmbrowsr.h is byte-exact, zero mirror delta.
No new state, adapter function, dependency callback or original guest change.

The previous deletion cannot be justified by absent production callers.
XS_NET_SERVER_ENUM_3 and its original prototype already exist in mirrored
apiparam.h/xsprocs.h. Current host SDK LMServer.h declares NetServerEnumEx;
the original lmbrowsr.h compiles using existing XactSrvP.h dependencies.
Actual profile32 compilation with the restored whole function and header
passes. The private Browser provider remains the existing finite unsupported
return in compat/remote_browser.c; original NULL-transport enumeration uses
native NetAPI. No claim of enabling a private Browser service is made.

Extend the existing server_enum_test, not a parallel harness: both Enum2 and
Enum3 exercise levels0/1, invalid level, short/empty/more-data replies, native
error and SEH cleanup, plus unsupported private transport. Enum3 validates
converted domain/first-name arguments. The original conversion and provider
owners are checked in the link map. Final full link and runtime tests pending.

The first complete build failed at the VDMREDIR link: the current SDK declares
NetServerEnumEx but its NetAPI32.Lib omits that symbol. The actual system x86
NETAPI32.DLL exports it. Retain the restored original function and generate a
single-symbol import library using the existing MSVC .def/lib build method.
This is a real native DLL import, not an API replacement or a success stub.
The build-only import artifact adds no mirror diff. Final import spelling,
stdcall linkage, product loading and targeted tests must still be verified.

Progress16/99 files,88/881 original points plus4 replacements;30restored
delivered,22local restorations,40pending decisions,793original points
unreviewed. Current non-mvdm274files,164byte-identical,182nonerror-identical,
92different,833points/30085lines. Local cumulative reduction48points/2835lines;
delivered26points/2623lines. P5 batches these five completed files.

## Final P5 verification

[Receipt](p5-result.json): cached full build, dual26 identity checks,
original Enum2/3 controlled cases, actual NetServerEnumEx DLL binding and
real DOS redirector integration passed. No main integration. Earlier pending
text records audit-stage chronology, superseded by this verification.
