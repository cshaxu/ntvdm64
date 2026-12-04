# T487 A15 — final-package painting acceptance

Question: do SOL Options, WINMINE Custom and Best Scores actually finish
painting complete controls after integration? Process exit alone is insufficient.

Input: published package BAB976BD-60C6-4DEA-B309-CCA6B2F07700; existing
`test/integration/wow-performance` timeline observer and menu replay. Each run
owns a fresh package identity, worker and desktop, and cleans them afterward.
No guest binary, product code or production build changed during these checks.

## Observations

SOL Options and Custom each passed three private-desktop rounds. SOL's three
final BMP files are byte-identical, SHA256
FC656634687582361C849B53656ADE76FBCDFF93405A78D017610EDDBACA0D12.
They show all 13 controls, group labels and OK/Cancel. Custom's final frames
are likewise identical and show all eight controls, Height16, Width30,
Mines99 and OK. Frames and traces are under build/t487/p1/painting.

Initial Best Scores interaction passed, but its first final private-desktop
frame was incomplete. A build-owned diagnostic captured both a retained DC
and a fresh DC without requesting redraw, WM_PRINT or UpdateWindow; both
could show extraneous circular desktop imagery. This did not prove an A15
regression or a stale-DC defect. No speculative product fix was made.
The owner identified the screen saver and returned to the desktop. Before
that action the native input-desktop preflight returned error5; after it,
the unchanged original visible test reported input-desktop=1, error0.
The intermediate ordinary-desktop diagnostic did not require an input-desktop
handle because it used owned-PID messages, but it is not the final acceptance.

The original visible test was then rerun only for the affected Best Scores
case, with a fresh `desktop-restored3` tag. All three rounds passed menu open,
12 visible controls, modal close, parent recovery and process exit0. Actual
screen frames show the full title, three 999-seconds/Anonymous score rows,
Reset Scores and OK. All three final BMP files are byte-identical, SHA256
61FDE6953AD8F26C91AE8A6A6297B15B50648DE787E077D94E4710140B832124.

## Evidence and limits

- build/t487/p1/painting/acceptance-sol-final3
- build/t487/p1/painting/acceptance-custom-final3
- build/t487/p1/painting/acceptance-scores-final3: initial visually incomplete run
- build/t487/p1/capture-diagnostic: retained/fresh DC diagnostic, not product
- build/t487/p1/painting/acceptance-scores-screen3: intermediate diagnostic
- build/t487/p1/painting/acceptance-scores-desktop-restored3: final accepted retry

The affected pre-restoration frame is retained and excluded from acceptance.
Pixel equality plus direct inspection establishes complete final content, not
whole-application speedup. No Full replay was started because of this desktop
interference; the one admitted Full continued independently.
