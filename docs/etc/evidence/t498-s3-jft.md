# T498 S3 P1 — JFT validation and resize

Relative to 4988ef53f7, jft_resize now coordinates table conversion.
jft_identify checks the PSP embedded form or verifies pool membership,
owner and length. It tail-calls jft_check_dos for a different segment.
DOS blocks remain growth-only and must match the owner and MCB extent.
jft_find_block accepts only block boundaries inside the pool. Subtraction
underflow is rejected before the walk. Only verified arena tables may
shrink. Scan the exact discarded tail with REPE SCASB, restore ES before
testing ZF, and share the length update with growth inside spare capacity.

For replacement, copy the old count from the PSP and fill just the added
tail. BP holds the candidate through the register-saving DOS release call.
On error free only that candidate. Keep jft_busy, old DOS segment and old
pool offset. Removed the desired length, old length and new block scratch
words. The three callers consume AX and CF. CMP AX,1 followed by CMC sets
carry for any unsigned nonzero error. IF and DF still come from POPF.

## Comparison

Use the [S2 method](t498-s2-baseline.md) on the final compat95.lst.
Boundaries are the next global routine, with jft_find_block ending the
last interval. Calls count as returning and the external DOS validation
tail jump counts as a local exit.

| Routine | Reachable nodes with exit | Edges | M |
| --- | ---: | ---: | ---: |
| Previous jft_resize | 200 | 233 | 35 |
| jft_resize | 134 | 147 | 15 |
| jft_identify | 32 | 40 | 10 |
| jft_check_dos | 30 | 38 | 10 |

Decision sum M − 1 falls from 34 to 32. SYS falls from 13193 to 13113
bytes. resident_end falls from 0x2ED0 to 0x2E80, saving 80 resident bytes.
The extra near call adds two stack bytes on validation, including the nested
pool lookup. It returns before allocation and DOS release. The deepest
register-saving release path is unchanged. No DOS callback layout changed.

## Verification

- Added six invalid arena offsets and all twelve possible live discarded
  positions for a 36 to 24 shrink to jft-machine-test.c. These check AX,
  carry, PSP stability and block identity where applicable. Existing cases
  cover failure rollback, pool reuse, 40 token cycles and DOS block release.
- node test/addon/verify-units.mjs --output-root build/t498-s3-final
  passed 33 groups (2 ms preparation, 40732 build, 45089 execution, 85823
  total). An earlier intermediate build also passed all 33.
- Repeated the [DOS migration command](t498-s2-baseline.md) in t498-jft2
  with the final image. Phase 4, zero failures, 25 opens and 25 closes,
  old owner cleared, embedded table restored, test stage removed.
- The publisher rejected a two-file transaction before writing because
  its manifest covers all members. Staged the generated COMPAT95 candidate
  entry and build hash with every other original hash-checked member.
  Published via tools/build/PublishTransaction.cmake in this worktree only.
  Only jft.asm and compat95.sys hashes changed in the manifest. SYS SHA-256
  B0A7AFCAF488BB5F876307FF4B7510707394095B35C33C0131110DFC105A2FE5.

## Process lifetime exercise

Run `node test/integration/lfncmp95/verify-jft-lifecycle.mjs --installed-root O:/W98C --package-root build/t498-runtime/WINNT --lfn-addon-root assets/release --compat-driver assets/release/compat95.sys --output-root build/t498-lifetime`.
Change the output for each fresh trial. For the control, extract
4988ef53f7:assets/release/compat95.sys into build, verify the SHA-256 from
S2 and pass that file to --compat-driver. No delay or assertion change in
the guest loop. The same witness was used throughout
(808EEB3DD1242BC42401FB62E197726197AF8AE032C54A656BDB40E590F7A440).
The x86 witness linker warned LNK4241 for 4.0. Its real guest execution
produced the recorded receipts.

The first W98C candidate completed two child waits. Only the first child
passed all checks (28 opens). The next exit status was 1 and JFTSTEP.BIN
had zero bytes. The third iteration stopped at DeleteFileA with sharing
violation 32 (stage 1, index 2). JFTDONE.BIN SHA-256
61074BADB5DDF542FE15B95FDDE12C0FFEC225580AF044527E586920328E63AA.
The earlier [intermittent stress observation](t495-s5-version710.md)
reported error 37, which cannot explain this failure by itself.

Successful trials require 80 children, 2240 opens, normal and forced exit
codes 37 and 42, all 28 output words correct and zero exit or file errors.
For O:/W95C the two matching S2 display frames were confirmed and dismissed
with Enter then Escape in the test copy. The same extended machine fixture
also passed against the old jft.asm assembled using the S2 source and
against the new payload.

| Profile and order | SYS | Result | JFTDONE SHA-256 |
| --- | --- | --- | --- |
| W98C 1 | new | Failed, see above | 61074BADB5DDF542FE15B95FDDE12C0FFEC225580AF044527E586920328E63AA |
| W98C 2 | old | Passed | 69D324D7EA5AAB1D8591AE3813374EAB2979718EB3127E8DF72C156ED1E5E8D2 |
| W95C | new | Passed | 63173C56F58A9E6ECDDB9B2183A5C33E71E8A3D065B620B540A8E3DF4C88D841 |
| W98C 3 | new | Passed | 260B8726C6B33E65C80F69925D766CBF6D9DA39209085CF3D16C34FA789E7E4E |
| W98C 4 | old | Passed | 8CE3F7799D5C052171AD48FD8EC0B4D5270FD3F81070755E6B2FBDDC7AC7F5D9 |
| W98C 5 | new | Passed | EB0AA45FBD0D76E47FCCA5A7A08C57EB5208DDA42B964E5BF1DE03B796E0F385 |

All six runtime stages were removed. The four protected source file hashes
matched on each trial. The Win98 sharing failure remains unexplained.
Two successful repeats of the same candidate do not establish its cause
or exclude a regression. Retain this as an S3 investigation before final
acceptance. No Windows Me stress run, fresh install or normal shutdown
claim. All trials used the same S2 host. Main advanced independently to
96dd487637 during testing. A future rebase must revalidate changed host
inputs. No main or user installation publication.
