# T496 S1 P3 media recovery

Starting point 99f58576d. Changes are confined to the shared Setup scripts,
tests and documentation. No guest, host, addon image or mirror change.
Non-error mirror delta 0 points and 0 lines.

## Failure and repair

The old APPLY renamed the live cabinet before copying replacement bytes,
so interruption could leave an incomplete file. UNAPPLY required every
backup and every patched file even after an earlier restore had already
consumed a backup. The restore scratch directory could also block retry.

APPLY now prepares complete replacement files and both hash lists on the
media volume before publishing PATCH. Each original moves to its adjacent
backup and each staged file moves into place. An ordinary failure reuses
UNAPPLY. The two existing SHA-256 lists are the recovery authority.

UNAPPLY checks both lists as a pair, then checks all rows before moving
anything. It accepts a verified original without a backup, a verified
backup with a missing current file, or a verified backup with a recognized
current file. A pending replacement must match the new hash. Restoring a
backup consumes it in one move. Unrelated files and TEMP are left in place.
An interruption before PATCH publication can leave a CABWORK scratch
directory for inspection but has not started replacing media. The scripts
do not promise recovery from arbitrary disk damage or concurrent writers.

## Isolated evidence

Local receipts are under build/win9x-recovery-p3. Each media run checked
original CAB streams, applied the patch, rejected duplicate APPLY, simulated
both partial application and partial restoration from actual media bytes,
rejected changed staged files, backups and current files, restored the
source hashes and preserved a user sentinel. Removing the fixture sentinel
and its empty folder allowed a second APPLY. The changed cabinet hashes
were identical on both applications. These are reconstructed interruption
states rather than power-loss tests.

A separate live Win95 run held PRECOPY1.CAB open without delete sharing.
FileSystemWatcher recorded MINI1.CAB being renamed to its backup and moved
back. APPLY exited 4, all 45 original file hashes matched and no PATCH
remained (locked.json). The setup profile also rejected empty, duplicate,
unpaired and truncated recovery lists. The authored cabinet test retained
an existing owner .BAK and refused to prepare the patch.

| Media | Members checked | Changed cabinets | Original files including subdirectories | S2 copy |
| --- | ---: | ---: | ---: | --- |
| 95 | 1968 | 4 | 45 | O:/tmp/T496S1/W95 |
| 98 | 5584 | 5 | 834 | O:/tmp/T496S1/W98 |
| Me | 5807 | 3 | 54 | O:/tmp/T496S1/Wme |

The short-path copies retain their adjacent backups, including the original
Me BASE2.CAB. The patched file remains in use. All 933 source identities
were verified against unchanged files or backups, all twelve replacements
against CABNEW.TXT, and SETUP, WIN and UNAPPLY against the repo scripts.
The common SETUP.CMD SHA-256 is
B2046514F609687A216532E1110F791289F0C10CC7153FBC654F7A978163EF72.
See handoff.json and media95, media98 and mediame result.json locally.
Expanded inspection and failure fixtures were removed after verification.
Installation to the first restart is S2 and is not claimed here.

## Closure verification

Cached tools/build.cmd succeeded. The host release was staged and published
to assets/release and O:/WINNT/SYSTEM32. All 30 hashes matched after testing,
including 13 images at each location and four manifests. Setup scripts
remain under tools/win95-setup.

The unit checkpoint passed 878 runs across both CPU profiles. Full passed
27 distinct gates on the initial attempt. The guest-media observer timed
out, leaving eight additional gates unrun. A continuation ran just those
nine gates successfully. The union covers 36 distinct gates in 37 attempts.
Both runs used A9370029-5320-4E4F-87A8-225E0764A267 and identical runtime
manifests (SHA-256 D41571F0977204ECDEEF131B02A9FC7C6F6E6C1B0E70906258A27E1225381FBF).
All 13 images match the published release. Local records include
publication.json, units/checkpoint.json, full/timings.json and
resume/timings.json. This evidence covers the frozen S1 package only.
