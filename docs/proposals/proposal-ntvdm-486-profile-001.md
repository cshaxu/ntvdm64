# NTVDM selectable 486 CPU profile

The owner admitted T495 with the existing CCPU worker as the owner of both profiles.
Keep the existing SPC386 build by default and enable the original SPC486
extensions only when selected. Use the pinned XP SP1 source for the existing
excluded branches. The 486 build uses a separate tree and can be explicitly
selected for publication. The normal build command selects SPC386.

Build the regular x86 profile with `tools\build.cmd x86` or the 486 profile
with `tools\build.cmd x86 spc486`. The latter selects the cached CMake
preset `msvc-x86-spc486-release-ccache`. It adds `SPC486` to the existing
`SPC386` worker compile profiles, which also select shared PC platform
behavior. The default presets set `SPC486=OFF`.

| Subtask | Exit criterion |
| --- | --- |
| S1 | Closed at build-only acceptance. [Restore and build receipt](../etc/evidence/t495-s1-spc486-build.md). |
| S2 | Closed after all 597 maintained unit executions passed. [Unit receipt](../etc/evidence/t495-s2-spc486-unit-verification.md). |
| S3 | Closed after dual publication and 36/36 existing Full integration gates. [Delivery](../etc/evidence/t495-s3-spc486-delivery.md). |
| S4 | Closed: restored-branch units and three confirmed repairs; 601/601 units and targeted published-package gates pass. [Receipt](../etc/evidence/t495-s4-spc486-units.md). |
| S5 | Admitted. Use the owner-selected Chinese Windows 98 First Edition media at `O:/assets/mswindos/pwin98`. Complete Setup with the SPC486 worker on an isolated copy, including required restarts and a boot to the installed desktop. |
