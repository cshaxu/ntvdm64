# Win95 Sound Blaster runtime evidence inputs

These retain the test sources and input identities from the owner-directed SoftPC sound
import. `inputs.json` records the original successful run, not current hashes:
later addon path updates changed `verify-audio-frequency.ps1`. Use commit
`ec0f49b70` for the original script snapshot. They are independent test programs,
not modified Windows binaries.
`TADA.WAV` is the 8-bit mono synthetic two-tone fixture, not Microsoft artwork.

Run `build-inputs.cmd <build-owned-output>` as an owned background CMD process.
It requires the configured Visual Studio Build Tools and NASM on PATH. It builds
the transient DOS environment-count witness, Win16 MCI witness, native endpoint
frequency observer and existing surface observer. It copies the synthetic WAV.
The first archived-source build returned 0; MCI95T.EXE and ENVCOUNT.COM matched
the actual successful run inputs byte-for-byte.

The current WAV and MIDI checks run through [the shared guest audio runner](../verify-guest-windows-audio.mjs).
They validate ordered MCI operations, repeated playback, both endpoint frequencies and guest exit.
The earlier PowerShell orchestration and timing scripts remain in Git at 2f4c87093f7f2fbaf3bfb91e151ea7173417c874.
The original ten-round receipt remains historical. The current WAV gate exercises two rounds.
