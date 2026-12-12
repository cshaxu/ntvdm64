# M0 T496 S5 closure

The owner closed S5 after P4 and authorized S6 under the
[shared Setup plan](../proposals/proposal-win95-setup-installation-001.md).
The [XMS and client-frame results](../etc/evidence/t496-s5-xms.md)
identify the tested packages, driver hashes and isolated inputs.

- e7988194c delivered native and fallback XMS handling, exhaustion,
  refusal, release and reuse tests at 15 and 48 MiB. Me passed the
  registry cache and XMS startup step, then reached an IOS prompt.
- ab8c620da corrected LFNCMP95 client ownership. Released 48 MiB
  Windows 95 and 98 copies reached desktops 00A8h and 0124h.
  Observation ended on timers. No clean shutdown claim.
- These addon releases used targeted tests. No Full rerun, host rebuild,
  XP mirror delta or change to installed guest files was required.

S6 owns the IOS and DOSMGR blockers and integrated V86MMGR check.
The diagnostic IOS exchange reached a layout rejection only. Neither a
Me desktop nor a completed Me installation has been demonstrated.
S2–S4 acceptance and T496 remain open.
