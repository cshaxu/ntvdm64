# Historical LFNCMP95 Win95 witness

> **Retired launch instructions.** Do not run the private-drive commands below.
> Their DOS payloads use fixed drive letters that can now resolve to real host
> files. T520 removed the private host mapping contract. The examples describe
> historical evidence only. Use the [current test entry points](../../README.md)
> for NTDOS on L1 and VDMBOOT guest disks on L4 and L5.

## JFT lifecycle and DOS migration

Build `tools/build-fixtures.cmd x86 win95-jft` and
`tools/build-addon.cmd compat95-jft-tests`. The lifecycle witness uses public
Win32 file/process APIs only; no diagnostic VxD IOCTL is required. Eighty child
processes each open and write28 files, close14, then leave the remainder to
normal or forced process exit. The parent records every child result, and the
host runner checks the resulting file bytes independently.

For installed API and JFT tests, pass the package's actual `--cpu-profile spc386`
or `--cpu-profile spc486`. Me requires an explicit profile. Matrix runners use
`win9xCpuProfiles` in [win9x-cpu.mjs](../setup/win9x-cpu.mjs) on the installed
VMM32.VXD before scheduling. Windows 95 and 98 allow both profiles. Me uses
SPC486 only because its VMM executes CMPXCHG at startup. A direct Me/SPC386
request emits EXCLUDED and writes only `excluded.json` before staging.
Count it separately from passes and failures. Never time it or substitute
a different CPU. DOS-only version and media checks remain independent.

`verify-jft-lifecycle.mjs` takes `--installed-root`, `--package-root`,
`--lfn-addon-root`, `--compat-driver` and `--output-root`. It copies a preserved
C:\\WINDOWS profile into an isolated runtime, maps all drives privately and
retains results before retiring that runtime. Its result proves process/file
lifecycle, not complete Setup or normal Windows shutdown. Any experimental
startup prerequisites in the input profile remain explicit input dependencies.

`verify-jft-migration.mjs` takes `--package-root`, `--driver` and `--output-root`.
It runs the real DOS AH67/AH49 migration fixture with a private C drive, verifies
25 duplicated handles close and the table returns to its embedded form, then
checks the owned stage was removed. Neither runner alters the source installation.

Copy the Win32 witness from assets/test/host/LFNCMP95.EXE as LFNTEST.EXE.
The explicit payload refresh sets OS/subsystem4.0; no original
Windows binary is patched. Build the ordinary driver with
`tools/build-addon.cmd lfncmp95` and COMPAT95 with target `compat95`.

Run builds/tests as owned background jobs according to EXECUTION.md.
Use `node test/integration/private-drives/run-setup-stage2.mjs` with an immutable
installed-copy input, an isolated package, `-PackageProfile -Relaunch`,
`-CompatDriver` identifying the built COMPAT95, `-WitnessExe` identifying the
fixture above, `-ExtraVxd` identifying LFNCMP95.386, `-ExtraVdd` identifying
the built LFNCMP95.DLL, `-EarlyCompat`, a fresh
`-OutputRoot` under this worktree's build directory, and `-TimeoutMs 600000`.
Never use the shared installation as a writable stage. The runner records
component and selected-addon hashes and retains the copied drive for review.
EarlyCompat reorders only the copied launch script so COMPAT95 captures DOS
before IFSHLP. Omitting EarlyCompat is a load-order comparison (current Unicode run46
passes; old byte-path versions failed); omitting
ExtraVxd is the provider-absence negative. Neither negative is a positive
capability test. Native observer handling of known COM prompts is separately
recorded and must target the exact owned worker.

`node test/integration/lfncmp95/read-result.mjs files DRIVE_ROOT [--ordinary]` reads LFNTEST.BIN
and checks exact host filenames and file contents as well as Win32 results.
Exit1 is a test failure, including success with a corrupted filename.
The current seven-case witness has three ASCII positives, a CP936 Chinese
positive, missing-directory/file errors3/2, and CP936 byte80 (historically labeled Euro in the fixture). Every positive
requires create, eight-byte write, seek, read/compare, close, error6 for repeated
close, and reopen. Charset tests apply to guest ACP936; GetACP/GetOEMCP are
included in the report. It does not infer guest encoding from the host locale.

Diagnostic LFNCMP95_TEST_GATE additionally enables delayed activation, bounded
traces and DIOC4 helper checks for page-end NUL, PAGE_NOACCESS crossing, invalid
address and unterminated260-byte input. DIOC4 is not an ordinary-driver API,
and helper results do not establish malformed-pointer coverage of all Win32
call paths. Ordinary builds activate during initialization and expose DIOC1
statistics only. Their missing diagnostic fields are not passing bounds tests.

The old byte-path backend corrupted guest936 names under host437. The new
Unicode VDD candidate passes Chinese names. Original guest MultiByteToWideChar
now writes the independent LFNCP.BIN oracle: this installed Win95 maps byte80
to U+0080 in both ANSI and OEM, not U+20AC. The parser requires this exact oracle
for the corrected byte80 expectation; older runs without it retain their old
expectation and are not retroactively upgraded. Chinese stays independently
fixed to U+4E2D/U+6587. No driver language/byte80 special case was added.
--ordinary requires unavailable diagnostic fields; default requires all four
bounds results and unchanged PAGE_NOACCESS protection. Both require exact
file names, bytes, all handle results and the independent guest NLS oracle.

The volume/directory witness writes LFNVOL.BIN (12 DWORDs followed by a
32-byte filesystem name) and LFNVTR.BIN. The latter contains six DWORD
returned-byte counts followed by six 6740-byte diagnostic snapshots, taken
before volume query, after volume query, after Shell IsLFNDrive, after mkdir,
after rename, and after attributes/removal. Each snapshot has the chained
INT21 count at byte6144 and a128-entry DWORD ring at6148. Difference adjacent
counts; reject more than128 intervening calls as overwritten evidence. These
are function numbers, not argument/return traces or proof of where a pathname
was changed. Ordinary drivers expose no trace; zero returned-byte counts must
not be interpreted as no DOS calls.

The relative-path follow-up writes LFNPATH.BIN (26 DWORDs): original cwd length,
SetCurrentDirectory result, and three eight-field open/write/close/reopen/read
results. It sets C:\WINDOWS and tests relative, C:drive-relative, and root-relative
names. Run `node test/integration/lfncmp95/read-result.mjs paths DRIVE_ROOT` to verify original Win32 results
against exact filenames and bytes under the isolated WINDOWS directory.
This does not establish current-directory isolation between concurrent tasks.

## Main-tree S17 acceptance additions

`vdd-contract.c` also checks 32 failed enumeration-table allocations without
host handle-count growth, EOF and repeated close. `win32-lifetime.h` leaves a
file and eight searches open in each child, covering ordinary ExitProcess and
TerminateProcess; CreateProcess failures now retain GetLastError in the record.
Run `node test/integration/lfncmp95/read-result.mjs lifetime DRIVE_ROOT` for the
exit witness, and use the `directories` subcommand for LFNDIR.BIN.

`LFNMAP.BIN` contains eight DWORD assertions: create/write on C and D, then
read back their distinct one-byte contents and close both files. All eight
must equal1. Before the isolated runner removes its stage, also verify
`drivec/Mapped 中文.tmp` contains C and `empty/Mapped 中文.tmp` contains D.
The runner's ntvdm64.ini is the sole mapping input. This establishes two
independent mapped directories, not arbitrary network/reparse/multi-VM support.

Current results and the exact package/addon identities are in
[the S17 review](../../../docs/etc/evidence/t490-s17/review.md).

## Concurrent directory requests

The same ordinary witness writes LFNCONC.BIN after starting a Win95
thread to enumerate a known file while the caller queries directory attributes.
Use the `concurrent` subcommand of `read-result.mjs` to check both 256-operation
streams, each error, and the thread join. A nonzero contention delta proves
the driver saw overlap in that run, while zero only establishes that both
callers completed. Keep the fixture directory on the isolated drive as evidence.

## Shared original DOS time contract (S19)

The native DLL contract projects the actual `dempLFNConvertFileTime` function
from the current DEM source during CMake configuration. It does not maintain
a second date algorithm. Checks cover all three enumeration fields, original
DOS precision, the DOS epoch, native-format preservation and failed first
search cleanup. The DLL owns these routines locally. Missing required worker providers still fail loading.

Use `assets/test/win16/TIME95.EXE` from
`src/addon/test/win16/win95_filetime_probe.asm`. Run it as the witness in an
isolated Win95 installation with the matching published LFN pair, then run
`node test/integration/lfncmp95/read-result.mjs timestamps DRIVE_ROOT`. This compares enumeration FILETIME and
guest-local conversion against original DOS file-time and AX71A7 results for
three files. API success alone does not pass; both representations must agree.
It verifies the original DOS enumeration contract, not preservation of host
sub-second precision. See the [S19 review](../../../docs/etc/evidence/t490-s19/review.md).

The witness exits its Win32 process, not Windows itself. Observer timeout and
owned-instance cleanup are recorded separately; never report that timeout as
normal Windows shutdown or as a successful witness assertion.

## Maintained desktop write/rename regressions

The VDMBOOT Win95 editor gate runs /lfn-smoke on its private C drive. It
also exercises `win32-io-regression.h` inside the real guest. It creates a
65,573-byte patterned file, maps it read-only, and writes 65,566 bytes from
an untouched unaligned mapped source. It then reads back every byte. This
covers file-backed source paging across more than either historical 4K/16K
conversion-buffer capacity; it does not infer an observed page-fault count
from API success. Actual-instruction unit tests separately force nested
calls with different page ranges and verify release order.

The same guest creates SAMPLE~1 with a child, renames it through a temporary
8.3 name to Sample directory, and reads the child through both the long
and short names on the guest volume. The host verifies the long name and child bytes,
absence of the temporary name, and complete mapped-write contents. LFS.DON
now has 32 DWORDs: fields28/29 are the regression failure stage/error (zero
on success), field30 is the copied byte count, field31 is short-path success.
The two binary data files and the guest receipt are retained before owned
installation cleanup. These cases do not constitute Win98 Setup completion.

The same regression creates a long-name file, verifies read-only deletion
fails, clears that attribute and deletes it, then checks repeated deletion
returns file-not-found and directory deletion is denied. The host separately
checks the deleted name is absent and the directory witness still exists.
Failure stages8/9 identify these checks; the 32-DWORD receipt stays unchanged.

## Public API and preserved-profile witness

`tools/build-fixtures.cmd x86 win95-lfnapi` builds LFNAPI.EXE using public
Win95 APIs without version-specific Shell ordinals. It covers current-directory
round trips, relative Unicode-directory file I/O, short-path reopen, enumeration
EOF, attributes, readonly deletion failure and successful deletion.
Use verify-win9x-api.mjs to stage a separate D: mapping rooted at 测试.
The guest must read ROOT-LFN from D:\目录\中文长文件.bin, enumerate *.bin
in that directory, match the exact name and reach EOF. Check receipt DWORD
8 equals one, stage/error zero and the retained C: directory and bytes.
The observation runner's exit code alone cannot establish success.

Where GetDiskFreeSpaceExA exists, LFNAPI calls it with both a null and a
writable fourth result. DWORDs 5 and 6 hold the mapped capacity and DWORD 7
records completion. A missing export on retail Win95 is not extended API
coverage. Stage 26 with zero error is an in-progress receipt.

`verify-win9x-api.mjs` additionally supports an already prepared, stopped
installation profile. Required options are `--installed-root`, `--package-root`,
`--lfn-addon-root` and fresh build-owned `--output-root`; `--compat-driver` is an
explicit optional test input. ROOT.DOS must already equal C:\WINDOWS. Host-absolute
profiles and existing LFNAPI receipts/names are rejected before staging. All26
letters map to owned directories; the runtime drive exposes only its staged
runtime copy. Source hive/INI hashes are checked after cleanup. No original
Windows file is patched. A receipt-driven scope stop is not normal Windows exit.

This optional probe preserves the existing NLS and DOS launch profile; it does
not provision DOS7.1 or make experimental COMPAT95/NLS part of publication.
Owner2026-12-10 explicitly removes Win98 from LFN's required integration gates.
Win95 remains the acceptance target; any Win98 run is supplementary research.
