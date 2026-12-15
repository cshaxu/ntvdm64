# T498 S2 — Windows 9x pre-change controls

Branch codex/win9x-drivers at 819ec713f4, host release
43055BE0-A90F-4042-AFBE-1B0967EC81D2. Use the physical checkout path
O:/.codex/worktrees/win9x-drivers/ntvdm64. Using the C: alias as the
working directory failed the fixture's same-root guard before test setup.
All build products use this checkout's ignored build. No product edits.

## Build and binary checks

- Copied the local OpenWatcom tools and pinned Unicorn 2.1.4 wheel to the
  worktree cache. Run node test/addon/verify-units.mjs --output-root
  build/t498-baselineN for fresh N. Cold and cached runs passed 33 groups
  each (139571 and 74535 ms). With the added malformed-size dispatch check
  33 passed again, preparation 2 ms, build 39790 ms, execution 40834 ms.
- Run node test/addon/win95-drv/verify-baseline.mjs after the build.
  The immutable reference is assets/release/addon-manifest.json and
  assets/release at 819ec713f4. All ten release hashes and listed source
  hashes matched. SYS and 386 were identical (7/7). Each DLL differed by
  six bytes only, within two 32-bit timestamps. The test maps PE32 debug
  directory RVA to a file offset and checks the stamp against COFF before
  comparing copies in memory. All ten one-byte mutations were rejected.
  Raw hashes remain authoritative for deployment. Retire this old-name
  comparator at S10 after recording the successor comparison.

| Image | Bytes | COFF and debug stamp offsets | Local SHA-256 if different |
| --- | ---: | --- | --- |
| COMPAT95.SYS | 13193 | n/a | identical |
| RMMCMP95.386 | 4734 | n/a | identical |
| IOSCMP95.386 | 5000 | n/a | identical |
| PDBCMP95.386 | 9544 | n/a | identical |
| FATCMP95.SYS | 1956 | n/a | identical |
| FATCMP95.DLL | 137216 | 264, 124548 | 803BB94A98AD41C6D676BD8E55FD728B7EC8D271A4D79F5DE36EB8E3942495AB |
| LFNCMP95.386 | 10768 | n/a | identical |
| LFNCMP95.DLL | 95744 | 280, 83012 | 0D515D79E293898F5A05958609A5CFEC95DAC8A9F1D0FD9DA8ACFE645C6F3DEF |
| TMRCMP98.386 | 4928 | n/a | identical |
| TMRCMP98.DLL | 82432 | 264, 70548 | 13CB1970E990E079A6AFB79DC1BF369B95A9339C79D6307F74982C9EAE40AF4E |

## Decision baselines

With MSVC 14.43.34808 and SDK 10.0.22621.0 includes, apply
`clang --target=i686-pc-windows-msvc -fsyntax-only -Xclang -analyze -Xclang -analyzer-checker=debug.DumpCFG`
(Clang 22.1.8) separately to each production DLL C file. Start at ENTRY,
follow reachable B-number successors, include EXIT and count edges with
multiplicity. M = E − N + 2. No linked-code or latency inference.
The totals of M − 1 across 16 FAT, 28 LFN and 3 timer routines are 180,
357 and 13 respectively. TmrInit and TmrRead each score 6. Keep them small.

| Function | Nodes | Edges | M |
| --- | ---: | ---: | ---: |
| namespace_request | 112 | 169 | 59 |
| open_request | 61 | 96 | 37 |
| path_request | 50 | 77 | 29 |
| classic_path | 44 | 68 | 26 |
| FatDispatch | 93 | 137 | 46 |
| scan | 47 | 69 | 24 |
| write_sector | 35 | 56 | 23 |
| jft_resize | 200 | 233 | 35 |
| ios_prepare | 125 | 158 | 35 |
| exec_pm | 395 | 484 | 91 |

For the last three rows, use production NASM listings from
build/.ninja/addon/{compat95,lfncmp95}. Count emitted instruction rows
from the named label to jft_find_block, end of ios-init or needs_lfn
respectively. Split at direct jumps, include fallthrough for conditional
jumps and loops, model calls as returning, returns and external tail jumps
as one local exit. Linear subdivision does not change M. exec_pm has 90
reachable conditional branches, excludes the skipped predecessor stub and
test-only gates. Tail boundaries include write_source_pages, media_query,
direct21.forward and the saved predecessor. The direct21 jumps into
exec_pm.acquire require joint tests. This is local control flow only.
COMPAT95 resident_end is 0x2ED0 (11984 bytes), leaving 1209 bytes for init.

## ABI controls

- The x86 lfncmp95-contract fixture now asserts 1156 bytes, path at 24,
  second_path at 548, result at 1112 and the 44-byte space record. A
  truncated request and a wrong version must return carry and AX/error 87.
  Existing stale search checks require ERROR_INVALID_HANDLE. Run the
  fixture under build/.ninja/addon-lfncmp95-x86 with a fresh absolute
  directory and the absolute release LFNCMP95.DLL. Both embedded and
  actual DLL paths passed. lfncmp95-load-failure.exe with that DLL
  rejected all 32 missing-interface loads and left no module loaded.
- test/integration/win95-driver-witness.inc requests IDs 7FE1h, 7FE2h
  and 7FE3h in order and writes three 20-byte records. Also preserve
  rmmcompat-witness.inc, observation/pdbcmp95_dos_probe.asm and
  observation/pdbcmp95_tasks.inc. Unit passes alone do not prove that
  one merged image can provide all three diagnostic interfaces.

## Guest checks

Extract the verified assets/winnt.zip (619E5CE541EF8EB06AA4FAF05FDD4CA5C8C273C3A22BCEE108440C776C6C234D)
under build/t498-runtime, copy release product-system32-manifest.json
and its hash-checked members to their relative paths under WINNT.
Run tools/build/bootstrap.cmd, tools/build-fixtures.cmd x64 observation-tools
and tools/build-addon.cmd compat95-jft-tests. The existing terminal observer
build warned C4701/C4703 at console_terminal_observer.c line 872.

`node test/integration/lfncmp95/verify-jft-migration.mjs --package-root build/t498-runtime/WINNT --driver build/.ninja/addon/compat95/compat95.sys --output-root build/t498-jft1`
passed phase 4 with zero failures, 25 opens and closes, old owner zero,
embedded table restored and runtime removed. Probe SHA-256
C30D295945531C71004835F17CE7862035272AC6C4819F4AF7F0C4F429AA5BDA.

Run `node test/integration/lfncmp95/verify-win9x-api.mjs --installed-root O:/PROFILE --package-root build/t498-runtime/WINNT --lfn-addon-root assets/release --compat-driver assets/release/compat95.sys --output-root build/t498-api-PROFILE`
with a fresh output per trial. The source profiles used the WINDOWS directory on guest drive C.
W95C and W98C had different COMPAT95.SYS copies. The runner overwrote
only its disposable copies with release COMPAT95 and the LFN pair.
All other seven driver inputs matched the manifest before testing.
The witness hashes and stage cleanup were checked separately from exit codes.

| Profile | Kernel32 version | Result |
| --- | --- | --- |
| W98C | 4.10.1998 | Passed. Receipt 0BD77FC0F70BACD280B613F0CBB04960CCFF81AF8F429D38972C609BB7A5DEE8 |
| WMEC | 4.90.3000 | Passed. Receipt 5A1619836B061A718FDEBA67DDC8902D86DD8EDCE446CC045155585ACBC184F8 |
| 98 SE | unavailable | No distinct installed profile in the approved inputs. O:/assets/pwin98 SETUP.EXE also reports 4.10.1998. |
| W95C | 4.00.950 | First trial timed out at 180 s with no receipt. Fresh copy passed with display prompts dismissed. Receipt 802B1415BEE59E2273E395060458DBD00C729CCB8F1A55B8EDDD15A2FD25CFF8 |

The LFN API witness built by the runner completed with zero stage and
error fields, exact Unicode directory and file bytes, deleted file absent,
and capacity checked where supported. Request and successful dispatch
counter deltas were 16/13 for 95 and 21/18 each for 98 and Me. These are
dispatch counters, not test case pass fractions. Source SYSTEM.DAT,
USER.DAT, SYSTEM.INI and WIN.INI hashes matched on all four trials.
Stages n7D0, nF72, n7D4 and nC6F under O:/tmp were retired.

For W95C the second trial used window-surface-snapshot on the isolated
ntcon and NTVDMConsoleTest desktop. At 55 seconds the display mismatch
warning was visible. Confirmed an identical frame before Enter using
test/integration/observation/window_run_notepad.c. Confirmed Display
Properties (640x480, 256 colors) before cancelling with the same test
fixture compiled for Escape instead of Return. Frame SHA-256 values
E4FFE500B291C46283AB10E5A64DA69CFCC974E9F96CF2125012F86E521B6225
and EE231CEB68C341278811DC70CDD91E417A3F2773DF47D2F08C74C78AAD5BCAA1.
Only the second run had visual evidence. No source installation changes.
The prior [Me investigation](t496-s11-p6.md) used the same prompt workflow.

The approved installed-source table lists W98C. The prior Me investigation
covers 95/98/Me. A docs search for 98 SE, 98SE, 4.10.2222 and 98 Second
Edition identified no earlier SE run. Do not credit 98 as SE. These tests
prove file operations and DOS migration only. Setup, normal shutdown and
a merged core remain outside these results.
