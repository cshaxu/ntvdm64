# T499 S3 and S4 file service measurements

Research checkpoint on main 9416ef092, 2026-12-16. The question was which
file operations justify work in NTVDM64. No change to the shipped worker,
drivers, guest images, launch policy or original source mirrors. No WinMe
registry work. See the [proposal](../../history/m0-t499-proposal-w9xfat-volume-refresh-001.md)
and [per-run operation tables](t499-s3-s4-samples.json).

## Findings

The highest measured project-side cost was moving data across the DOS
read boundary. Three Win98 observations, in ms across startup, background,
loop and final API checks, follow. The child times are already in the parent.

| Call | P3 | P4 | P5 |
| --- | ---: | ---: | ---: |
| W9XLFN open | 3472.04 | 3305.98 | 3328.71 |
| Host CreateFileW inside that open | 3455.65 | 3288.64 | 3309.10 |
| DEM open | 927.05 | 964.90 | 958.45 |
| Host CreateFileW in the open provider | 910.06 | 946.21 | 939.01 |
| DEM read | 1715.45 | 1798.84 | 1811.40 |
| ReadFile | 64.25 | 69.02 | 80.11 |
| SetFilePointer inside read | 6.74 | 8.62 | 9.28 |
| Acquire and release in read | unmeasured | unmeasured | 880.54 + 821.74 |

P3 through P5 in this table identify samples win3P through win5P. They are
not task numbers. Wall time includes waits and descheduling. No assertion
about filesystem filters, media latency or exclusive CPU cost.

1. **Prioritize DOS read transfer.** In win5P, 6242 reads requested
   17,281,464 bytes. Acquire and release accounted for 94.0% together.
   Before desktop icons the two calls took 43.32 + 39.85 ms in real mode
   and 601.20 + 558.77 ms after entering protected operation. In the full
   observation 2604 requests of 4096 bytes accounted for 652.9 ms of
   acquisition. [demRead](../../../src/mvdm-host/dos/dem/demhndl.c)
   leases the full CX range. [CCPU](../../../src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.c)
   preloads the original bytes and commits the requested range on success.
   Both c_sas_loads and c_sas_stores dispatch per byte. The timings include
   allocation, validation and transfer. They do not isolate a single loop.
   The 1.70 s is a cost ceiling for this observation, never predicted savings.
   First evaluate a generic output buffer with actual-length commit in the
   existing lease owner. A short read must preserve the suffix. Keep full
   range preflight, no commit on failures, pipe partial success, EOF,
   zero length, VM ownership, page permissions, wrap, device access and
   self-modifying code semantics. Never apply an unconditional memcpy or
   discard the input of existing read-modify-write callers. Require short
   read and cross-page negatives plus both CPU profiles before delivery.
2. **Investigate successful host opens separately.** In win5P 399 LFN
   opens made exactly 399 native opens. The 95 calls over 10 ms took
   3063.4 ms. Both failed calls together took about 0.2 ms. Mapping those
   399 paths took 3.49 ms. Do not cache live handles or names on this
   evidence. Next compare identical access, share and disposition inputs
   across repeated opens and fresh directory copies. No host cause proven.
3. **Defer DOS retry narrowing.** [guest_files.c](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/guest_files.c)
   retries a failed read open without optional FILE_WRITE_ATTRIBUTES.
   In dos7P all 64 controlled missing-file opens returned error 2 twice.
   The second attempts cost 1.07 ms. All 50 extra provider attempts in
   win5P also returned 2 after 2, costing 1.13 ms. Preserve permission
   fallback. Counting retries alone overstates potential gains.
4. **Defer LFN parent reuse.** [rename_request](../../../src/addon/win9x-drv/w9xlfn/dll/w9xlfn.c)
   opens destination parent, source parent and source. Both parents were
   C drive root for all 100 loop renames. Together the 300 opens took
   7.51 ms of 64.25 ms. Reusing one parent could save only part of this.
   Keep leaf validation, alias generation and rollback to the old parent.
   A broad path cache or a second mapping implementation has no support here.

## Provider and phase reconciliation

Representative win5P, cumulative inclusive ms. Each top row counts observed
conversion calls and host filesystem calls under its own provider.

| Phase | Provider | Calls | ms | Conversion calls | Host calls |
| --- | --- | ---: | ---: | ---: | ---: |
| Real startup | DEM | 1589 | 413.10 | 410 | 1953 |
| Real startup | W9XLFN | 0 | 0 | 0 | 0 |
| V86 startup | DEM | 5178 | 1929.09 | 771 | 7434 |
| V86 startup | W9XLFN | 571 | 2483.85 | 928 | 2332 |
| Desktop | DEM | 1404 | 530.58 | 34 | 1803 |
| Desktop | W9XLFN | 415 | 923.77 | 455 | 1239 |
| Fixed loop | DEM | 400 | 21.11 | 0 | 600 |
| Fixed loop | W9XLFN | 1200 | 169.22 | 1100 | 3800 |
| Final checks | DEM | 17 | 4.60 | 0 | 21 |
| Final checks | W9XLFN | 25 | 3.70 | 23 | 80 |

Top-level operations are disjoint. A > in the JSON gives the child path.
us includes children and self subtracts direct children. Sum only root
counts or sum self times across levels. n is call count. failed counts
carry or nonzero provider status, including expected enumeration end.
For non-file SVCs carry is raw observed state. Counts are inclusive, split
by the api, conversions and other dictionaries. MultiByteToWideChar and
Rtl OEM/ANSI-to-Unicode go to wide, reverse Rtl calls go to bytes. Sizing
and filling are separate calls. Resolve maps guest paths to host paths.
Full, short and long conversions use worker.path modes 0, 1 and 2. The
high bit on the input mode suppresses expansion. A path API can include
other calls. Counts measure calls at named boundaries, not unique files.
LFN.close closes searches. DOS closes files. DOS positioning may be
deferred into reads and closes. Win32 short-name queries can produce
search requests, so public API counts need not match wire operations.

No row means no observed event in that sample. Zero means no counted call
at the named sites. The trace excludes uninstrumented code, host library
internals, assembly before dispatch, unrelated APIs, conversions outside
the observed units and requests rejected before a readable LFN packet.
Native contract stubs do not measure the guest backend. No per-application
identity was inferred from CPU mode. All observed Windows file dispatches
after real mode ran in V86, including translated protected-mode requests.

## Reproduction and controls

Use the x86 SPC486 Release worker Ninja commands and x86 w9xlfn-vdd
target at the base revision. Scratch root was build/t499-prof. Use the
normal MSVC include and definition lists, /O2 and ccache. Build isolated
translation units including unchanged DEM sources, guest files, drives,
OEM, NT path, filesystem and console services, plus the worker LFN bridge.
Time DemDispatch around the original dispatcher and LfnDispatch around
its operation switch. Record QPC start/end, thread, parent, mode, carry
or error and counters in a preallocated mapped event array. Preserve last
error. Wrap the six ntvdm_lfn functions, actual CreateFileW provider,
ReadFile, SetFilePointer and resolve_locked, plus guest location acquire
and release for sample 5 and dos7P. Count source API calls including
indirect NT operations. Bind one diagnostic counter export for the test
VDD, using local counters under the native contract. Link only in scratch
and stage through stage-system32.cmd -DiagnosticNtvdm with the link map.
Use the release archive and 13 published images for controls. No diagnostic
image enters a release. Sample and probe hashes are in the data file.

- Run w9xlfn-contract.exe with an empty owned directory and absolute DLL
  path, C/P, P/C, C/P. All six passed, 643 dispatched requests per trace.
  Controls 89.54, 92.77, 87.66 ms, measured 96.04, 85.18, 99.47 ms.
  The earlier sandbox attempts both failed short-name setup with error 5.
  Exclude those partial runs. Run the contract with short-name support.
- In withPhysicalRuntimeStage use observeDos and a NASM COM loop on a
  fresh mapped C. Repeat 64 times, create PT499A.DAT, write eight bytes,
  seek to zero, close, reopen read only, read and check data, query time,
  close, query attributes, first and next PT499*.DAT, rename to PT499B.DAT,
  delete and require open to fail with 2. Each trace matched 64 repetitions
  of SVC 3,30,2,18,22,8,2,1,9,11,23,5,18. Exit zero in all five selected
  runs. Observer includes startup. Paired P/C 3183/3312 and 2733/2785 ms.
- Use guest-tree-copy on O:/W98C with only the private copy mapped as C.
  Run the [Windows API witness](../../../test/integration/lfncmp95/win9x-api.c)
  from the copied WIN.INI run field. Insert a 20 s guest Sleep before
  space_contract and time 100 iterations using GetTickCount. Create
  Provider long name 499.tmp at C root, write LFN-data, seek, read, get
  time, close, get attributes and short spelling, enumerate Provider long
  name 499.*, require enumeration end, close, move to Provider moved
  499.tmp, delete and check missing attributes. Use the win95-lfnapi
  compile and link settings. Keep the remaining original API checks.
  Run WIN.CMD at default DOSONLY under console-startup-observer on a
  private desktop. The first service observing PE and VM separates real
  and V86 startup. First desktop icon sample ends startup, about 0.4 s
  resolution. Desktop covers background and witness initialization up
  to the first loop open. Confirm all 100 identical sequences of 16 root
  calls. Each iteration had 12 LFN and four DEM calls. Final checks
  recorded 21 requests and 18 successes, stage and error zero throughout
  all six completed comparisons. Original source content hashes matched.
  Stop only private users after receipt. This does not validate shutdown.

| Win98 pair | Execution order | Icons P/C ms | Guest loop P/C ms |
| --- | --- | --- | --- |
| 3 | P then C | 22137 / 23117 | 845 / 754 |
| 4 | C then P | 22287 / 22976 | 792 / 749 |
| 5 | P then C | 23176 / 23699 | 796 / 898 |

Median guest loop difference was +42 ms (796 vs 754). The varying signs
and small sample do not justify an overhead correction. Guest ticks and
host QPC are distinct clocks. Early diagnostic compile, staging and log
path failures were corrected before the reported runs. Pilot win2P missed
indirect opens and is excluded. All retained child times fit the parent
and all root totals reconcile to exclusive time within rounding.
This research checkpoint does not claim a production speedup, Full,
Win95/Me application coverage or S5 Setup acceptance.

## S3 P2 native first-open control

[Raw microseconds](t499-s3-first-open.json) are ordered by copy, pass and
file ID. In three independent build directories copy contents only from
the first 120 sorted regular O:/W98C/WINDOWS/SYSTEM DLLs and cycle the 18
sorted WINDOWS INIs over 60 more files. Name them F000.DLL through
F119.DLL and F120.INI through F179.INI. Run a native x86 MSVC release
probe per copy, three passes in order without a cache flush. Time only
CreateFileW with QPC, GENERIC_READ, FILE_SHARE_READ, non-inheritable
handle, OPEN_EXISTING and FILE_ATTRIBUTE_NORMAL. Close immediately outside
the interval. All 1620 opens and closes succeeded.

| Copy | DLL totals ms by pass | First DLL opens over 10 ms | INI totals ms by pass |
| --- | --- | --- | --- |
| 0 | 4065.88 / 5.00 / 2.49 | 105 | 150.26 / 1.47 / 1.01 |
| 1 | 4219.12 / 2.60 / 2.27 | 108 | 124.87 / 1.41 / 1.04 |
| 2 | 3852.68 / 2.99 / 2.36 | 105 | 110.40 / 1.58 / 1.03 |

No repeat exceeded 10 ms. First-open latency recurs without any guest
or provider. File contents, sizes and ordering differ across groups.
This control cannot identify a host subsystem or predict boot savings.
Retain LFN open, retry and rollback semantics.
