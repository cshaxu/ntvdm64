# M0 T496 S12 closure

Owner-directed evidence review, 2026-12-15. Close the Windows 3.0
windowed EDIT investigation and its delivered refresh change. The owner subsequently [closed T496](m0-t496-closure.md)
after confirming all manual acceptance, including S13. [Experiment chronology](../proposals/proposal-win95-setup-installation-001.md)
includes the separate mouse observations.

## What shipped

Commit 8521c5b42e posts the shell display update 041Ah to the original VM
after a successful screen apply. It preserves the result for acknowledgement.
The stalled VM clock no longer determines the next repaint. The instruction
case checks the target, arguments, stack, one post on success and none on
failure. Source, tests and released MLTITASK.386 are unchanged from delivery
at the review baseline 395b927e1b. Candidate notify2 and release SHA256
E73C6D396A2ADFF292658D1D619F3131106F68B9B49E7E761E52C680007CAECC match.

## Evidence replay

Recomputed first positive pixel samples from frames.txt under
build/t496-s8/p1. Six keys each gave median 407 ms on nfy2w30, 430.5
on nfy2w31 and 285.5 on nfy2pw98. The earlier Win3.0 run showed stale
window text at 3947 ms while full screen showed the ten keys at 171 ms.
These are different workloads. No speed ratio is inferred. The Win95
nfyab1w95 driver reached all 16 keys with median 518 ms and maximum
586 ms. The control left key 13 unseen at 3822 ms. All five checked
frame runs recorded cleanup. The old Me snapshot failed before EDIT.

The s12p event log confirms 12 EGA draws at (0,0) in BIOS mode 3.
The isolated s12e omission suppressed the artifact but did not forward
clicks. Win3.0 queried state without the Win3.1 VMD callback and could
enter Select COMMAND. This investigation explains the observed distinction.
It does not establish a general pointer repair. Keep that limitation visible.

## Acceptance

Rechecked build/t496-s12-p1. Both CPU profiles passed 1068 unit runs.
Full initially passed 35 with one FATCMP95 timeout. The retry passed
FATCMP95 and guest LFN. The union matches all 37 integration gates.
Both runtime manifests have SHA256
7B26E745EC1A936A90A35D2FDC22BF806D6B2B1EDC08E02CAF8986881EC1FF76.
These are historical results with host afaed7a22. No new build or test
run is claimed. Fresh-install acceptance remained outside S12.
