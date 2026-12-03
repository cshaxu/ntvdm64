# S27 P19 DIR113-132 review and repair

Two production files change. In sim32, restore X06131's unconditional original
overwrite notification. setup_vga_globals binds the provider before VDD/guest
entry, and no running teardown clears that slot. A fixture calling before
binding was not a supported production contract. Keep all post-binding RAM,
scratch pairing and failure assertions; remove only the premature duplicate.

In nt_sbmxr, original guest mixer writes can set either level to zero. The
local composite-gain expression underflowed and could make zero louder than
level1. Check zero before subtraction; all21 nonzero combinations retain exact
results. No extra state, function or diff scale.32 register combinations,
reserved-bit masking, monotonicity and independent speaker-off/on pass through
the actual mixer object and instrumented DSP PCM gain consumer.

## Complete-file results

|DIR|File|Current points/lines|Change points/lines|Evidence|
|---|---|---:|---:|---|
|113|src/mvdm-host/softpc.new/host/src/nt_mouse.c|7/61|0/0|[Review](p19-dir113-117.md)|
|114|src/mvdm-host/softpc.new/host/src/nt_msscs.c|5/83|0/0|[Review](p19-dir113-117.md)|
|115|src/mvdm-host/softpc.new/host/src/nt_pif.c|5/17|0/0|[Review](p19-dir113-117.md)|
|116|src/mvdm-host/softpc.new/host/src/nt_reset.c|2/4|0/0|[Review](p19-dir113-117.md)|
|117|src/mvdm-host/softpc.new/host/src/nt_rez.c|1/4|0/0|[Review](p19-dir113-117.md)|
|118|src/mvdm-host/softpc.new/host/src/nt_rflop.c|3/6|0/0|[Review](p19-dir118-122.md)|
|119|src/mvdm-host/softpc.new/host/src/nt_sbdsp.c|37/542|0/0|[Review](p19-dir118-122.md)|
|120|src/mvdm-host/softpc.new/host/src/nt_sbfm.c|3/6|0/0|[Review](p19-dir118-122.md)|
|121|src/mvdm-host/softpc.new/host/src/nt_sbmid.c|1/4|0/0|[Review](p19-dir118-122.md)|
|122|src/mvdm-host/softpc.new/host/src/nt_sbmxr.c|4/14|0/0|[Review](p19-dir118-122.md)|
|123|src/mvdm-host/softpc.new/host/src/nt_unix.c|1/2|0/0|[Review](p19-dir123-127.md)|
|124|src/mvdm-host/softpc.new/host/src/nt_vga.c|2/11|0/0|[Review](p19-dir123-127.md)|
|125|src/mvdm-host/softpc.new/host/src/sim32.c|12/36|-1/-2|[Review](p19-dir123-127.md)|
|126|src/mvdm-host/softpc.new/host/src/stubs.c|3/6|0/0|[Review](p19-dir123-127.md)|
|127|src/mvdm-host/softpc.new/obj.vdm/ntvdm.c|4/8|0/0|[Review](p19-dir123-127.md)|
|128|src/mvdm-host/vdd/mscdex/vdd/vcdex.c|1/2|0/0|[Review](p19-dir128-132.md)|
|129|src/mvdm-host/vdmredir/vrica.h|1/2|0/0|[Review](p19-dir128-132.md)|
|130|src/mvdm-host/vdmredir/vrnetapi.c|14/60|0/0|[Review](p19-dir128-132.md)|
|131|src/mvdm-host/vdmredir/vrnmpipe.c|9/50|0/0|[Review](p19-dir128-132.md)|
|132|src/mvdm-host/vdmredir/vrremote.c|2/14|0/0|[Review](p19-dir128-132.md)|

The linked reports preserve investigation-stage status; this final record
supplies execution outcomes. Raw XP originals, candidate hashes and diffs are
under build/t485-s27/parallel-dir113-132 group directories. Original#error
and diagnostic mapping remain; no added exclusions. No guest rebuild/change.
Five manifest labels are corrected to existing mvdm-guest/bin86 files after
exact SHA checks; archive bytes and members unchanged.

Cached full build0; dual26hashes; four native fixtures0; real DOS delayedIRQ/DMA
audio and WOW rendered500/1000Hz, completion, MIDI/MCI lifecycle checks pass.
Guest verifier71 archive/host identities passes (configuration explicitly
excluded). Native test map resolves MixerDataWrite/MixerGetVoiceGain to the
real nt_sbmxr object, SbApplyMixer to instrumented production DSP.
Evidence: build/t485-s27/p19; [receipt](p19-result.json).

Review132/237files,930/1809initial points;105files remain. Global1407:
871byte-identical,1178nonerror-identical,229different,1734points/32920lines.
Cumulative net-75points/-176lines. Eight production files since P15 Full33/33;
no Full repeat. Guest1746 exact. Residual gain point stays pending; source
review and passing tests do not imply new retention approval.
