# T519 S1 P2 — local test storage

The owner restricts project build, test, temporary and evidence output to
the checkout build tree and O:/tmp/n64. During T519 affected NTVDM instances
may be stopped. The cleanup did not require terminating a personal instance.
Disk letters inside a guest image are guest paths. The normal OS and
registered developer tools stay in place.

## Audited migration

On 2026-12-26 the review matched project paths, the old S10 source index,
individual contents and file IDs. The active tool paths, process users and
four uninstall views were checked. All 246 installation entries referred
elsewhere. Preserve installed CMake 4.4.1, CTest and WinGet-managed compilers.
A first scan had ambiguous formatted counts. Automatic review blocked direct
deletion. Explicit counts resolved the ambiguity and the two old project
tool copies were subsequently archived and verified before removal.

| Former project assets on the system drive | Files | Logical bytes | Disposition |
| --- | ---: | ---: | --- |
| S9 and S10 evidence | 149841 | 15932694368 | Archived by content with paths and metadata |
| 60 private temporary disks and staging paths | 1382 | 320802204 | Same archive, including files absent from the S10 index |
| Installed 95, 98 and Me inputs | 7648 | 881186213 | Migrated to build/fixtures/vdmboot, full readback |
| Local CMake 4.4.0 and GCC 16.1.0 copies | 20571 | 1101835303 | Archived separately |
| VDM shadow files and SCS configurations | 1794 | 496886 | 1765 exact SYSTEM.INI copies, 14 normalized setup pairs and one exact configuration |
| Total | 181236 | 18237014974 | Rescanned after removal |

The final scan found no former project application directory, zero matching
user temporary roots and zero VDM/SCS or project temporary matches in the
two inspected temp locations. The scope excludes unrelated software, users
and system logs. This observation is point in time. It is not a global
interceptor for filesystem writes by interactive applications.

O: free space briefly fell below 275 GiB during migration, including a
274.61 GiB sample. Recovery released 10,200 duplicate files in 12 closed
S10 staging subtrees after observing all their contents in the verified
archive. Synchronized originals and the active receipt set were retained.
NTFS compression was applied to the local build cache and closed scratch
trees without clearing configurations. Final readback recorded 277.75 GiB.

## Private local receipts

The following archives are local under build/fixtures/archive. Never check
in media, hives, product keys, temporary configurations or binary evidence.
For evidence.zip and tools.zip, manifest.json records the source alias,
relative path, size, modified time, attributes, source identity and SHA256.
A size of -1 denotes a directory. Read objects/<SHA256> to obtain a file's
bytes. Restore only inside an owned output below build/current. Historical
source paths are labels. All unique payloads and manifests were read again
after cleanup. The evidence archive also indexes all 43,282 S10 build files,
including the retained ones. No additional unique content was needed for
those files. Interrupted disks remain diagnostic only.

| ZIP | Bytes | SHA256 |
| --- | ---: | --- |
| evidence.zip | 748547425 | adddbcf151cad6b9506482025bed743217e8fcbf9923f6415be40f4c6c5d4d22 |
| config-temps.zip | 473572 | 4804c819b114f65216106011e45ec2679e665f468090baf052532a0661840449 |
| inventories.zip | 1622044 | 97371898e237f57cee2023c63e42ab2659fc63d51f0606a9a315ff876e9b1e61 |
| tools.zip | 326022450 | 8c3d555614548546f221dde6eb5f6e10eaaa695d229e127d7f3c6c1c8b711729 |

The six installed VDMBOOT gates now select one input root. Each target was
checked file by file against the S9 installation inputs or the original 9x
inventory. For 9x the readback also checked DOS attributes and timestamps.
IO.SYS, MSDOS.SYS, COMMAND.COM, WIN.COM and SYSTEM.INI were present in all
profiles. Additional checks covered END.COM on 3.x and the shell, both hives
and LOGOS.SYS on 9x. Preserve the external read-only installation sources.
Digest below is SHA256 over UTF-8 Python json.dumps of sorted pairs of
version-prefixed slash paths and lowercase file SHA256, ensure_ascii=False.

| Directory | Files | Inventory digest |
| --- | ---: | --- |
| 30 | 120 | cffcfe34c6baaaac78a4c128779d96fdc53c7e637c2aa1ef568a7b1f690077fb |
| 31 | 218 | df6e10b2db238cbbd73b1577963b9d9056d4e3cf5fddc58382d94c68d62e544c |
| 32 | 262 | 63742f63c528963ba9c3a1fd571b13bbc7c3576df987a7b1a5e54c8ba3f1b205 |
| 95 | 1104 | 06756c072c334334fc3e86d6b849797bf04ee9b9de0036dae17cb3a30ba102d1 |
| 98 | 2620 | d2293e09ef938c0ef8f93816cc9302472df956595ec304fcc367ad89478eb61f |
| me | 3924 | 71930a8356cd600a119c9b0a68fde1e262971fd145fda513665290adf83c6995 |

## Verification and exclusions

- node --test test/support/*.test.mjs passed 78/78, including the new
  environment tests, case-insensitive read-only input protection and
  existing layer/plan/cleanup cases.
- node test/integration/tools/build/Test-BuildHygiene.mjs --cleanup-only
  passed 33 assertions. CMake path checks accepted the local Ninja graph
  and rejected a fixture destination and a foreign graph.
- node test/integration/observation/verify-owned-guest-cleanup.mjs
  --output-root build/current/t519s1/guest-cleanup passed 9 groups.
  The new negative previously saw exit 0 instead of 2. Real system-drive
  LocalDirectoryControl remains disabled, with no mapped-path equivalence
  claimed. Normal mapped tests keep the original disk and owner checks.
- A first invocation without the required output argument exited before
  testing. Link tests required a context supporting the filesystem operations.
  These invocations are excluded from the passing results.
- Unsynchronized setup disks stay under the owned run evidence path. The
  required synchronized restart code remains 35. Fresh setup, installed
  guest execution and a new Full receipt are outside this audit. The
  [previous matrix](t518-s12.md) qualifies the original test inputs only.
