# S23 P80 suballocation layout

Ordered files321-322: suballoc/suballcp.h and suballoc/suballoc.c.
[Original identities and measured points](s23-suballoc-points.json).

X06182-X06185 are inserted diagnostic directives following original excluded
branches. No functional or ABI reason requires those differences. Restore
the retained original bytes and physical line positions. All original structs,
macros, allocation/free algorithms and callbacks are unchanged; no new binding.
Three header exclusions and one source exclusion remain exactly selected.
All141/header and746/source matching retained lines map to their original lines.

Nonerror header3/3 becomes0/0; source1/1 becomes0/0. Batch-4points/-4lines.
Raw header6/13 becomes3/14; source2/8 becomes1/12: excluded-span blank padding
changes raw counts, not retained source. Byte-sensitive nonerror counts exclude
only the evidenced original arms, never diagnostic lines outside those arms.

Local2 files complete, not delivered. Global1340 files,797 byte-identical,
1009 nonerror-identical,331 different,2910points/40063lines. Last delivery320/429;
pending887 unchanged. Cumulative delivered5381/7012; including local5385/7016.
No build yet: these are formatting-only recoveries accumulated under the
owner's batch rule. Last Full320; next330. Original guest unchanged.

## Final P80 delivery

Cached build0, dual26 hashes and Full32/32 passed on the final package.
[Receipt](s23-p80-result.json) supersedes local pending-delivery status above.
330/429 delivered; global2891points/40044lines; batch-23points/-23lines.
