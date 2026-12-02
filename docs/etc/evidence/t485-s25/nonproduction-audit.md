# T485 S25 non-production XP contract audit

The owner reopened S25 after P25. The frozen DIR order covers 1,902 tracked
inputs at `e88c90e96`: 1,565 test files, 288 tool files, 48 add-on files and
one CI workflow. The [inventory](nonproduction-inputs.csv) is the status
authority. A source-reviewed row records its entry, dependency and contract;
runtime or retirement evidence is recorded separately. It does not inherit
general Full coverage simply because it is near an active test.

## P26 confirmed defects

- `Verify-CommandExitStatus.ps1` treats observer timeout as failed delivery,
  reports the deadline and scripted-input state, and compares exit codes only
  after `result=exited`. Replay of the P25 `Window-17/missing` report returned
  the 20-second timeout and failed input, rather than decimal `1397769044`.
  That earlier interaction's underlying input failure remains unattributed.
- The same gate selects the COMMAND banner from the selected package's
  `COMMAND.COM` SHA-256 and the existing XP media manifest. The exact retained
  legacy comparison image has a separate known identity. Unknown binaries
  are rejected early. The actual isolated XP `empty` case passed with no XP
  switch. The report classifier replay and package identity checks passed.
  Both Console and Window subsequently passed their 17 cases with automatic
  media selection.
- `win95_start_menu_template_test.ps1` depended on the retired menu producer.
  Current Win95 Launch preserves both original prompt PIFs. The launch profile
  and install/uninstall roundtrip now assert their byte preservation. Tests use
  the actual released PIF/INI tools and the actual APPLY/UNAPPLY scripts.
- `verify-win101-product-regression.ps1` was an uncalled wrapper around the
  common Full suite. It selected historical run directories and a developer's
  private Node path, and had no Win1.01-specific assertions. The current Full
  runner remains the common entry, while Win1.01 keeps its dedicated setup and
  guest mouse checks.
- [Old DEM and COMMAND fixtures](nonprod-dem-command-fixtures.md) lists all
  25 removals, current comparison evidence and remaining semantic gaps. The
  active DEM fixture tests the XP dispatch table from the actual `demdisp.obj`
  and passed 119 assertions. Its fixture-only link uses the required OLE API.
- [Add-on and workflow review](nonprod-addon-workflow.md) records all 49 files,
  current consumers and targeted released-binary checks. CI now fetches the
  parent needed by its whitespace check; local shallow clones verified the
  failure at depth one and the fix at depth two.

## Installer verification

Win1.01 and Win2.03 ran the current setup fixture through APPLY, orchestration,
UNAPPLY and backup-conflict refusal. Win3.0 and Win3.1 ran their media-roundtrip
tests against copies of approved original media, including repeated apply and
exact restoration. Win95 used originals isolated from the installed recovery
copies, passed APPLY and UNAPPLY, and preserved both PIFs and the kernel backup.
Its separate malformed-input rollback and prepared-copy uninstall tests passed.
These are installer and profile checks, not fresh graphical setup sessions.

## P26 delivery evidence

[P26 results](p26-result.json) bind the rerun COMMAND gates and original-object
DEM fixture to the published P25 runtime. The 26 deployed/repository hashes
still match and the other 31 Full gates retain their unchanged P25 evidence.
P26 changes test, tool and documentation inputs only. The inventoried 307
rows include leads awaiting disposition as well as verified results; 1,595
remain to be reviewed. The S25 non-production closure is still open.

## Next audit decisions

Continue recording actual entry points and dependencies in DIR order. Historical
output names alone do not establish a stale input. In particular, keep the
SFTCON and Win95 logo behaviors covered while replacing any tests that depend
on outdated installation preparation. The production CMD build and the current
Full runner have different dependencies; Full still invokes PowerShell,
Python and Node. Record their real consumers and current evidence before
deciding whether to migrate or retire each one.
