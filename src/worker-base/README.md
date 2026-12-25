# Worker Base

NTVDM and NTVWM share two mechanisms. The channel opens a broker grant and
releases it only after local I/O has drained. Release refusal leaves ownership
unchanged. Neither worker can grant itself the frontend.

Input waits on broker controls and one replaceable source. The owner supplies
a dedicated writable stop event, quiesces callbacks before joining and keeps
the context and controls alive until destroy returns. Bind duplicates once.
The thread owns the active handle until it accepts a replacement or exits.
A wake requires acknowledgment after consumption. A fault grants no shutdown.

Each worker owns its launch policy and physical close. NTSRV authorizes
retirement. B provides the copied-frame publisher and transport. This library
has no dependency on frontend-base.
