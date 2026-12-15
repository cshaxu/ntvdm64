# T498 S6 — LFN layout

Base 027e9038ce. The ten assembly modules are included in original order.
The root owns segment and macro setup. LfnSources.cmake supplies the producer
and both flat machine fixtures with the same dependency set. Rebuilding
the object now depends on its input hashes, including files with older
timestamps. Local linker paths are relative to the checkout. The existing
C implementation stays together until the namespace changes in S8.

The C machine fixture includes the VDD request header and checks all 21
field offsets, 1156-byte request and 44-byte result layout. The preparation
matrix exercises operations 1 through 18, including private and classic
values, compares the zeroed payload, version and header and preserves the
following canary. The two 256-byte route comparisons remain in place.

Freeze the two flat test binaries, assemble the old root with NASM -w-other
-f bin -DLFNCMP95_TEST_GATE=1, repeat with the new root and its include
directory. Run node test/addon/verify-units.mjs --output-root build/t498-s6/units
and compare the new machine outputs. All 34 groups passed in 81507 ms.
All four SHA-256 values below match the original bytes.

| Image | SHA-256 |
| --- | --- |
| LFNCMP95.386 | F3357D4A8BE8354CBD4DBDA3D323301C77530397E3639ECA778C5BFE46607023 |
| lfncmp.bin | 093EC8D0CA6DD48DC5CC7785842DFE8040524F3F9AC962D5C6A8089F590B8E40 |
| lfnjft.bin | 9D9902A5699B55D013AE0B668854891DE684A40FA7CF659823D71C00E1D0E63A |
| test gate | D9C05AF114AF936AA943BFB628F87AAF4501C0EE050371082099723783CDEEFF |

Pre-publication baseline verification rejected the stale FAT SYS source
digest for the shared CMake file. Reconfigured with tools/build-addon.cmd
all, confirmed unchanged FAT SYS and LFN VxD bytes, refreshed their two
receipts through PublishTransaction.cmake and repeated the ten-image
verification. No new guest behavior claimed for this structural change.
