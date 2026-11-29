# S23 dbgdll.c ABI review

First DIR-ordered differing host file, X00001-X00003, each1point/2lines.
XP blob7dc1d44905a37a9bafca7626da9bdf9bf86a4e5a, original lines33,475,484.
The three changes add WINAPI to DbgDllInitialize,
xxxDbgNotifyRemoteThreadAddress and xxxDbgNotifyDebugged. This preserves
the native DLL entry/export caller ABI with the current default CCPU /Gd
build. Original XP i386mk.inc defaults to /Gz; dbgdll/sources has no override.

Actual experiment restored raw XP dbgdll.c and selected /Gz for all six DLL
sources, keeping their internal declarations consistent. Cached product
build fails25 unresolved imports, including _setFS@4 and _setGS@4.
The worker link map resolves _setFS and _setGS to original-softpc-cvidc's
accessfn.obj, using cdecl. Aliasing the decorated names would leave incorrect
stack cleanup for these arguments; this is not just an export spelling issue.
The other23 imports also require additional binding work. Adding those
adapters to remove three annotations transfers and increases complexity.

The experiment was withdrawn exactly to the preimage for dbgdll.c and
ntvdmd-dll/target.cmake; the cache was rebuilt successfully. No experimental
DLL was published. Evidence: build/t485-s23/p1/gz-candidate-build.log,
candidate-withdrawal.json and the worker link map. Current file hash remains
057c24011cf361cdf936d5f6f7410db17a8ff5bbee6d59866ae57660a6d5f50f.

Recommendation: retain the three minimal explicit ABI annotations, pending
owner decision. No source/#error/#line changes remain. Before/after3points,
6lines; reduction0points/0lines. Review completion is not approved retention
or delivered restoration. Host files reviewed1/429; existing points reviewed
3/7321, restored0, approved0, pending3. The urgent IRQ correction is separately
counted and does not complete that later file's whole-file audit.
