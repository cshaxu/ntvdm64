# S23 P21 OEM file conversion review

DIR file61 is src/mvdm-host/oemuni/file.c. Fixed XP blob
95d3abaa91cc43653f73448a4731207e10ae5d1a has the same SBCS assumptions
that the earlier OEM tests reproduced in OpenNT. The reference is the raw XP
object, not a normalized historical snapshot. Before18points/43lines; after
15points/40lines. Five original FE_SB exclusions remain unchanged.

## Point dispositions

| Stable points | Before removed/added | Decision and exact contract |
| --- | --- | --- |
| X00482, X00483 | each0/1 | Restore original excluded-body line extent; remove independent markers517/558. |
| X00484 | 0/8 | Keep bounded initialized Unicode result and encoded OEM length, using existing RTL size API. |
| X00485 | 1/2 | Keep encoded prefix byte offset; WCHAR subtraction is not an OEM byte offset. |
| X00486 | 0/1 | Mapping attached to X00485's necessary extra statement; not an independent functional justification. |
| X00487 | 1/1 | Compare current-directory caller capacity with encoded bytes including NUL. |
| X00488 | 0/1 | Restore original branch extent and remove independent marker638. |
| X00489 | 1/1 | Pass actual caller capacity, saturated at the original USHORT limit; never n+1 or modulo65536. |
| X00490 | 1/1 | Short-buffer return is required OEM byte capacity, not WCHAR count. |
| X00491, X00492 | each1/1 | Volume and filesystem converters receive the actual caller capacity. |
| X00493 | 0/2 | Independent Unicode capacity and conversion status are required for computer-name output. |
| X00494 | 0/1 | Mapping attached to the X00493 declarations, not independent justification. |
| X00495 | 1/1 | Allocate the known Unicode maximum, independent of the unrelated OEM byte capacity. |
| X00496 | 1/1 | Saturate the counted OEM capacity before USHORT narrowing. |
| X00497 | 1/1 | Unicode provider updates its own capacity, not the caller's OEM byte count. |
| X00498 | 1/7 | Check conversion result, return required size/error and free storage; original ignored failure and returned TRUE. |
| X00499 | 0/1 | Mapping attached to X00498's necessary failure handling. |

## Actual consumers and evidence

GetFullPathNameOem is reached by DEM demfile/demmisc, COMMAND cmdpif and WOW
wdos; GetCurrentDirectoryOem by WOW wdos; volume information by DEM demgset,
demlfn, demsrch and WOW wkfileio; GetComputerNameOem by demgset's original
DOS computer-name service. All remain implemented in this original file.

[Original OEM investigation](../m0-t420-s37-oemuni-capability-review.md)
records the actual original full-path failure: CP932 encoded length11 was
returned as10, prefix byte offset6 as5, and the required terminator remained
sentinel90. It separately reproduces the current-directory n+1 overflow and
volume-name/filesystem-name output canary corruption. Computer-name cases
cover short/zero output,65536 capacity and injected conversion failure.
The current test/mvdm/oemuni/oemuni_dbcs_fixture.c compiles the real file.c
and uses public WideCharToMultiByte(932) for an independent byte oracle.
This is a controlled conversion-provider test, not a claim of a real CP932
host or guest acceptance run. Existing ordinary-host family/failure fixtures
and real DOS/WOW LFN integration supplement that boundary evidence.

Responsibility is original OEM translation. Original limitation is demonstrated
SBCS character-count/n+1/ignored-status behavior, also present in the pinned
XP blob. The retained implementation reuses original storage, cleanup and RTL
conversion/size providers. It adds no replacement conversion algorithm,
lookup, callback or wrapper. Importing ANSI BaseClient would change OEM policy;
using caller OEM capacity for Unicode storage conflates two different units.
The size and prefix operations cannot be replaced by WCHAR arithmetic.
No adaptation was retained merely because an existing adapter calls it.

## Mechanical and delivery proof

build/t485-s23/p21/mechanical-proof.json proves meaningful code unchanged
while removing three independent markers. All five error markers remain.
Original excluded-body extents restore selected line positions; markers
coupled to additional necessary statements remain with those functional groups.
Those mappings alone are not evidence to retain a functional change.

Whole-file review is complete. Remaining15 points are pending owner decision,
not approved. Files61/429;499 ordered points plus5 associated=504/7321;
6817 remaining, pending242audit+12audio=254. Delivered reduction3points/3lines; cumulative262/521. Cached build0, dual26
hashes, three existing OEM fixtures and real DOS/WOW LFN pass.
No new architecture dependency, product state, or original guest change.

## Verification boundary

The broad oem-tests build exposed three stale PIFEXTHDR fixtures and a font-retry
DEM projection missing four constants. These unrelated targets are not passes.
The exact existing family/failure/dbcs targets were freshly built, all passed,
then real DOS/WOW LFN passed. No product change was used to mask fixture failure.
[P21 receipt](s23-p21-result.json) retains attempt logs and package identities.
