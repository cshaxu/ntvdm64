# T485 S19 P8 - original WINOLDAP targeted test

## Scope and review

Promote the [admission experiment](g093.md) into one independently authored
Win16 probe and one integration runner. Original guest and host source are
unchanged. Extend the existing win16-probes fixture list and
Invoke-Win16ProbeBuild name list; no new build system or lifecycle framework.
Use existing physical-stage ownership, private-desktop observer and native
logon-environment helper. All project-owned additions use LF.

The runner defaults to PackageRoot/system32/WINOLDAP.MOD and rejects absence
or a hash other than the approved XP SP3 original. OriginalModule explicitly
selects an admission candidate and is recorded as an override, never silently
used as package media. No archive addition is performed. The independent
probe calls WinExec, waits with original GetModuleUsage/Yield, and writes its
return/module-usage report. The runner verifies native output and normal
Run16 exit, bounds runtime to40 seconds and observer wait to45 seconds, and
cleans only its owned stage. The command uses the controlled host PATH rather
than hardcoding a Windows installation directory.

## Invocation and observations

Prerequisites: cached x64 console-startup-observer and logon-environment
fixtures. Run test/integration/verify-win16-native-launch.ps1 with PackageRoot,
Observer and a fresh BuildRoot. It builds only the independent NE witness
through the existing CMD fixture entrypoint. For this pre-admission test,
OriginalModule explicitly names the extracted, unmodified SP3 module; the
formal package still lacks it.

[Receipt](g093-test-delivery.json): cached full build succeeded, runtime8 was
published to assets/release and O:/WINNT/SYSTEM32 with26 matching identities;
71 archive/declared host identities passed. All13 host InputSha256 values
match runtime7, and winnt.zip is unchanged. Publication-specific binary
identity changes do not imply a host algorithm change.

The final checked-in test observed WinExec5950, final module usage0, exact
WOA-NATIVE output and Run16 exit0. Default invocation without an override
rejected the missing formal module before probe compilation or guest launch.
Both outcomes are expected. Evidence is in build/t485-s19/p8/native-launch
and missing-media. This passes candidate execution and the missing-input
contract, not formal media completeness. Native exit-code forwarding and
long-running/reentrant wait behavior are not asserted by this finite case.

No Full rerun is required for this P; P6 runtime6 Full25/25 is retained as
its earlier checkpoint. S19 closure still requires final-package Full.
G093 archive admission and G079 provenance disposition remain pending;
overall157/159 and S19 20/22 do not change. Non-guest mirror deltas are zero.
