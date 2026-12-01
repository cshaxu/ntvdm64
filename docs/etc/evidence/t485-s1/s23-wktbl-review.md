# S23 P87 wktbl.h

File371, point X06698. Fixed XP blob
`b41bceb948dd4f4ed2ae29f4c6063d5784a5771b`.

The only non-excluded difference was terminal `#line 24`, with no subsequent
code to map. It supplies no functional or integration behavior and is removed.
The original DEBUG_OR_WOWPROFILE conditional and its existing #error exclusion
remain. All17 selected original nonblank lines retain their diagnostic mapping;
selected tokens and the exclusion are unchanged.

Raw differences:2points/3lines to1point/2lines.
Non-error differences:1point/+1-0line to0points/0lines.
Current SHA256:9ff65d009815c7f64074958ee5a090724c201f0efe635da8ecf3c683336271cd.
Evidence: build/t485-s23/p87/wktbl.h-proof.json.

Local format-only restoration, not yet built, published or committed. It may
accumulate into the next complete-file batch. Delivered progress remains370/429;
reviewed371/429. Local global totals:1340files,798byte-identical,
1036nonerror-identical,304different,2558points/39689lines.
Cumulative local reduction5737points/7390lines; delivered5736/7389.

## P87 delivery

Cached full build0, dual26 hashes, three targeted suites and Full32/32 passed.
[Receipt](s23-p87-result.json) supersedes local delivery status above.
380/429 delivered; batch -60points/-53lines;119 residual initial points pending.
