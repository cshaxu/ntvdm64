# Windows 9x follow-up, P127â€“P132

These runs used private guest copies and an x64 dual-engine research worker.
The [attempt log](results.jsonl) and [matrix](matrix.tsv) contain 44 distinct
attempts including exploratory runs. The final fifteen cases below each recorded
one WHP activation and no CCPU activation. Twelve passed.

| Observation | Windows 95 | Windows 98 | Windows Me |
| --- | --- | --- | --- |
| Protected-mode C/D reads and writes, shutdown | Pass | Pass with APM trace | Pass with APM trace |
| Startup audio capture only | 6060 ms | 7880 ms | 5520 ms |
| Unicode mapping, LFN, exact contents and delete | Pass | [Timeout](failures/qa98.json) | Pass |
| USER mouse up/down/up and exit | Pass | [Timeout](failures/qu98.json) | [Timeout](failures/quME.json) |
| Fullscreen, keyboard, WAV, MIDI, files, drivers and exit | Pass | Pass | Pass |

* The disk test recorded 16 resets on 95. For 98 and Me, [P128](p128/run.patch)
  added a trace to verify the APM power-off request, BX=1 and CX=3, with no reset.
* The timed LFN run on 98 produced LFNAPI.BIN with zero error fields but no
  returned.txt before timeout. The cause remains open.
* The mouse run on 98 recorded division by zero at 0028:C0375DC3 during VMM
  calibration. See [P126 timer coverage](../p126/README.md). The Me mouse run
  recorded the three button states and movement from (320,240) to (334,206)
  before the exit timeout. There is no evidence for the same divide fault there.
* Combined runs used the installed 95 MIDI mapping and private 98 and Me copies
  selected for Roland MPU-401. The default mapping on those two installs was
  silent in the experiment. Each case exercised two fullscreen round trips and
  two rounds each of WAV and MIDI. See [accepted observations](observed.json).

## W9XFAT transfer boundary

A 512-byte sector starting at linear 0x2CF40 diverged at byte 192 on Me. A
contiguous host pointer stopped describing guest bytes at the page boundary.
The branch splits guest transfers at that boundary. Forced transfers at 0x2EF40
now match for C and D. See [split data](split.json), [native regression checks](native-checks.txt)
and [binary identities at the time](identity.txt).

The numbered subdirectories preserve the stage-specific runners, instrumentation
and checks. They depend on private input paths, an exclusive trace directory,
existing fixture tools and earlier stage outputs. The historical Node adapters
expect a checkout named whp, and the continuation runner requires the preceding
run log. These paths are unrelated to rebuilding the binaries above.
The archived snapshots do not contain any guest
installations. The diagnostic builds and mapping changes are experiment-specific.
Running the archive check does not execute these runners or repeat acceptance.
