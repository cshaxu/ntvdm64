# T498 S5 — virtual FAT requests

Base 5c9d886aa1. FATCMP95.SYS and its INT 13h, 21h, 25h, 26h and
2Fh ownership are unchanged. Kept volume discovery and lifetime in the
existing VDD. No new global state. The directory walk now owns FindClose
and recursion. scan_entry owns bounded path assembly, size and timestamps.
scan_slot remembers the first vacancy while continuing to search for a
surviving path. The old two-pass scan revisited the array on every miss.
The refresh candidate remains unpublished until the full scan succeeds.

FatDispatch maps once and selects the volume, using direct DOS letter
indexing for 25h/26h. BIOS requests alone search by disk number.
Geometry and reset can finish without a transfer. Extended absolute
packets check the ten-byte segment bound before mapping. The unaligned
count uses memcpy. Conversion adds PART once after checking TOTAL.
One transfer loop keeps the short-transfer rule and propagates refresh,
mapping and I/O failures. Boot metadata policy remains with write_sector.
Only writable file data can reach write_block. Unsupported requests still
fail with optional logging. Failed actual file writes return directly.

[Clang CFG method](t498-s2-baseline.md) after x86 VsDevCmd (the first run
without SDK includes failed at stdio.h). Whole DLL sum of M − 1 is 180
before and after. Peak dropped from 46 to 19. No throughput claim.

| Old routine M | Replacement scores |
| --- | --- |
| FatDispatch 46 | dispatch 15, request_volume 8, bios_request 8, absolute_request 5, transfer_sectors 12 |
| scan 24 | scan 14, scan_slot 7, scan_entry 6 |
| write_sector 23 | write_sector 14, writable_sector 7, write_block 5 |

The 512-byte transfer scratch now lives in transfer_sectors. The path
scratch is released before descending to another directory. No measured
native stack high-water mark. DLL remains 137216 bytes.

## Checks

- tools/build-addon.cmd fatcmp95-tests and the x86 fatcmp95-contract
  executable passed both --unit and the private fat-check-t498 directory
  under build/private-drives. Cases include first/last, overrun, invalid
  CHS, missing second mapping, a deliberately mapped wrapping packet,
  data segment wrap, failed refresh, actual file readback and metadata
  rejection. No real disk accesses through the guest block interface.
- node test/addon/verify-units.mjs --output-root build/t498-s5-units passed
  34 groups in 77477 ms. test/integration/private-drives/build-fat-addon.cmd
  built the DOS and Windows witnesses. The [S3 publication](t498-s3-jft.md)
  procedure used the FAT DLL receipt and verified all 28 images.
  SYS F944960D5B2CA60D7AAECA6FB68636E58513C8AD244C0B8932BF92B86AAC829B.
  DLL 9FCC5E66DD91D7852F920F288EFC23A2E788F3084E08307FBF3FB76FC1F7180D.
- With the [S2 runtime](t498-s2-baseline.md), run-multivol.mjs passed the
  ordinary, --duplicate-driver and --missing-dll cases, each with normal
  exit. C=80, D=81, file data and private boot sectors checked. Unknown
  drive denied. With backend absent all three disk interfaces denied.
- run-win95.mjs --fatcmp95 1 timed out at 90 seconds, no pass. The
  observer could not be identified for late input. A fresh copy with
  TimeoutMs 180000 and RuntimeWatch sampled its own ntcon surface every
  4.5 seconds and sent Enter then Escape only on the two S2 bitmap hashes.
  The underlying desktop assertions were unchanged. Win95 returned
  WIN95 PM C=80 D=81 FILE=FAT BOOT=PRIVATE, known exit 1, matrix exit 0.
  Both attempts verified original installation hashes. The extended deadline
  and input differ from the initial attempt. The original frame is unknown.
  A large-file rejection for E was logged and is outside C/D assertions.
  This is installed and DOS sector testing. No fresh Setup or clean Windows
  shutdown certification.

The two delayed Me observations from [S4](t498-s4-core.md) both showed
the exact S3 control screen at capture, including the candidate.
