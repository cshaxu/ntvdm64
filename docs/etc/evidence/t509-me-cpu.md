# T509 Windows Me CPU selection

T508 application timings used private packages under build/t502. Both
d508wME_386_0 and d508wME_386_1 show result=exited, exit=0x000000ff and
no LFNAPI.BIN. The four SPC486 observations produced valid API receipts.
Preserve the two historical failures. Do not recompute the timings.

A diagnostic build observed the original CCPU interrupt path in an isolated
copy. build/t509/a/386/trace.log shows vector 6 at 0028:C0280D8D, bytes
0F B1 11 (CMPXCHG [ECX], EDX), then a page fault followed by double fault
and INT 19h at the reset path. The same instruction was seen by two
additional diagnostic builds whose later exits were affected by the
diagnostic sampling. Do not use those exits to characterize production.
The VMM32.VXD SHA256 of the original and staged copy is
3D3ACA036C1C555120009C2D386DF2434649B41E2D4774253106D13135380BB2.
In the expanded W3 container the 32-byte window starting 12 bytes
before the opcode occurs once, in the VMM member at file offset 50781h.
The opcode is at 5078Dh. The SPC386 arm of c_main.c case B1 calls Int6.
c_xcptn.c check_for_shutdown resets on a further fault during double fault
handling. The final host translation to FF was not separately traced.

Owner disposition: retain CPU semantics. Schedule installed Me boot tests
only on SPC486. Select by VMM32 version, independent of directory name.
The performance scratch scripts under build are historical evidence only.
Use the [installed test procedure](../../../test/integration/lfncmp95/README.md).

Both installed API and JFT runners with --cpu-profile SPC386 and the Me
profile produced only excluded.json before guest staging. Direct selection
on W95C and W98C returned both profiles, WMEC returned SPC486 only.
The normal test-support runner discovered and passed 61 cases including
both W3 and W4 matrices and truncated input rejection. No production,
mirror, driver, installed guest, timing assertion or Full gate changes.
Reuse t508s1d for unchanged host and product integration coverage (44 gates,
1103 unit runs). The new test-support run covers the additional selector.
