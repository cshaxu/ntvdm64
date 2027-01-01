# T520 host drive retirement

## S1 scope

[Approved audit](../../proposals/proposal-retire-host-drive-mapping-001.md#s1-p1-audit-at-1207ce34a1)
at 4c02159332. The owner approved S2 through S4, including C2 restoration.
VDMBOOT, VDMFAT, NTDOS, actual host drive assignments and user INI files
are outside the change.

## S2 regression

With the released 0.0.519 package and a new runtime-only profile referring
to an absent C root, L1 basic tools passed but dos-pair#2 hit the 10 s
hard stop (failed-test-QAjcHY and failed-test-oZzWww include the initial
and revised reproductions). The old startup read the private root before
COMMAND. The timeout is a failed user scenario, not an error-code trace.
The permanent case uses the shared isolated package without copying it.
Exclusive creation, byte comparison and removal bracket the run.
T519 provides the earlier no-profile control. The failing case and its fix
travel together to keep main green.

## S3 implementation

Removed the loader, per-drive map, mount selection and clone, dual path
command transport and file API redirects. Retain per-VM drive directories,
OEM conversion, console dispatch, volume queries and rejection of host
device changes. The first link found a transitive ASSERT dependency in
cmdredir and cmdmisc. Bind the existing ntrtl header directly.

| XP file | Earlier points/lines | Current points/lines |
| --- | ---: | ---: |
| cmdconf | 6/11 | 3/8 |
| cmdenv | 4/15 | 4/14 |
| cmdexec | 13/56 | 13/54 |
| demlfn | 2/8 | 3/8 |
| demsrch | 4/18 | 4/17 |
| oemuni/file | 17/41 | 16/43 |
| Entire C2 | 1326/5553 | 1323/5548 |

inventory-host-mirror-diffs compared t520base and t520post. Restoring
XP statements changes hunk boundaries. C1 remains zero and all 1746
guest files remain identical. Six C2 files net -14 physical lines.

Production excluding Markdown changed by +92/-736 across 29 files. Net
-644 including -14 in C2 and -630 outside the mirrors. No export ordinal
change. NIDDB tests exercise per-instance state with controlled selection,
including a copied non-empty pointer array, cleanup and CPU ownership.
This is not evidence of two live NTDOS Windows VMs.

## S4 verification

The last build and the original release differ in executable contents.
The staged 0.0.520 host manifest is
70f1adc1d82f31bc81b38c89164c8b5ab15f7155bfa8890d191bd8b3012640c9.
The stale INI regression passed in the candidate. No [Drives] parser
or ntvdm64.ini reference remains under production sources. The gate
checks actual lookup, boundary and launch registrations and every test
executable instead of a count that included retired mappings.

Initial delivery t520s3p1c stopped at L0. This left a lent runtime
because the killed process could not run its finally block. Verified
all 13 candidate images against both destinations, returned the batch
directory, then used the delivery rollback. Attempt d stopped before
queue admission on interrupted media. Retired the interrupted slots by
attempt ID. Attempt e passed units and the DOS regression before L1
publication self-check timed out. Restored and rolled back again.
Added batch ownership on package loans and supervisor recovery after
the isolated Job exits. An occupied destination and a foreign delivery
are rejected. Attempt f stopped in the L1 SAS/staging batch and
demonstrated automatic package return and verified rollback.

### Acceptance

t520s3p1g published to assets/release and O:/WINNT. Both destination
receipts passed. Large exited 0, 23/23 groups and 13 identical host
images. Four slots, single-slot tasks, topological scheduling, isolated
desktops. No changes to the runtime limits. Build 22 s, addons 8 s,
stage 3 s, publish 5 s and test inputs 21 s. The test command took
230 s including 229.433 s in the verifier. Preparation there was 802 ms.

| Layer | Active seconds | Slot seconds | Limit seconds |
| --- | ---: | ---: | ---: |
| L0 | 5.793 | 22.477 | 10 |
| L1 | 7.023 | 24.375 | 10 |
| L2 | 9.634 | 30.883 | 15 |
| L3 cold | 17.530 | 40.886 | 20 |
| L4 cold | 94.630 | 294.712 | 100 |
| L5 | 162.005 | 360.921 | 180 |

L0 selected 1473, ran 1455 and reused 18 proofs. The earlier selection
included mapping-only variants. L1 reused four unchanged infrastructure
proofs and executed SAS and staging. Both NTDOS early Windows installs
ran. The Windows 95, 98 and Me editor groups passed in 70.479,
77.602 and 151.977 s respectively.

### Boundaries

Only the stale missing-root regression was executed against 0.0.519.
No separate malformed or valid INI runtime matrix or file-open trace
is claimed. Production no longer reads this setting. Do not run the
unregistered historical private-drives, NLS and lfncmp95 scripts against
this release. Some still construct inert profiles or refer to retired
helpers. Automated review rejected their wholesale retirement because
of independent historical coverage. These scripts are outside Large.
No host drive substitutions were made. Interrupted forensic slots stay
in the configured temporary root, outside the repository.

### S4 P2 cleanup and synchronization

P1 reached main at 8192917a74. This was one validated delivery for the
coupled regression, implementation and graph changes. The delivery tool
removed 404 files (32,680,247 bytes). After consumers exited, removed
eight owned failure trees without file links, two mirror inventories
and five review/recovery files. No delivery, scratch or media leases
remain. One unregistered pre-fix investigation, failed-test-dPGRnI,
retains 108 directory entries for files, including 44 hard-link entries.
Automated review declined unlinking the 22 pairs. Keep this isolated
copy until authorized cleanup of the linked fixture. Reusable win3-proofs
and shared locks are outside this cleanup. P2 changes documentation only.
