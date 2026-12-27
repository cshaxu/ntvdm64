# Win95 Sound Blaster runtime evidence inputs

`inputs.json` records the successful historical SoftPC sound import run.
Use commit `ec0f49b70` for the original scripts and `617dda6a8` for the
last checked-in research sources. The current test uses the media below.
`TADA.WAV` is the 8-bit mono synthetic two-tone fixture, not Microsoft artwork.

The current WAV and MIDI checks run through [the VDMBOOT editor runner](../ntvdm64-386/README.md#shared-enhanced-mode-editor-gate).
They validate ordered MCI operations, repeated playback, both endpoint frequencies and guest exit.
The earlier PowerShell orchestration and timing scripts remain in Git at 2f4c87093f7f2fbaf3bfb91e151ea7173417c874.
The original ten-round receipt remains historical. The current WAV gate exercises two rounds.
