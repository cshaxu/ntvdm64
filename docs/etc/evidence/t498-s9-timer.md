# T498 S9 — Timer lifetime

Base bc5fdf7fab. The proposed common release tail entered at the provider
or selector depending on the acquisition stage. It saved 20 file bytes
(4928 to 4908), added one four-byte return address at release, and left
the DLL untouched. Candidate SHA-256
D78A80463699BADF6DEE53625CE31C6EEDD6CC625D5ABF0D210F95785774B2D9.
Withdrew this unaccepted candidate after three Me failures. Retain the
original separate initialization and shutdown paths and release image
5A8C5C26552CDFB3B083835B004A54A8DE1E2D823344520B23AFDC5221A30CFE.
The existing inline cleanup avoids the extra call and preserves the
known layout. There is no attribution of a fault to layout or stack use.

Run node test/addon/verify-units.mjs --output-root build/t498-s9/units.
34 groups passed in 85983 ms. The machine fixture tests failed allocation,
registration, sample and hook, shutdown after failure, retry on the same
machine and a call after failed unlink. Existing coverage includes equal
samples, 1193180 scaling, invalid frequency and failed provider. Two
concurrent tmrcmp98-contract processes separately loaded the same x86 DLL
and both passed. This is process isolation, not a suspend or drift test.

Compile test/integration/tmrcmp98/probe.c per its README. Witness SHA-256
4376AB83CE146EDCEECBAB3D0F7F3BB0911C866B5CEDCAB4E313D393A39B5F52.
Use the S8 runner with this WIN.INI run program and copy the S9 timer,
S8 LFN, S5 FAT pairs and S3 SYS into the private PATCH directory.
Read the 688-byte TMRTEST.BIN, require signature, 24 bytes, phase 4,
positive calls, zero failures, frequency 1193180 and no backwards step
over all 80 samples. Min and max include gaps between pairs.

| Profile | Timer | Calls | Min | Max |
| --- | --- | --- | --- | --- |
| Win95 | candidate | 19736 | 12 | 135842 |
| Win98 | candidate retry | 25870 | 12 | 718028 |
| Me | release control | 5204 | 14 | 936532 |

Win98 trial one reached the deadline without a receipt and displayed
the black frame also observed at S7. On Me the order was candidate,
candidate, control, candidate. Every candidate reached the 180 second
deadline with no TMRTEST.BIN. All three sampled frames matched the
[S3 control](t498-s3-p2.md) 0E checksum. The Me control used the same
other components and probe. It passed. The historical control failure
means an independent intermittent problem is also possible.

The seven short stages were removed, original input hashes matched.
The release transaction was blocked before any write. Compared the
local edit to the experiment before restoring the source from bc5fdf7fab.
Keep the stronger retry and failed-unlink machine checks. Repeated the
unit suite with the retained implementation in build/t498-s9/retained.
All 34 groups passed in 77471 ms. All ten drivers verified against
the release with the S2 comparison. No host or addon publication.
No claim of normal guest shutdown or acceptance of the rejected image.
