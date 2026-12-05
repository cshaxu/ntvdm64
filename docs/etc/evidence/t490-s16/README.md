# T490 S16 Run16 and Win95 Setup

Run16 supports --wait as its only leading launcher option. Other unquoted
leading -- options are rejected; target arguments remain untouched. The
project-added guest-path query, its x86/x64 build wiring and dedicated test
were removed. Worker guest-drive mapping remains linked. The 23-case parser
fixture passed; actual final Run16 rejected the former query with error87.

Win95 Setup retains the S15 host-directory prompt and installed PATCH workflow.
The owner-specific example was removed from the script and documentation.
The actual PIF/INI script fixture passed four host target cases on a copy.
The media SETUP.CMD and assets/release/win95-setup.zip were updated. No original
guest binary or mirror code was changed; mirror delta0 points/0 lines.

Cached full build and publication of13 host images to both approved locations
passed, with26 matching hashes. Package identity is
0AB60695-0C22-431D-8282-ED8140AB203D. Full35/35 passed across the first run
and a same-package retry of failed/unexecuted gates only. Win95 MIDI first
failed by runtime observer timeout; the actual retry passed, and both records
remain under build/t490-s16. This does not establish the timeout's root cause.
The four pre-existing performance documents and index were reviewed as
supporting evidence and plans, not new task admission. [Receipt](result.json).
