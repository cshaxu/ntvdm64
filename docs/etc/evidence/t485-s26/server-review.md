# S26 file88: kernel/server.c

P41 whole-file source review. Final cached build, dual publication and targeted runtime verification passed; see [receipt](p41-result.json).
Residuals remain pending owner disposition; source review is not approval.

Pinned XP SP1 blob508bcc9ca7b813e1a8235d98ecf5ae09ccf37eff,
SHA25677e3da74ef8db132ef17ec024fc72679a6d9a387d1f30b5aa48947dde9cc4ed5.
Entry17nonerror points/2556lines ->14points/2298lines, net-3points/-258lines. Raw19points/2310lines;5original exclusion bodies,0unresolved masks.

## Restoration and exact bindings

Restored the original unused-dispatch function, both complete DBG blocks,
_TextOutW, DBCS/IMM/CTFIME/Middle-East queries, original declarations and harmless
ROUND_UP_TO_PAGES/CALC_DELTA macros. No new exclusion condition was invented.
Five existing original exclusion bodies retain their original scope and extent;
redundant line resets were removed. Kept source diagnostic mapping is checked.

Full original alloc_text restoration first failed at the missing
InitCreateUserCrit declaration (C2157). Restoring that original prototype next
to the existing declarations makes the complete pragma group compile. It is
not a reason to retain the whole omission. User-mode INIT section lifetime is
retained by the linker; no discard directive was introduced.

w32err.h supplies the original retail assertion definitions. The existing B
interface maps GreExtTextOutW directly to public ExtTextOutW with the same
arguments. NLS imports resolve to existing NTDLL providers, confirmed with
forced retention of all four initial restored function symbols, not just an
optimized link that can discard them. The IMM query reuses the existing C
FastGetProfileDwordW algorithm; B now opens original PMAP_IMM(32), machine
CurrentVersion/IMM, read-only and in the native registry view. No global input
state, new dispatcher or copied query algorithm is introduced.

## Header, storage and declarations

The original precomp.h is the Win32k kernel umbrella, with native kernel
objects required by the omitted units below. The finite original-layout
message view is included through B; it does not expose the host's live kernel
objects. szUSER32 must remain renamed: client/clglobal.c also defines the
mutable WCHAR symbol, while this file defines the original const array.
Unifying them would remove const/storage ownership rather than restore both.
Original constants and all message/format/control arrays remain intact.

The C-owned SHAREDINFO and reset function remain: InitMessageTables allocates
multiple bitmaps, and a failed later allocation/atom registration must release
all earlier allocations before INIT_ONCE retries. B stores a typed provider
and owns once-publication, never dereferences SHAREDINFO. F binds the C provider;
B calls its existing narrow initialize/merge/reset callbacks. The reset is only
before successful publication, so no reader races with freed bitmap storage.
The original kernel's boot-lifetime shared heap cannot supply this user-process
failure lifetime. Existing fault-injection fixture covers all13 allocations,
registration failure and retry; these tests must be rerun on the final source.

The five WRAPPFN instantiations (XP778-782) require kernel SBWND/PWND and
xxxSBWndProc/MenuWindowProc/DesktopWndProc/RealDefWindowProc/SwitchWndProc.
These are the kernel dispatcher, not the client/native HWND callbacks. Keeping
the harmless original WRAPPFN macro does not import those unavailable owners.

## Complete original function inventory

39 explicit functions plus5 macro-generated wrappers were reviewed. Each
omitted unit has a concrete ownership or ABI reason below, not merely lack of
product callers. Original declarations and macros are assessed separately.

| XP unit and lines | Disposition and evidence |
| --- | --- |
| xxxWrapSendMessageCallback:784-834 | Uses native PWND locks (TL/ThreadLockAlways), probes SNDMSGCALLBACK and invokes the kernel xxxSendMessageCallback owner. Public HWND callbacks do not accept PWND or its lock lifetime. |
| xxxWrapSendNotifyMessage:836-864 | Locks PWND across the kernel asynchronous notification owner; neither the public HWND transport nor finite window views own that kernel lock. |
| xxxWrapSendMessage:866-882 | Calls kernel xxxSendMessageTimeout with PWND, not HWND. Its native timeout/dispatch ownership is outside the process-local message table. |
| xxxWrapSendMessageBSM:884-928 | Probes a private BROADCASTSYSTEMMSGPARAMS layout, checks psTcb privilege for cross-desktop recipients, and invokes kernel BSM. Replacing it with the public broadcast call would not preserve this contract. |
| xxxUnusedFunctionId:938-953 | Restored/retained complete original function. Selected native bindings and original inactive conditions are described above. |
| xxxWrapCallWindowProc:965-1003 | Resolves TYPE_CALLPROC through HMValidateHandleNoRip and dispatches ScSendMessage using native gpsi client procedure tables. Current scoped callproc aliases are not native kernel handle-manager entries. |
| VerifySyncOnlyMessages:1006-1042 | Restored/retained complete original function. Selected native bindings and original inactive conditions are described above. |
| InitWindowMsgTable:1060-1083 | Restored/retained complete original function. Selected native bindings and original inactive conditions are described above. |
| InitFunctionTables:1093-1165 | Writes native FNID/STOCID tables of kernel xxx procedures and exact SBWND/WND/MENUWND allocation sizes. Registering public native controls does not make those private kernel function pointers callable in this DLL. |
| InitMessageTables:1175-1198 | Restored/retained complete original function. Selected native bindings and original inactive conditions are described above. |
| InitOLEFormats:1212-1235 | Calls UserAddAtom with pinned global-atom semantics and assumes startup allocation yields consecutive OLE format IDs. Host OLE has already initialized its atom namespace; public registration cannot promise this startup ordering or kernel pin lifetime. |
| InitGlobalRIPFlags:1247-1290 | Restored/retained complete original function. Selected native bindings and original inactive conditions are described above. |
| _GetTextMetricsW:1309-1321 | Consumes private GreGetTextMetricsW/TMW_INTERNAL rather than public TEXTMETRIC alone. No current native GDI import accepts that internal output object. Replacing the function with GetTextMetricsW would be a different implementation; only the independent exact ExtTextOutW forwarding wrapper is restored. |
| _TextOutW:1323-1331 | Restored/retained complete original function. Selected native bindings and original inactive conditions are described above. |
| InitCreateSharedSection:1345-1425 | Creates/maps a session-space kernel section, a Rtl heap, global handle-entry storage and SERVERINFO; the local immutable message bitmap owner cannot replace the host USER section/handle table. |
| InitCreateUserCrit:1435-1521 | Allocates ERESOURCE and FAST_MUTEX in NonPagedPool for native RIT, device and USER ownership. A CRITICAL_SECTION substitution changes object ABI and systemwide lock ownership. |
| InitCreateObjectDirectory:1531-1574 | Creates the windowstation object-manager directory with permanent/kernel security state and deliberately retains a CSRSS-owned handle for remote sessions. This WOW DLL is not that session owner. |
| InitCreateUserSubsystem:1585-1658 | Parses CSRSS SharedSection configuration into global native desktop/noninteractive heap sizes using quota-pool storage. These values configure the kernel desktop heap, not a per-worker allocator; no second heap-policy owner is introduced. |
| CreateSetupNameArray:1673-1753 | Complete FastGetProfileValue dependency also accepts resource IDs and uses kernel RtlLoadStringOrError/message resources. P39 profile-review documents the failed complete-function restore and provider path. Do not crop the dependency to its string-only branch just for this caller. Original related externs and glpSetupPrograms declaration are restored independently. |
| InitMapSharedSection:1769-1848 | References an EPROCESS, attaches address space and maps the session section, translating SHAREDINFO pointers against actual shared heap bases. Local bitmap storage and public process HANDLEs cannot satisfy those object/address-space contracts. |
| InitLoadResources:1856-1944 | Mutates the authoritative native system metrics/cursor and primary monitor state from DISPLAYRESOURCE/gpDispInfo. The process-local SERVERINFO view is not allowed to initialize the host display/session. |
| GetCharDimensions:1958-2011 | Requires the private _GetTextMetricsW provider above and GreGetTextExtentW with GGTE_WIN3_EXTENT, plus gpsi system-font damage control. Existing client consumers use GdiGetCharDimensions; a second recreated kernel GDI path is not imported. |
| InitVideo:2021-2114 | Owns PMDEV device enumeration/creation, native display locks and GreUpdateSharedDevCaps/InitUserScreen. Process-local GDI DC operations cannot create or initialize that kernel display owner. |
| DrvDriverFailure:2116-2123 | Calls KeBugCheckEx for VIDEO_DRIVER_INIT_FAILURE. This is a kernel boot failure handler, not a user-process error path; no system-crash emulation or fake success provider is added. |
| BeginBootPhase:2133-2165 | Requires gSessionId==0 and submits PREFETCHER_INFORMATION boot progress through ZwSetSystemInformation. DLL initialization is not OS boot and cannot claim the console boot-phase identity; prefetch.h belongs to this omitted kernel bootstrap boundary. |
| UserInitialize:2176-2303 | Creates kernel/session events, native video and ETHREAD USER objects, CSRSS state and global resources. Native Windows already owns these; recovering a process-local table does not authorize repeating USER boot. |
| IsDBCSEnabledSystem:2312-2315 | Restored/retained complete original function. Selected native bindings and original inactive conditions are described above. |
| IsIMMEnabledSystem:2318-2328 | Restored/retained complete original function. Selected native bindings and original inactive conditions are described above. |
| IsCTFIMEEnabledSystem:2332-2342 | Restored/retained complete original function. Selected native bindings and original inactive conditions are described above. |
| IsMidEastEnabledSystem:2347-2356 | Restored/retained complete original function. Selected native bindings and original inactive conditions are described above. |
| SetupClassAtoms:2363-2454 | Pins system class/property atoms in native gpsi/global kernel storage and sets host session globals. The retained B RegisterWindowMessage(SHELLHOOK) is a public message-name operation, not equivalent to the whole kernel pinned-atom initializer. |
| Win32UserInitialize:2463-2743 | Bootstraps the actual Win32k section, security, lookasides, atom table, display/session metrics and kernel dispatch tables. Only its standalone immutable-message algorithm is reused, with native allocation and retry cleanup. |
| UserGetDesktopDC:2753-2817 | Uses ETHREAD/EPROCESS identity, native desktop PWND/HDEV and kernel DC ownership/clip rules. A public GetDC substitute cannot preserve the object-pointer validation and CSRSS/system-thread cases. |
| UserThreadCallout:2829-2921 | Runs at native ETHREAD creation/destruction; operates W32THREAD, kernel locks and GreCleanDC. Worker task callbacks do not own the host thread's Win32k object. |
| NtUserInitialize:2932-3000 | Checks the kernel USER build, can KeBugCheckEx, retains PsGetCurrentProcess as gpepCSRSS and grants native W32 process flags. The DLL is neither CSRSS nor the system's USER initialization service. |
| NtUserProcessConnect:3008-3091 | References an EPROCESS through ObReferenceObjectByHandle and maps native shared data with InitMapSharedSection before returning USERCONNECT. Existing process-local views cannot provide native kernel pointer relocation. |
| xxxUserProcessCallout:3099-3217 | Uses PW32PROCESS->Process, job ERESOURCE locks and native USER process/DC destruction. B task lifecycle projections are not this kernel process object and must not acquire or destroy it. |
| UserGetHDEV:3227-3237 | Returns gpDispInfo->hDev, the native kernel display device object. No public DC handle is interchangeable with HDEV; inventing a local display pointer would violate the boundary. |
| UserGlobalAtomTableCallout:3248-3333 | Walks ETHREAD/EPROCESS/EJOB/W32JOB and WINDOWSTATION under USER lock to return a restricted-job/global kernel atom-table pointer. Public atom APIs expose atom IDs, not this owned pointer. |

## Evidence limits

Build-owned first extraction and response-file spelling errors were corrected;
they are not evidence for retaining product differences. Initial candidate
compile and forced-symbol product link passed. They precede the final pragma,
IMM and declaration restoration, so they do not certify the final product.
Evidence is under build/t485-s26/p41; original guest files are unchanged.

## Final P41 verification

Cached full product compilation passed; the final package was published to
assets/release and O:/WINNT/SYSTEM32 with26 identical component hashes.
Its INIT section is0x60000020 (readable/executable, not discardable).
All3153 registered source hashes match;1746 original guest files are unchanged.
Five native cases pass: default messages, default-window bits, default state,
profile absence/failure and existing-key reads. The default-message case now
also invokes original text output, dispatch fallback and NLS/IMM predicates
against native GDI/code-page/registry observations. Real SOL Options passes.

The first fixture build exposed two consumer links missing profile/NTDLL
providers after whole functions were restored. Their explicit object/library
lists were corrected, with no product source/package change. The failed build
never ran stale tests; first logs remain in build/t485-s26/p41/first-*.
No Full rerun was performed; S26's final Full remains after99files.
