# S23 P95 communication layout review

Ordered files414-415 are wow32/wucomm.c and wucomm.h. Inputs are raw XP SP1
objects8991b59ec06dcdb19ce08adcd32ba5199f8d4f97 and
f6b77b3671897057d4e2942c0eb53448582ccd87 from the fixed source repository.
Exact before/after hashes, original points and mapping checks are retained in
build/t485-s23/p95/wucomm.c-proof.json and wucomm.h-proof.json and the main census.

| File | Nonerror before | Nonerror after | Delta | Original nonblank mappings |
| --- | --- | --- | --- | --- |
| wucomm.c | 2points/2lines | 0/0 | -2/-2 | 2152 |
| wucomm.h | 1point/1line | 0/0 | -1/-1 | 254 |

The only nonexcluded changes were standalone line directives following
unsupported original DEBUG bodies. Restore original-length blank layout inside
those bodies while retaining their errors and original conditional frames.
Selected source tokens, comments and declarations are unchanged. No serial
thread, timeout, event, queue, ABI or provider behavior changes. No shim added.
X07217-X07219 are restored and delivered with P95 and not pending decisions.

Raw differences remain: wucomm.c4points/12lines becomes2/16; wucomm.h2/22
becomes4/32. Those raw increases are inside proved original DEBUG exclusions,
not a new code difference. The primary raw-byte-sensitive measurement after
excluding only those bodies is zero for each file. No newline normalization or
ignored line directive is used to obtain zero.

At this two-file audit point415/429 files were reviewed; both are now
delivered in P95 with file416. Initial7219/7321
points examined,102 unreviewed. Pending decisions remain1299. Local cumulative
reduction6007points/7705lines. Relative to P94, global nonerror-identical files
increase2 to1060; different files decrease2 to280. Population1340 and byte-exact
798 remain unchanged; primary residual2289points/39376lines. This intermediate two-file measurement precedes the completed P95 total.
The combined batch passed cached build, dual26 publication, Product8/8,
message transaction and actual SOL Options. [Receipt](s23-p95-result.json).
