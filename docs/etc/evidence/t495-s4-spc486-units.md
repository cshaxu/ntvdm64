# T495 S4 SPC486 unit coverage and repairs

## P1: CR0.WP translation lifetime

The same real-CCPU regression failed before the production repair with exit 9
(`Supervisor write translation did not follow MOV CR0.WP`) and passed after it.
It warms a supervisor write translation while WP is clear, sets WP through
the original MOV_CR provider, verifies that writes to the user read-only page
are rejected before and after a read, then clears WP and verifies writes again.
The linked map identifies mov.obj and c_tlb.obj. SPC386 masks out WP and does
not use this additional permission dimension.

The repair calls the existing flush_tlb only when WP changes in SPC486.
It changes one production file, mov.c, by one non-error mirror point and five
added lines, including the conditional and restored original #line 127.
Original guest sources and the guest archive are unchanged.

Cached x64 and x86 SPC486 builds passed. Package
31145A46-A2C3-41DB-9A65-2FDDAD1B85B3 was published to assets/release and
O:/WINNT/SYSTEM32; all 26 installed image hashes and both manifests matched.
Worker input SHA256 is CC96F6756BCC6D85558DFA3E9B8B5BAC98FD4C2A374548AEC78DBEB6A6B12B8C.
All 598 maintained unit executions passed (121.654 seconds wall time;
setup 1.107, aggregate cached build 100.652, aggregate execution 59.715 seconds;
parallel aggregate phases need not sum to wall time). The targeted integration
gates DOS4GW/NESticle and Win95 desktop/audio passed on that same package.
The latter includes windowed DOS/full-screen round trips and uses O:/drivec/WINDOWS.
The complete targeted runner took 339.116 seconds. This was not an unfiltered Full.

The new instruction fixture exercises 15 instruction cases plus reset, CR0,
BIOS C9, accessed descriptors and WP transitions. The existing TLB fixture
also covers WP checks and targeted INVLPG with an unaffected neighbor.
This is an initial coverage batch, not S4 closure.

The current pinned-XP census reports no unresolved exclusion masks. Non-guest
population remains 1418. Before/after P1: byte-identical 886/885;
identical after exclusions 1180/1179; differing 238/239;
non-error points 1763/1764; changed lines 32672/32677.
The before values use the measured current population with only P1's mov.c
change removed; they are not copied from an older technical-status aggregate.
Original guest files remain 1746/1746 identical.

## Follow-up admitted by the owner

Compare existing repairs against the restored SPC486 paths. Verify the XADD
same-register writeback candidate with actual CCPU execution and the NPX
interrupt candidate with the current source body and controlled provider
boundaries. A failure must precede each production fix. Deliver any confirmed
repairs by the targeted five steps, then finish additional SPC486 unit coverage.
Windows 98 Setup remains S5.
