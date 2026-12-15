# NTVDM selectable 486 CPU profile

The original T495 admission kept SPC386 as default while recovering the
selectable SPC486 extensions from pinned XP SP1 source. The owner superseded
that default on 2026-12-10: ordinary builds now select SPC486, while SPC386
remains an explicit control in a separate cache. CPU implementation ownership
and the earlier verification records are unchanged.

Use `tools\build.cmd x86` for the default SPC486 build and
`tools\build.cmd x86 spc386` for the SPC386 control. The explicit
`tools\build.cmd x86 spc486` entry remains supported. SPC486 adds its extension
macro to the existing SPC386 platform declarations; it does not remove the
base macro. Both delivery sizes must execute both CPU unit profiles through
the common checkpoint; [execution policy](../rules/EXECUTION.md) and
[contribution instructions](../../CONTRIBUTING.md#cpu-configurations) describe
the current contract. The following table records the original admission.

| Subtask | Exit criterion |
| --- | --- |
| S1 | Closed at build-only acceptance. [Restore and build receipt](../etc/evidence/t495-s1-spc486-build.md). |
| S2 | Closed after all 597 maintained unit executions passed. [Unit receipt](../etc/evidence/t495-s2-spc486-unit-verification.md). |
| S3 | Closed after dual publication and 36/36 existing Full integration gates. [Delivery](../etc/evidence/t495-s3-spc486-delivery.md). |
| S4 | Closed: restored-branch units and three confirmed repairs; 601/601 units and targeted published-package gates pass. [Receipt](../etc/evidence/t495-s4-spc486-units.md). |
| S5 | [Owner-scoped closure](../history/m0-t495-s5-closure.md), followed by [installed desktop verification](../history/m0-t495-s8-closure.md) and [T495 closure](../history/m0-t495-closure.md). Original objective follows. Use the owner-selected Chinese Windows 98 First Edition media at `O:/assets/mswindos/pwin98`. Complete Setup with the SPC486 worker on an isolated copy, including required restarts and a boot to the installed desktop. |
