# S23 WOW precompiled-header review

File345, src/mvdm-host/wow32/precomp.h; XP SP1 blob
48928c788fa8d565405293dc4ca48ef2d0b628e0 at original relative path
Source/XPSP1/NT/base/mvdm/wow32/precomp.h. Two insertions,12lines total;
no#error exclusions. No production change in this review.
[Compile evidence](s23-precomp-proof.json).

## X06453: declaration and CPU boundary,6lines

Responsibility: compose original WOW with a software CPU and modern host APIs.
Original limitation: SDK _X86_ denotes the host compiler, while XP WOW's _X86_
selects native kernel VDM stacks. Current wow32.h original emulation branch uses
getSS/getSP and IntelMemoryBase. Removing undef selects the explicitly excluded
native branch and fails C1189. Do not change the common SDK architecture or
enable native V86 to erase this boundary.

The private provider header supplies historical GWL_WOWWORDS, LPHLP and
DROPFILESTRUCT absent from the modern public SDK. Actual wmdisp32 and wshell
fail without it. wgfont passes because it declares its font operation locally;
that one pass does not cover other consumers. Reintroducing the full historical
USER private header does not make modern USER objects share that layout.

wow_clipboard_epoch declares the retirement boundary called by wuclip after
successful OpenClipboard. Modern USER exposes a sequence number and owner;
compat/wow_clipboard_epoch.c compares them before invoking the original
W32EmptyClipboard callback, avoiding stale guest ownership after another process
replaces contents. Native USER does not maintain this project's guest aliases.
Removing the declaration yields C4013; removing the operation is not equivalent.

wow_paths declares package-directory and SYSTEM.INI-shadow operations used by
wkernel and wow32. Providers are compat/system_root.c and
compat/mvdm_softpc_firmware.c. Modern GetWindowsDirectory describes the host OS,
not the selected guest package. Actual wkernel loses two declarations without
this include. ntpsapi_wow32 supplies original ThreadBasicInformation ordinal0,
missing from the current public SDK enum; original wkman fails C2065 without it.

These are four narrow declarations and one CPU-selector boundary. The#line
maintains locations after them; it is not an independent retention rationale.
Replacing declarations by repeated local prototypes or an equivalent forced
header moves rather than reduces complexity. Existing direct B providers are
retained; no new provider, callback table, queue or state is introduced.

## X06454: USER/menu integration,6lines

wow_user_private_access maps original USER operations to the existing native /
guest procedure and window-word boundary. Native window words cannot hold the
original private WW layout; a guest16:16 callback is not a native WNDPROC.
compat/wow_user_private_access.c reads the bound guest target or native slot
and preserves that distinction. Actual wuwind loses its typed procedure and
GetWindowDC declarations without this include.

The menu binding uses the retained CreateMenuFromResource parser. Original
clmenu.c's MFT_OWNERDRAW/TIF_16BIT branch reads a DWORD guest payload instead of
a Unicode string. Modern LoadMenuIndirect on an ordinary host thread has no
such guest CLIENTINFO. compat/wow_private_user_compat.c delegates synchronously
to that retained parser; it does not duplicate parsing. Actual wumenu loses
the required declaration without the menu include. The undef replaces the SDK
generic-name mapping before defining the binding; the condition restricts this
to original thunk consumers, leaving adapter implementations able to call
native USER without recursion.

Keep these two minimal composition blocks pending owner decision. Moving their
contents to another header is not restoration. Compile evidence proves actual
declaration failures; source contracts above establish why the responsibilities
are not replaceable by unadapted host APIs. This is not new runtime acceptance
of every USER feature or approval of all transitive implementation details.

## Verification and progress

Copied actual production bodies, exact Ninja profiles, isolated output objects;
strict implicit-call/type diagnostics supplement normal product flags. Baseline
wkman and without-private wgfont pass; eight targeted removals fail as recorded.
Initial launcher path escaping failed before compiling; retained separately and
corrected. No guest changes, production build changes or runtime test claims.

File345 reviewed;343 delivered. Initial6459/7321 reviewed,862remaining.
Pending916,approved0. Global1340files,798byte-identical,1026nonerror-identical,
314different,2670points/39824lines. File delta0; P83 local-1/-1;
cumulative5625points/7255lines reduced. Delivery remains pending.

## P83 delivery

Cached full build0,dual26 hashes,Product8/8 and window-borrow,standard-class,
class-procedure passed. [Receipt](s23-p83-result.json) supersedes local delivery
status above.347/429 delivered; batch-9points/-14lines. Three residuals pending.
