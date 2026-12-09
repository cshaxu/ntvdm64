# T495 S3 SPC486 delivery and Full integration

The owner requested cached build, dual publication, all existing Full
integration gates, commit and push. The [S2 unit receipt](t495-s2-spc486-unit-verification.md)
records 597 passing executions. The owner excluded a second unit run in S3.
The normal Full runner still includes unit tests. S3 used its explicit
`--skip-unit-tests 1` option and the receipt records the omission.

Cached `tools\build.cmd x64` and `tools\build.cmd x86 spc486` passed.
The verified package `E751AF54-8F88-48A7-A129-3B6FE877CE28` was published
to `assets/release` and `O:/WINNT/SYSTEM32`. Both copies match all 13
manifest image digests. All staged input hashes were checked against the
cached build outputs. The worker input hash matches S1 and S2. Normal
builds still select SPC386.

The [Full integration receipt](t495-s3-spc486-full-verification.json)
records 36/36 distinct passing gates on the same package. The initial
unfiltered integration run passed 24 gates in 482.572 seconds. Its WOW
observer invocation selected a window inspector with a different argument
contract. Its EDIT return gate encountered an active broker with the
published package identity. An overlapping retry also stopped before
running gates when shared fixture configuration failed. With the correct
worker window snapshot probe and the first run complete, the sequential
continuation passed all 12 remaining gates in 216.972 seconds.

The validated paths include Win3.0 enhanced, Win3.1 standard and enhanced,
Win95 desktop and windowed DOS full-screen round trips, guest audio and
LFN, FATADD, and the real NESticle menu with Escape hide and restore.
Win95 used `O:/drivec/WINDOWS`. S3 adds zero non-excluded XP SP1 mirror
points and lines. It retains the approved guest archive and original guest
sources. New 486 instruction unit cases and Win98 Setup remain in S4 and S5.
