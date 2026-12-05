# T490 S18 automatic LFN deployment

## Scope and source identity

Owner admits S18 after S17 (main4f851d107): integrate the cooperating
COMPAT95.SYS, LFNCMP95.386 and LFNCMP95.DLL into the existing win95-setup
installation and removal flows. The owner subsequently requires the original
COMMAND.COM from assets/winnt.zip in the installation cabinets too.

The addon binaries are unchanged S17 products. COMMAND.COM is the unchanged
WINNT/SYSTEM32/COMMAND.COM member of the existing archive:50620 bytes,
SHA2561A06FD74CEAD8820DA111C42312A517AA239931F6BDC8C5FE8F586BC7E1A4ACE.
It is exposed as assets/release/COMMAND.COM for the explicit payload/package
workflow. The archive itself, mirror sources and all13 host images are unchanged.
No authored instruction patch or original guest rebuild occurred.

## Changes and ownership

APPLY/PACKAGE carry the whole trio; SETUP.CMD's shared installed-directory
routine prechecks and copies it, then WIN.CMD configures one active LFN VxD
entry. Reinstallation deduplicates through existing DRVCFG/INI. The tested
S17 order is retained: LFN precedes the other package VxDs. Both DOSONLY and
multitask choices leave LFN on. The host child PATH always starts with PATCH,
independently of FATADD, so the VDD loader can discover the DLL.

REMOVE removes driver configuration and named files while restoring the mouse
reference and preserving user files. Removal checks the tools/metadata it
actually needs; missing runtime driver members no longer prevent cleanup.
UNAPPLY removes the media payload while restoring original cabinet bytes.
No new installer entry, mapping configuration, Run16 option or data directory.

COMMAND exists in PRECOPY1.CAB in the qualified Chinese media. PREPARE-CABS
reuses the existing local replacement operation, changes that one member and
updates LAYOUT.INF to command.com=1,,50620, (old checksum cleared).
The existing two mouse replacements and layout replacement remain. Exactly
MINI1.CAB, WIN95_10.CAB, PRECOPY1.CAB and PRECOPY2.CAB change;25 other cabinets
retain their bytes. Only those4 originals receive adjacent .BAK files.

## Tests and actual results

Raw inputs/logs and attempted runs remain under build/t490-s18. The compact
[receipt](result.json) binds final files and assertions.

| Check | Result and evidence |
| --- | --- |
| Deployment | verify-lfn-deployment.ps1 on final packaged scripts passes missing-member refusal before mutation, install/reinstall, unique ordered registration, four launch profiles, PATH without FATADD, missing-DLL launch rejection, removal with all trio members missing, original/user preservation. |
| Setup handoff | Existing verify-setup-profile, verify-setup-workflow and verify-launch-init pass: default ScanDisk skip, invalid option/target rejection, actual CMD/PIF/INI completion, all trio hashes, WININIT and ordinary profile. Launcher is a stub: not guest installation evidence. |
| Media recovery | verify-setup-media on packaged scripts passes original-source preservation,4 backups/25 unchanged cabinets, corrupt backup/current rejection, byte-exact restore and unrelated-file preservation. |
| Cabinet contents | verify-setup-cabs extracts all three sets and compares every member; COMMAND equals the archive input, MOUSE/layout equal intended replacements, all others unchanged. Existing compressed streams and set links retained. |
| Actual Win95 | Existing stage2 runner uses actual SETUP --install, with no ExtraVxd/ExtraVdd injection or artificial parent PATH addition. Final ordinary trio passes7 file cases, guest936 oracle, relative paths, directory/alias/EOF checks, normal/forced child lifecycle and distinct C/D mapped contents. |
| Publication | CMD package creation and native tar archive; ZIP member identities verified against repository inputs. Only assets/release is published. No addon/tools write to O:/WINNT or assets/winnt.zip. |

The first deployment fixture used mixed slash input for CMD COPY, then a path
longer than the PIF field, then rejected a semantically equivalent trailing
PATH separator. These fixture errors were corrected without product workarounds;
failed logs remain. Final deployment runs passed.

The first actual Win95 attempt registered LFN after the other package VxDs and
never completed its witness. The single changed variable in the subsequent
run was restoring S17's first-entry order; all assertions then passed. We keep
that qualified order, but this comparison does not prove the complete internal
cause of the earlier stall. No driver algorithm was changed in this S.

The Win32 witness exits, not Windows itself. Observer deadline cleanup is
recorded separately and is not normal shutdown evidence. No Full was run:
this S changes setup tooling/tests, not the13 host components. Historical S9
complete installation evidence is retained, not claimed as a new installation
run for the COMMAND replacement. The present checks cover CAB bytes/catalog,
deployment/removal and actual installed-system LFN; restart-to-DOS remains queued.

## Delivery boundary

Mirror delta0 points/0 lines. Non-guest mirror totals remain1417 files,
878 byte-identical,1181 identical after evidenced #error exclusions,
236 different,1752 points/32666 lines. No mirror inventory mutation.
Original source1746/1746 and the73-member guest archive remain unchanged.
Governance, reviewed commit and push complete this tools-only S; no next S is
admitted automatically. User installation/media directories were not modified.

## S18 reopened: direct tools delivery

Owner correction: use tools/win95-setup directly, without a ZIP,
PACKAGE.CMD or installed-Windows REMOVE.CMD. This follow-up retires those
artifacts and the private WIN.CMD --remove branches. UNAPPLY.CMD remains
media recovery; original CAB replacement and LFN deployment are unchanged.
The execution rule and current usage documentation now match this boundary.

The final deployment fixture passed install/reinstall, all four profiles,
missing-member/launch refusal, original mouse and user-driver preservation.
Evidence: build/win95-setup-direct-delivery-check/result.json. This uses a
launcher stub, not new guest execution. Documentation governance and diff
checks passed. No host, addon binary, mirror or guest archive changes; no
compilation or Full is required for retiring these tools-only paths. Earlier
ZIP and removal results above remain historical, not current capabilities.