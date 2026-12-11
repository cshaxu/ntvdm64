# T495 S7: unsupported extended DPB response

## Question and inputs

The owner reported Win98 Setup failing its internal disk check after product-key
entry. The actual O:/drivec98/SETUPLOG.TXT reports Chkdsk C=80000.
Baseline a49caf98f uses host package FC337648 and FATCMP95.SYS SHA256
CE85C01E65D25609118006A90C82B737ECD39A386179D716324819FF1EB3ACC3.
Original media/target were copied under O:/tmp. All guest drive letters in the
Win98 experiments resolve to isolated directories. Original guest and NTDOS
were neither changed nor rebuilt. No real host boot sectors were written.

## Cause and minimal repair

Original NTDOS msdisp.asm BadCall clears AL, preserves carry, and does not
initialize the caller's buffer. An unsupported AX=7302 call therefore returns
AX=7300 with arbitrary preexisting buffer contents. FATCMP95 incorrectly
recognized this unsupported response only when the first buffer word was zero.
With a nonzero buffer, the installer could treat uninitialized DPB data as a
successful response.

Remove that buffer comparison and branch (two instructions, six binary bytes).
An AX=7300 / carry-clear response now consistently returns AX=1 / carry-set,
allowing the ordinary DPB fallback. Predecessor errors, successful extended DPB
responses, unrelated calls, caller storage and registers remain unchanged.
No host, DLL, original guest, script or disk-check bypass is added.

## Controlled results

Logs and experiment sources remain under build/t495-s7. The copied baseline
and logging-only control both report Chkdsk C=90000 (Out of Memory). A separate
IOCTL/BPB prototype also returns90000 and is not included in the product.
The minimal two-instruction removal with the original DLL reports Chkdsk C=0,
advances through component preparation and reaches the file-copy preparation
page. Its SYS is byte-identical to the published repair. This proves the disk
check repair, not completed file copying or an installed Win98 desktop.
The owner requested stopping Win98 testing and will manually test installation.
Owned runtime nC01 was retired; no further Win98 installation was launched.

## Regression and publication

[Receipt](t495-s7-extended-dpb/result.json) identifies source and binary hashes.
Actual-instruction tests cover three caller-buffer patterns, successful and
failed predecessor responses, unrelated calls, flags, registers, stack and
buffer preservation. The old SYS fails the nonzero-buffer negative control;
the new SYS passes. All32 addon unit groups pass. The DOS integration observer
now fills the DPB buffer with A5A5 and checks unsupported status and unchanged
storage before using the standard DPB query.

Native FAT contracts and real DOS normal/duplicate/missing-provider controls
pass. The [first Win95 attempt](t495-s7-extended-dpb/first-attempt.json) timed out
waiting for exit after90 seconds. Its log records virtual C/D reads and writes,
but this is not a complete pass. No root cause for that timeout is established;
concurrent Win98 experiments existed, but causality is not proven.

A single isolated Win95 retry on the same product binaries
[passes](t495-s7-extended-dpb/win95-result.json): the guest writes
WIN95 PM C=80 D=81 FILE=FAT BOOT=PRIVATE, the desktop witness passes, exit1 is the
existing accepted Win95 boundary, and [natural retirement](t495-s7-extended-dpb/win95-retirement.json)
records no survivors before cleanup. Original installation hashes are unchanged.
[Runtime inputs](t495-s7-extended-dpb/win95-inputs.json) identify the isolated run.
No product modification or timeout increase was made for this retry. Passed
subtests from the first run are retained; this is combined targeted evidence,
not a claim that its original failed gate passed or that Full was rerun.

Build-addon and publish-addons succeeded. Only FATCMP95.SYS and its source/hash
manifest entry change in assets/release. The same SYS was copied to the owner's
O:/pwin98/PATCH/FATCMP95.SYS; CAB files and target installation remain untouched.
The owner can rerun SETUP.CMD without APPLY. Host publication is unchanged;
non-error mirror delta is zero points/zero lines. Addon-only delivery follows
the EXECUTION override. Full Win98 installation remains owner acceptance.
