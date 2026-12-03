# S27 DIR73-77 first-principles read-only review

Fixed XP SP1 object a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Individual original blobs, raw hashes and actual ledger IDs are in result.json.
No production, test or shared governance files changed. No build, runtime test,
publication or commit performed. Parent owns cache and final acceptance.

| DIR | File | Before/after non-error points/lines | Disposition |
| --- | --- | --- | --- |
| 73 | base/inc/mouse_io.h | 2/6 -> 2/6 | Drawing-time address and painter identity |
| 74 | base/inc/sas.h | 1/2 -> 1/2 | Reserve actual original video-ROM extent |
| 75 | base/inc/sndblst.h | 1/1 -> 1/1 | Recognize existing DSP UART command/data boundary |
| 76 | base/inc/timeval.h | 1/2 -> 1/2 | Match original provider ABI, not modern CRT time_t |
| 77 | base/keymouse/keyba.c | 24/81 -> 24/81 | Input origin, independent read/EOI, controller response and CPU reset boundary |

Five completed files, 29 points/92 lines unchanged. All original error
conditions and line mappings remain unchanged. No new unconditional omission,
new exclusion, alternate queue, algorithm relocation or restoration candidate.
No fresh runtime pass is implied by these source conclusions.

## DIR73 mouse_io.h: X02240, X02241

The true obligation is to restore precisely the background overwritten when
drawing a software cursor. mouse_io.c saves a text cell after computing its
address using VID_ADDR, and four painter routines record their respective
background formats. Between drawing and erasing, guest video-page and mode
transitions can alter both the current page base and current mode. Original
saved position alone cannot recover those historical facts.

Actual consumers: software_text_cursor_display captures saved_text_address;
software_text_cursor_undisplay uses it; cursor_undisplay selects the saved kind
only after save_area_in_use is true, clears that validity bit, and invokes the
matching original restorer. The additions use existing per-instance mm_handle
ownership, not new global state. Their two access macros preserve original
instance conventions. Storing the facts elsewhere would move complexity, and
recomputing from current video state is not equivalent. The linked historical
actual-body page-transition control supports this reasoning but is not its
sole authority. See s23-mouse-interface-review.md for its precise mocked scope.

## DIR74 sas.h: X08279

Original rom.c::read_video_rom itself expands short video ROMs to 32 KiB and
updates their checksum/header, explicitly to protect C6000-C7FFF from V86
manager mappings. nt_umb.c::InitUMBList reserves [EGA_ROM_START,EGA_ROM_END)
and marks the next extent UMB_OWNER_NONE. Original V7VGA C5000 contradicts
the actual C0000-C7FFF ROM extent by declaring its tail allocatable RAM.
Retaining C8000 reconciles two original owners' size contracts; no changed
guest/media or conditional system-name special case is needed. Merely reducing
ROM length to fit the old reservation would revoke original ROM behavior.
One constant is the narrow fix. Prior 4244-assertion UMB evidence and W30
roundtrip are historical validation, not fresh executions by this agent.

## DIR75 sndblst.h: X08289

0x36 is the timestamp/polled UART DSP command, alongside original 0x34/0x35/
0x37 symbols. Actual nt_sbdsp.c::WriteCommandByte groups it with the other UART
commands and enters UnsupportedMidiUart. WriteData then discards unsupported
UART data instead of decoding each byte as a new DSP command until reset.
That distinction prevents MIDI data values from being interpreted as unrelated
DSP operations. It does NOT implement timestamped UART reception; this review
does not claim that capability. Removing only the symbol breaks the genuine
consumer, but that compiler fact is not the whole reason: removing the handling
would also lose this protocol framing. Replacing the symbol with a literal
moves the same knowledge and makes the existing command table less coherent.

## DIR76 timeval.h: X02297

Original nt_unix.c::host_time is `long host_time(long *tloc)`, ignores tloc and
returns a 32-bit tick-based quantity. Its implementation was inspected; this
is not the CRT time function. Modern UCRT time_t is 64-bit even for selected
x86 consumers. The original time_t prototype therefore conflicts with the
existing provider's real function type. A long/long* declaration preserves
that provider's ABI. Changing global CRT time selection or rewriting the
original provider affects unrelated code for no functional benefit. There is
no claim of a current CMOS runtime call. Previous actual-parameter C2371
control is corroborating ABI evidence; no fresh compile here.

## DIR77 keyba.c: point-by-point causal groups

### Host input identity across original buffers

- X02329 introduces the B-owned metadata/reset interfaces used below. Provider
  definitions were checked in compat/mvdm_keyboard_history.c and
  compat/mvdm_keyboard_reset.c, not assumed from header names.
- X02382 tags immediate internal responses as no user origin; X02383 tags
  ordinary enqueued scan bytes with the current raw-event origin.
- X02384 moves the tag when the original ring removes a byte and clears the
  slot; X02387 clears obsolete tags on original ring reset.
- X02416/X02421 tag scan-disabled held key-down/up entries.
- X02463 restores each held entry's origin during replay; X02464 clears it
  afterward so later internal events do not inherit a user origin.
- X02501 retains an origin while a translated break prefix waits for its
  trailing byte. X02475 attaches the translated origin to the output slot.
- X02391 exposes PendingKeyboardHistory over these original slots. Actual
  nt_event.c::CalcNumberOfUnusedKeyEvents selects this set before reset, and
  ReturnUnusedKeyEvents/GetHistoryKeyEvent return exact raw records/receipts.

Independent requirement: unused host input must be returned once, without
returning already consumed input or controller responses. One raw key can
produce multiple scan bytes and a prefix, and one ring includes both user
input and device responses. Byte count cannot reconstruct the identity set.
The B implementation deduplicates retained origins in the bounded original
history; it does not own a second scan-byte queue. Existing history locking
and original rings remain authoritative. Restoring these points without an
equivalent boundary loses information; moving equal tagging code to a shim
does not simplify it.

### Independent data-read and interrupt acknowledgement

- X02333 adds two facts for the same output slot: read60 and acknowledged IRQ.
- X02467 suppresses another IRQ after early EOI while its byte remains unread.
- X02471/X02472/X02473 preserve unread output at normal EOI; negative CallCount
  remains PIC reset/cancellation, not an ordinary acknowledgement.
- X02475 initializes both facts for a newly latched byte; X02508 resets them
  when the original KbdResume restarts hardware flow regulation.
- X02516 marks only port60 reads as consumed and advances through the existing
  continue_output path when EOI already happened. Status64 reads do not consume.

The original unconditional EOI output_full clear is not equivalent to an
actual data read. EOI is a PIC event and port60 read is a device event, with
no invariant requiring one order. Recorded Win95 VKD/VPICD evidence observed
the reverse order and loss of scan1C; actual source confirms where the
overwrite occurs. Two booleans add missing facts to one controller slot,
not a new scheduler/queue. bKbdEoiPending alone is false both before issue and
after acknowledgement; it cannot distinguish those stages. Existing status
bits are also modified by delayed-output visibility, not solely data reads.

- X02392/X02403 capture whether the pre-reset slot carried a user-origin IRQ,
  reset original device state, then cancel only that delayed/PIC IRQ through
  existing C providers registered in B. Otherwise a returned key's old IRQ
  can replay after handoff. Internal-response IRQs are not broadly cancelled.

### Controller replies and CCPU reset

- X02490 supplies input_port_val for command C0. Original branch sets valid
  without assigning the requested port value. The device command's meaning
  independently requires that value, not a stale local variable.
- X02498 publishes code_to_send into output_contents and status bit0 in the
  selected NTVDM response branch. Actual kbd_inb reads output_contents via
  KbdData; original flags alone cannot publish a direct response. The original
  comment itself requires the response at the next INB without generating IRQ.
- X02494 routes reset through original cpu_interrupt(CPU_HW_RESET,0).
  Selected CCPU c_main owns LOCAL cpu_interrupt_map and handles CPU_HW_RESET
  in its original exported interrupt operation. Restoring direct external
  mutation exposes a private selected-backend object, not original CCPU ABI.

All 24 remaining groups are covered above. Necessary line anchors accompany
these semantic adaptations; line-number drift is not a separate necessity
argument. No trivial original-code recovery was found inside these groups
without removing one of the demonstrated contracts or relocating complexity.

## Evidence reuse and next verification

Inspected actual providers and consumers, plus s23-keyba-review.md,
t485-h-repair/s10-p3-keyba.md, and
m0-t460-s3-keyboard-early-eoi-plan.md. Historical actual-object controller/PIC
tests and projected history tests have distinct scopes; neither is relabelled
as a new pass. Parent may reuse unchanged-source evidence under existing
rules. If the parent elects any later change, relevant coverage is cursor
page/mode restoration, UMB/ROM bounds, DSP MIDI command-state boundary,
actual-parameter header ABI, keyboard/PIC both orderings, and raw input return.
