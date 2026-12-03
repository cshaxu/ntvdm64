# Win95 Sound Blaster runtime evidence inputs

These retain the test sources and scripts from the owner-directed SoftPC sound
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

The runtime script is a frozen evidence entrypoint, not a portable installer.
It is historical research material, not a current Full gate. Current Win31/95
WAV and MIDI gates use `../verify-guest-windows-audio.ps1`; do not run this
historical entrypoint as an XP package acceptance substitute.
It retains its original O: paths: q94 is the separately prepared sound-enabled
Win95 source copy; q95 is its test-owned destination, which must not already
exist. Read the script before reuse. Its helper scripts and native observers
are expected in O:/assets/win95-launch-investigation-20261129; its guest witness
and WAV are expected in the build directories named in that script. Source and
built-input identities must match before using existing binaries. The compact
launcher in the research tree was verified identical to tools/win95-launch/WIN.CMD.

The successful invocation uses verify-audio-frequency.ps1 with PackageRoot
build/win95-softpc-delivery/runtime, InstallSource O:/tmp/q94, Observer
build/.ninja/fixtures-x64/console-startup-observer.exe, and a fresh build-owned
OutputRoot. Launch through modern pwsh in an owned background process and retain
its exit status. The native observer records spectral metrics, not captured audio.

Assertions: 40 ordered guest MCI records (10 open/seek/play-wait/close rounds),
all return codes zero, completion marker, two expected endpoint tones, startup
witness and accepted retirement. A naturally exiting worker with the existing
Win95 exit-code-1 boundary is recorded separately from normal exit0. This test
does not establish arbitrary pause/resume, cancellation races, restart-to-DOS,
or physical speaker output. Do not infer those from a wrapper exit0.
