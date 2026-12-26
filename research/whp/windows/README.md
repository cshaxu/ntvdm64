See [the P127–P132 Windows 9x results](p127/README.md) for the last matrix, including three timeouts.

# Dual-backend Windows qualification

See [P124 qualification and limits](p124/README.md), [measured results](p124/evidence.tsv) and [P126 W9XTIMER service observations](p126/README.md) for current independent experiments. The P109 failures below are historical.

# CPU_40_STYLE and WHP Windows qualification, private experiments P90–P110

**Partial only.** Not a release. The earlier dual backend is retained in cpu40-dual. The private checkout is at 0b767bd8e with its previous x64 prerequisites. The CPU and DEM translation units are generated in build. There is no tracked MVDM mirror edit in this experiment. Those generated adaptations are real code changes and still need an integration design. No user installation, production package or main worktree is updated.

Use the independent checkout and its existing x64 p34 graph and p57 video library. Scripts under p97 and p109 are snapshots for their matching build/pNN folders, not a standalone clean build. Use go.cmd from the checkout root, then the Python probes from the specific build folder. Do not run the two backends on the same service ID. Use separate test IDs and a private job per run. Never share an active scratch root. O:\W101, W203, W30, W31 and W95C/W98C/WMEC supply local installation copies. The 9x tests are for these existing installations with their PATCH files and guest C drive mapping, not original installation media or a new VDMBOOT deployment. P90 produced native x64 builds of three VDDs for scratch copies only. Their presence is not evidence of successful loading.

## VGA

The upstream reference was nxvm 035cf4e9c8 x86-core-whp/store.c and executor.c. No external code imported. P97 still selects WHP as the engine. A real-mode VGA fault can retire a bounded group of whitelisted instructions via the linked CCPU decoder and original SAS device operations, including a bounded REPE SCAS assist. Other accesses go through the Windows emulator API. No flat writable VGA alias is used. This is hybrid execution, not every instruction executed in hardware.

The mode 13h DOS probe writes 32,000 words twice and checks them with REPE SCASW. Three P94 runs took 4.943, 4.369 and 4.156 s. Three P97 runs took 1.106, 1.155 and 1.162 s. All returned 42. Timing includes launch and exit. The median ratio is 3.78x for this specific workload. Overwriting one word before comparison returns 73. P109 gave 42 and 73 in 1.086 and 1.061 s. These results neither cover planar VGA semantics nor measure desktop frame rates.

## Historical P109 matrix

P109 SHA256 C6030BE842CF8B15AD750503BDF5C17640445096D39C69294E2F56EF3488BAA4. All rows below use this WHP binary. P97 remains a separate reference build. Run verify.py --default, interactive.py input edit, bench.py and neg.py in sequence. Each Windows probe needs a fresh copy with no residual INI mapping or guest outputs.

|Probe|Actual evidence|
|---|---|
|DOS and DPMI16|COMMAND, DIR, BAT, COM and MZ checks passed. 1687h detected and 16-bit DPMI client returned 54.|
|Keyboard, mouse and EDIT|INT 16h / 33h test returned 39. EDIT accepted keyboard input, mouse menu, saved exact whptest plus CRLF, exit 0.|
|early-ui.py 101|Executive, End Session, fresh BACK, exit 0.|
|early-ui.py 203|Explicit WIN.COM MSDOS.EXE, Executive, End Session, fresh BACK, exit 0. Plain WIN.COM has not met this gate.|
|early-ui.py 30 R and 30 S|Real and standard modes produced BOOT, W31C with nonzero Program Manager handle, BACK and exit 0.|
|early-ui.py 31 S|Same receipts after acknowledging a known Sound Blaster driver error. Audio not qualified.|
|early-ui.py 30 3 and 31 3|Returned to DOS, codes 0 and 255 respectively. Neither produced a shell receipt.|
|nine.py 95 98 ME|All failed. No fresh witness. See below.|

The wrapper was corrected to aggregate failures and the saved witness gate requires the W31C prefix. Old runs without the aggregate check are evaluated by actual receipts. Diagnostic runs with PAUSE are deliberately excluded from exit validation. No Win3.2 installation was present among the test roots. No claim of full application, mouse, audio, graphics or stability coverage.

## Interrupt ordering

P108 captured PIC commands. On Me the first four vector 50h acknowledgements were followed by specific IRQ0 EOIs (port 20h value 60h). The fifth acknowledgement at FCB2:2FF7 had no matching EOI. The master ISR and IRR both contained IRQ0 and the queue grew. P109 checks WHvRegisterPendingEvent in addition to pending interruption and interrupt shadow before ica_intack. A pending #UD was observed at that same address. Waiting for it to be delivered before acknowledging the external interrupt allowed 192 vector 50h acknowledgements in the trace. This resolves the observed early stall in that run, not Me startup. P110 observed worker exit 0 and launcher exit 0 without BOOT or READY. The last captured frame was a splash screen. No synthetic EOI or guest instruction patch.

Win95 reported a protection error during VMSGD initialization in the VGA text buffer. Win98 hit #DE at 0028:C0375DC3, EAX=100000h, EDX=ECX=0, after sampling a timer around a 100000h iteration loop. The sample delta is zero. The cause of the zero interval still requires a clock source and delivery trace. P105 timer-based VP cancellation did not resolve this. P106 reported no frequency-cap support and P107 CPU cap returned 80070032h. No global host settings were changed.

## Independent direct PIF check

P109 direct-win.py starts WIN.COM as the PIF target without COMMAND or the LAUNCH batch. /3 left INSIGNIA and MLTITASK installed. 3.0 returned 0 and 3.1 returned 255, both without BOOT or READY. 3.1 /S with the enhanced drivers disabled still showed the Sound Blaster warning and then returned valid receipts. The False field immediately after the return code refers to the absent batch receipt and is expected for these direct launches.

The /B timing probe with C-only mapping was invalid because guest TEMP was inaccessible. The alternate screen.com probe captured no useful text after WIN returned (blank/FF). Its exit status cannot be used for WIN. Neither probe supplies a success receipt.

receipts.py reads the retained local build evidence, checks the P109 executable hash, regenerates runs.tsv and returns nonzero while audio or shell validation is incomplete. It does not run new guests. Keep the original traces with the private build, separate from the screenshots and receipt index.
