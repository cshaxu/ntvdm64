# M0 T496 S8 closure

The owner accepted the disk-space and file-position fixes and admitted
[S9 P1](../proposals/proposal-win95-setup-installation-001.md). This closes
the addon scope only. No host, original guest or mirror changes.

- [P1](../etc/evidence/t496-s8-p1.md), 87d3f532e, implemented extended free
  space reporting through LFNCMP95. Me reached PostRunOnce. Four registration
  failures remained at that checkpoint.
- [P2](../etc/evidence/t496-s8-p2.md), 8be3a68a0, preserved the DOS file
  position across PDBCMP95 paging reads. The released addon passed position
  and error-path checks. Windows 95 and 98 reached Explorer. All three
  systems passed the five-file control. Me returned S_OK from the four
  individual registration calls. This does not establish full Setup acceptance.

S9 starts with mouse routing, then display discovery. The hardware reset,
unsupported disk query, unattended registration, localization, DOS window
and fresh installation checks remain in the subsequent sequence.
