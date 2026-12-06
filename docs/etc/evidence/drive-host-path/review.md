# Unified host path representation repair

Owner transfers this completed repair to the main T491 executor for joint
publication and commit. Preserve package-scoped evidence; earlier T491 Full
results are not automatically acceptance of the new worker.

## Cause and implementation

The resolver already distinguishes guest and host paths and maps once. Its
configured roots previously retained only NT device names and returned
GLOBALROOT spelling to every host consumer. CreateFile and the authored native
child accepted that spelling, while CMD rejected it as a working directory.

The mapping owner now obtains a normalized DOS host path from the validated
root handle and removes its extended DOS/UNC prefix. All filesystem and launch
consumers receive this same ordinary host representation. QueryDosDevice alone
retains the NT target obtained from the same handle, as required by that API.
The immutable map owns both representations; cloned VM contexts share them.
There is no consumer fix, executable-name special case, second mapping parser,
host drive-map mutation or guest-path fallback. Original mirrors are unchanged.

Actual network UNC paths remain UNC; this change does not make CMD support UNC
working directories. Command-line arguments remain untouched and do not acquire
a guest drive namespace. Long-path consumer acceptance is not established by
these bounded tests.

## Verification so far

[Native results](native-results.json) use only build/drive-host-path/case.
The same launch fixture built against the original resolver passes the direct
native-child cwd identity check but fails that check when launched through real
CMD. The repaired resolver passes both and a host directory containing spaces.
Direct mapped image, mapped PATH, missing image and rejected context checks pass.
The existing guest-paths suite passes, including SUBST, per-VM cwd isolation,
query-device targets, temporary files, filesystem identity and raw-access denial.
No test uses the owner's installed O:/drivec or writes to the real host C volume.

Cached product build and independent staging pass. The [product receipt](product-results.json)
identifies package D5D36B27-D90B-45A2-9ED4-59657AE6EC8B. Real DOS execution
launches the mapped native image, observes its cwd marker and return42, writes
DOS-MAP-OK, and exits with the expected guest code. This does not yet cover
the original Win95 DOS window reproduction. The completed main integration below supersedes the earlier publication wait. No old package result is new-code acceptance.

## Main takeover

Package D5D36B27-D90B-45A2-9ED4-59657AE6EC8B is now dual-published;
all26 hashes match (build/t491-main-integration/publication-joint.json).
Post-publication real DOS NativeLaunchCheck passes in
build/private-drives/dos-7b4e3b7eeffe47b082cac719fa81b556.
Combined Full36 acceptance is complete; the [joint receipt](../t491-s1/main-integration-result.json) separates26 final-package gates and10 retained unchanged-contract gates. Merge commit/push completes this delivery.
