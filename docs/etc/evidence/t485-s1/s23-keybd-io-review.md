# S23 P50 keyboard BIOS address boundary

Ordered file220 is `src/mvdm-host/softpc.new/base/keymouse/keybd_io.c`.
Reference: XP SP1 `a2f6d7c93aa4f11efc51147566d5961c59a8ef89`,
`Source/XPSP1/NT/base/mvdm/softpc.new/base/keymouse/keybd_io.c`.
The linked point receipt records the raw blob and both source hashes.

## Complete-file disposition

The initial75 nonerror points/83lines comprise72 numeric line-directive
fragments and three address adaptations. Restore original layout around the
existing exclusions; preserve every selected original function, declaration,
table and comment. No new condition, exclusion, queue or ownership transfer.

| Stable point | XP line | Consumer and concrete boundary | Minimal disposition |
| --- | --- | --- | --- |
| X02604 | 2022 | `kb_setup_vectors` dereferences `pkio_table` to read NTIO's keyboard table. `effective_addr` returns a numeric guest-linear address; `InitIntelMemory` reserves host memory with `VirtualAlloc(NULL,...)`, and `host_sas_init` publishes its nonzero base. XP's direct cast does not produce a pointer into that reservation. | Retain the existing guest address in `phy_base`, add `Start_of_M_area` only for the native table pointer. Reuse the existing local rather than introduce a provider or alternate table. |
| X02605 | 2025 | `sas_loadw` maps to `sas_w_at` / `c_sas_w_at(LIN_ADDR)`, which calls `bios_read_word`. It consumes a guest address, not the native `pkio_table` value. | Read the12th word using the saved guest address plus12 times `sizeof(word)`. Restoring pointer arithmetic here would feed the host allocation address into guest translation. |
| X02609 | 2103 | `video.c` directly indexes `stream_io_buffer` and dereferences `stream_io_dirty_count_ptr`; `gfx_updt.c` reads and clears the count before calling the host stream updater. Both pointers originate from NTIO's numeric real-mode addresses. | Retain the two base additions at their creation. No algorithm or lifetime change. |

These are address-domain boundaries, not evidence based merely on current
adapter inclusion. The original selected memory allocator already obtains a
nonzero host base; changing `effective_addr` to return a host pointer would
break numeric consumers and SAS. Moving these three conversions to a new
shim would not reduce complexity. The original NTIO/guest binaries remain
untouched. The existing non-MONITOR exclusion is not reopened or expanded.

## Verification and delivery

Build-owned reconstruction compares all selected nonblank text after removing
numeric line directives; it also checks the complete multiset of existing
`#error` markers. Original-relative logical positions are checked separately.
This proves layout-only source restoration, not guest runtime acceptance.
Final counts, hashes and exclusions are in
[the point receipt](s23-keybd-io-points.json).
Cached full build, dual publication, keyboard controller/PIC checks and Full
remain required for checkpoint220 before this batch can be called delivered.

## Final source counts

75points/83lines become3points/11lines: -72points/-72lines.
All1468 matched original nonblank lines retain their logical position.
Local batch files211-220 restores299points/330lines; no selected behavior changes.
Global1340/797/953/387 files,6193points/44529lines (33275removed/11254added).
Progress220/429 files,2622/7321 initial points including five coupled points;
4699initial points remain. Pending533, approved0. Delivered reduction is still
1803points/2220lines; this batch remains local until final-package gates pass.

## Final P50 checkpoint

[P50 receipt](s23-p50-result.json) records cached full build0, dual26 verified hashes, source3086/guest1746 identities, UUID-only test derivation, actual controller/PIC90/0 and Full32/32. Earlier local/pending wording records the pre-validation checkpoint. Whole batch restores299points/330lines; cumulative delivered2102points/2550lines. Remaining adaptations are not claimed owner-approved.
