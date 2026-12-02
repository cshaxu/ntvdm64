# SFTCON Win3.1 test candidate

## Request and boundary

On 2026-12-01 the owner requested implementing the previously researched
SFT driver and installing it with kernels without the SFT patches for Win3.1
testing. This expressly admits the independent driver writing the selected
SFT data field. It does not modify NTDOS/NTIO files or original guest source,
or promote a production release. Active T485 audit work and unrelated edits
remain separate and unchanged by this experiment.

Sources: [driver](../../../src/addon/sftcon-sys/sftcon.asm),
[contract](../../../src/addon/sftcon-sys/README.md),
[DOS probe](../../../test/integration/sftcon_probe.asm),
[preparation](../../../test/integration/prepare-sftcon.ps1), and
[runner](../../../test/integration/run-sftcon.ps1).

The source links above are repository-relative from this evidence directory;
the source provenance is independent project authorship, with ABI research
against the retained local NTDOS source. No external source was fetched.

## Findings and method

Case-insensitive source search finds only two named chain-field references:
guest `sf_chain` declaration and host `SFT_Chain` declaration. The other eleven
NTDOS fields have actual instruction accesses. Whole-entry writes exist:
`BlastSFT` in fcbio.asm fills all 33 bytes, and `GetFreeSftEntry`'s caller in
demfile.c zeroes a whole DOSSFT. Therefore static absence of named reads is
not an unconditional safety proof. The candidate only writes live local CON
entries with a zero chain, refreshes after successful handle opens, and
refuses to overwrite other nonzero values. Unexamined external offset readers
remain outside the tested compatibility claim.

Original `O:\W31` was copied to `O:\winnt\tests\SFT31`. Its two input hashes
were checked before/after preparation. The copied KRNL386 instructions at
CFEDh (40 bytes) and WIN386 at decimal 407661 (10 bytes) were restored from
the existing patch31 byte contracts. Reconstructing full retail KRNL386
first verifies its original hash; then only the existing byte at 3Dh is
retained as zero for host classification. No SFT-size bypass remains.

| Image | SHA-256 |
| --- | --- |
| SFTCON.SYS (462 bytes) | BD2A21D22E12294EE21990752347C18201DFEBC3FA771C29243E99D6B457AE4D |
| SFTCON source | 657CD3F789F79436A5A66CC891C099DCE893A0111E6D22158B9F62CBEDDC0951 |
| Test KRNL386.EXE | FB54222B4CBC04A929D395A5BE1278583E953F8517AED825D1619892F6918C3A |
| Test WIN386.EXE, retail exact | 6006860AE1003114583D70A1C6447247E1280A99633202912092A5F06A0C22A5 |
| Original installation KRNL386.EXE | 75E931AE000FB7C70CF686DA6F7D3FCB032FDC0E0A4E3187ED68179B85E2CD4A |
| Original installation WIN386.EXE | C67E667E25E91C65EFB5ACDDEC437DA8B586037DA7DE502228CA8FBD806CF3F8 |
| Tested ntvdm.exe, x86 CCPU40 | 89C49360ABA67EB2CF5E7BF72BADBB9B472B3A7A123C795206F012984BB24ACD |
| Tested run16.exe | 4862D5FCBC0CE417DFADA86D869EE3DE41B10DC4C9A451AB90D37C140E831628 |

## Observations

All guest cases used the existing published `O:\winnt` CCPU40 runtime,
private desktops, test-owned observers and bounded deadlines. Raw logs and
process PID/start/exit receipts are in `O:\winnt\logs\sftcon`.

| Test | Result |
| --- | --- |
| NASM build/preparation, background PID 18836 | Exit 0; exact identities verified |
| DOS SFTTEST, observer PID 32892 | PASS; three rounds of ten CON opens/close/reopen, extended open, NUL marking count unchanged, file write/read integrity, file-not-found AX/CF, zero conflicts; stage byte 6 |
| NODRIVER, observer PID 30484 | PASS negative control; rejected at absent-driver stage 1 |
| WINSTD, observer PID 25744 | PASS; W31C record, GetWinFlags=0015h, Progman HWND=1168h, DOSONLY=0, normal exit 0 |
| WIN386, observer PID 20076 | Initial 45-second timeout at the host COM1-unavailable dialog; no Win16 success marker; retained failure |
| WIN386 serial-dialog retry, observer PID 11680 | PASS; W31C record, GetWinFlags=0825h, Progman HWND=1168h, DOSONLY=0, normal exit 0 |

Earlier preparation PID 26468 did not produce output/artifacts after its
launching shell returned; no successful build is attributed to it. Preparation
was rerun while retaining/observing the child process. An initial enhanced-mode
runner attempt also rejected an already-existing INI staging filename before
launch; changing to a per-case staging file fixed that runner-only issue.
The driver bytes were unchanged throughout all successful and failed runtime cases.

The serial retry uses the existing observer's narrowly scoped ignore path,
not a guest serial-driver replacement. Standard/386 success is established by
an actual Win16 program observing Program Manager and GetWinFlags, plus normal
ExitWindows; a timeout, cleanup or mere splash screen is not counted as pass.
The temporary run= probe and AUTOEXEC invocation were restored after testing.

## Delivery and limits

Manual enhanced test: `O:\winnt\tests\SFT31\PATCH\WIN.CMD`.
Standard test: the same command with `/S`. Both PIF/config profiles use
DOSONLY=0 and load SFTCON.SYS. A missing COM1 may still produce the normal
host prompt during manual enhanced-mode startup.

This demonstrates both original SFT probe paths can start with the independent
driver on this exact package. It does not establish all Win3.x versions,
FCB-based opens, third-party SFT consumers, secondary VMs or long-running
application compatibility. No original installation was replaced, no mirror
was changed, no production host build was needed, and no production release
or active audit closure is claimed.

The scoped diff whitespace check and documentation relative-link check passed.
The repository-wide governance run (PID 17432) stopped at the unrelated,
concurrently present unindexed `docs/etc/evidence/t485-s24/p28.md`; it is not
reported as passing. No unrelated audit record was edited to bypass that gate.
