# P134 - Immediate shutdown on the WHP branch

The [matrix](matrix.tsv) uses the P133 worker unchanged (SHA-256
`f4a15d54801acb0779f7d5034cc6c8870e1f524d68a2e9d426041205807b7fbc`).
The first four [runs](attempts.jsonl) are diagnostics, separate from
the 15 names prefixed p134. See [shutdown observations](shutdown.json)
and [all results](observed.json). These are installed copies, with the
same private MPU-401 selection and capture-only startup-audio scope as
[P133](../p133/README.md).

## What the tests now do

* The mouse controller records button release, checks that the original
  Progman still responds to WM_NULL and calls ExitWindows. The five-second
  yield loop is gone. The pre-input registration check remains.
* The file probe records whether Indicator exists at completion, closes its
  receipt and calls ExitWindowsEx immediately. No synchronization file or
  wait for Internat remains. The launcher must return zero before the original
  timeout. A file receipt by itself cannot pass.
* The observer compares the private fault log with its original contents
  and keeps any change. The diagnostic timeline collector lost its owner
  record during one guest cleanup. The acceptance checks use the per-run
  receipts, not that collector.

## Evidence and limits

Me returned through APM on immedME, bareME and p134quME. The latter two
have the same three input records as the historical failure. FAULTLOG.TXT
remained byte-identical to its original 587 bytes. The previous null
module entry in KERNEL32 was observed in diagME on an intermediate
worker, not proven on P133. This does not identify who retired that entry.

On 98, immed98 used the previous handshake. Both bare98 and p134qa98
closed the receipt before Indicator existed and did not wait. Both returned
zero, with no fault log. This disproves a mandatory dependency on Indicator
for shutdown. The failed P127 run recorded 98/92 request/success counters
versus 25/21 on these runs. These are shared driver counters, not a record
of the thread or module blocking shutdown. No saved process state or
error dialog identifies that historical stall. The pre-desktop timer
divide was a separate failure.

Neither old post-receipt failure recurred here. Do not attribute a product
fix to these fixture removals. If a failure recurs, retain the guest fault
delta and capture the live desktop and pending shutdown tasks before
retiring the private runtime.

## Verification

Run `python research/whp/check.py` for saved evidence. Use the P133
runner on a clean build for the current fixtures. To verify these specific
prefixed runs in the retained build use
`python research/whp/windows/p133/run.py --verify --p134`.

The 98 disk trace contains map 8001. As defined by c_main.c, bit 15 is
SIGALRM and bit 0 is the hardware interrupt. Both 8000 and 8001 still
require delivery of vector 50 at the original instruction and count.
The first check assumed bit 0 was always clear. The corrected gate was
applied to the same raw traces without relaunching the guests.
