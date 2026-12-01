# S23 P96 WOW notification mirror review

Ordered file417 is src/mvdm-host/wow32/wuman.c. Fixed XP SP1 original blob
6a593ab153461ee925d1fc5c2ba3c7d0be6ab5f1 supplies the raw original. Before/after
hashes and every remaining point are in build/t485-s23/p96/wuman.c-proof.json.
Nonerror7points/24lines become5/22 (-2points/-2lines). Raw9/52 becomes11/66;
the raw-only growth is original-length blank layout inside two proved DEBUG
exclusions. Both original frames/errors remain. All220 retained nonblank
original line mappings pass; no normalization masks source differences.

| Point | Evidence and disposition |
| --- | --- |
| X07226 | Retain exact existing guest page-domain declarations; original precomp does not declare those explicit guest-address providers. |
| X07227,X07232 | Restore original-length excluded DEBUG layout and remove independent line corrections. Completely eliminated outside exclusions. |
| X07228 | gpsi is a native process pointer, while USER16 dereferences this published value through CCPU guest page tables. Existing page-domain allocation constructs the shared-info/server-info/handle-table view using guest addresses. Keep this single provider call; do not leak a native pointer into guest memory. |
| X07229 | Original static CallCsrFlag is a native DLL byte. USER16 TEST/CLEARCALLSERVERCONDITION accesses a guest writable byte. Existing page-domain allocation supplies that byte adjacent to the guest TEB. Keep the single guest-address provider; no new flag or owner. |
| X07230 | Restoring original Status fails the actual product build with C4101 (unused local). Revert that trial, restore sbi spelling, and retain the public SYSTEM_INFO type. No dummy use or warning suppression. |
| X07231 | Complete original NtQuerySystemInformation region fails actual product compilation: error C2039, MaximumUserModeAddress absent from the selected SDK SYSTEM_BASIC_INFORMATION in winternl.h. Existing GetSystemInfo supplies the public maximum application address without recreating an undocumented structure. Keep its two statements and required mapping. |

## Full-chain checks

WU32NotifyWow publishes addresses into the original USERCLIENTGLOBALS outputs.
The existing mvdm_softpc_wow_page_domain.c provider creates a guest virtual
allocation, stores guest addresses in its shared view, and places the writable
CSR flag after the guest TEB. It returns0 when the domain is inactive. Native
gpsi and the static byte are not SAS addresses; neither provider establishes a
new second lifecycle. The unchanged real CCPU page-domain fixture checks the
shared view through c_sas_dw_at, guest address bounds, expected server/table
offsets and system metrics at lines5479 onward; lines6304-6310 translate the
CSR flag with writable access and verify guest-visible writes. These checks
passed with the same providers in P93; no provider/test change invalidates that
evidence. Current published guest startup will separately exercise NotifyWow.

The query control restores the complete original declarations, API call,
assertion and result assignment, rather than changing one token or inventing a
lookalike type. Its command is derived from original_wuman's real Ninja compile
flags/includes; compile exit2 and C2039 are recorded under build/t485-s23/p96.
NtQuerySystemInformation already has product import aliases; the demonstrated
obstacle is the selected structure's ABI surface, not a missing API. Adding a
parallel private structure to hide this small public-query difference is not
a smaller implementation and has not been done.

## Delivery state

Cached full build0, dual26 publication and final-package Product8/8 passed.
Original query compile C2039 and the failed unused-Status C4101 trial are
preserved separately; the latter was reverted before final build/publication.
No dummy assignment or warning suppression was added. [Receipt](s23-p96-result.json).
417/429 reviewed and delivered,0 local,12 unreviewed. Initial7232/7321 points
reviewed,89 unreviewed; pending1309. Cumulative6010points/7709lines.
Global1340files,798byte-identical,1060nonerror-identical,280different,
2286points/39372lines (deleted32350/added7022). All3086 source hashes and
1746 exact guest originals verified. No new Full pass claimed; next420.
