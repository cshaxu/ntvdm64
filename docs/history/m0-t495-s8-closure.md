# M0 T495 S8 closure: Win98 first-login console agent

COMPAT95 now registers original CONAGENT.EXE through the existing DOS version
table and selects7.00/7.10 from the original Windows startup notification.
[Evidence](../etc/evidence/t495-s8-conagent.md) records the IE4 wait, minimal
addon repair,32 addon unit groups,15 published DOS controls, Win95 desktop/
virtual-disk/exit regression, and Win98 first-login and fresh-worker desktops
with Start-menu interaction and normal Restart exit255. No Active Setup
entry or guest file was patched to obtain those desktops.

The earlier Defender quarantine launch blocker was restored in621c9fe3a;
this delivery does not alter host binaries or Defender settings. The sole
product-source change is COMPAT95 startup.asm; mirror delta0 points/0 lines.
Cached addon build, addon publication, targeted tests and documentation checks
satisfy the addon-only delivery override; commit/push complete this delivery.
No new host Full run is claimed. The owner installation and media remain
unchanged; win95-setup consumes the new SYS from assets/release.

This closes the scoped third-stage repair. T495 remains open for owner
acceptance or further explicitly admitted compatibility work. It does not
claim all Win98 editions, a fresh first-stage run in this batch, or hardware
reboot emulation. The earlier candidate VERSION.DLL dialog did not recur in
the two final runs; its independent cause remains unestablished.
