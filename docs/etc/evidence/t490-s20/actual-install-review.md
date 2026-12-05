# S20 actual installed Win95 return/re-entry matrix

## Question and inputs

The owner requested testing the actual installation at
O:/drived/windows/patch/win.cmd. Four runs invoked that unchanged entrypoint,
with separate package identities derived from published S19 package
72AE6E7F-EE5C-409A-A2CD-5CF842ADDDC5. Its existing mappings were preserved:
C maps to O:/drivec and D to O:/drived. ROOT.DOS and driver paths retain the
installation's existing O:/drived/WINDOWS form. No registry relocation or
substitution of the S19 test installation was performed.

## Actual results

| DOSONLY | NTVDM64.386 | Shutdown third option and commands | Execute WIN from returned prompt |
| --- | --- | --- | --- |
| 1 | on | Passed | Fresh desktop and Welcome appeared |
| 1 | off | Passed | Fresh desktop and Welcome appeared |
| 0 | on | Passed | Launcher exited255; no fresh desktop |
| 0 | off | Passed | Launcher exited255; no fresh desktop |

All rows used the real Explorer shutdown dialog's third option. Localized
Exit-to-DOS PIF exists at967 bytes. DOS prompt, VER and unique ECHO output were
observed, not inferred from a disappeared window. DOSONLY1 VER reported guest
DOS5.00.500; DOSONLY0 VER used host command routing and reported Windows10.
This difference is preserved rather than describing both as guest-only
execution. All returned prompts were displayed in Console.

After successful re-entry in both DOSONLY1 rows, normal shutdown was separately
selected. Both displayed the original safe-to-turn-off-computer screen while
their worker remained alive. Scoped test cleanup followed; no natural process
exit or exit0 is claimed for these controls. DOSONLY0 re-entry failures are
observed exits255, not observer timeout termination. Their cause is unproved;
driver-toggle independence alone does not establish a routing root cause.

Startup COM1/COM2/COM4 unavailability dialogs were ignored under the owner's
existing authorization. DOSONLY1/driver-off also displayed an Internat illegal
operation dialog before shutdown; this was preserved and dismissed, not claimed
fixed. The later return/re-entry still passed. Thus the matrix does not assert
four completely error-free Windows startups.

## Evidence, preservation and next work

[Receipt](actual-install-result.json) includes exact installed binary identities,
per-row launcher arguments, command output, configuration identity and cleanup.
Raw screenshots/logs are under build/t490-s20/actual-install. Successful re-entry
screens are dos1-mt0/10.before.ppm and dos1-mt1/11.before.ppm; safe-shutdown
controls are their14.before.ppm and15.before.ppm respectively. Failed re-entry
console/exit records are dos0-mt0/observer.txt and dos0-mt1/observer.txt with
their adjacent console snapshots. No failed capture's old preview is evidence.

SYSTEM.INI and generated CONFIG.NT/AUTOEXEC.NT/WIN.PIF were backed up, compared
against each run's final copy to reject concurrent edits, then restored to
their original hashes. Registry/other normal guest-generated changes were not
blindly rolled back. No original guest binary, authored addon, host source or
published product changed. All four owned package stages/process scopes were
cleaned. No Full rerun is needed for this evidence-only check.

Historical P1 next work was to investigate actual WIN resolution, host launch/re-entry
and exit255 in DOSONLY0 before proposing the smallest repair. A successful
return to DOS must not be substituted for successful Windows re-entry.


Subsequent [S20 closure](closure.md) supersedes that next-work statement; original failures remain recorded.
