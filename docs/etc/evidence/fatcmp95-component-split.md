# FATCMP95 component split

Local component restructuring, 2026-12-10. No original guest or host product
source is changed by this task. Unrelated LFN/TMRCMP98 work remains separate.

## Components and deployment

- `src/addon/win95-drv/fatcmp95-sys/fatcmp95.asm` owns the guest bridge and
  produces FATCMP95.SYS. Its eight-byte device name is FATCMP95.
- `src/addon/win95-drv/fatcmp95-dll/fatcmp95.c` owns the host disk view and
  produces the x86 FATCMP95.DLL. BOP58, FatInit/FatDispatch and request ABI
  remain unchanged. Disk semantics are unchanged; OEM/volume labels use the new name.
- Independent build targets are fatcmp95-sys and fatcmp95-dll; fatcmp95 builds
  the pair, fatcmp95-tests builds the native contract fixture.
- Build ownership, source/tool receipts, native and instruction tests, Full
  gate references, setup scripts and component documentation use the new names.
- win95-setup remains under tools. APPLY prepares media PATCH; SETUP prepares
  first-stage configuration and installed PATCH; WIN starts the installed
  system. Both phases use FATCMP95.SYS and the matching DLL search path.
- Publication retires the old FATADD pair. UNAPPLY retains old filenames only
  to clean old patch layouts. Existing installed systems were not modified.

## Verification

Passed targeted MSVC x86/NASM build, native provider unit tests, native
multi-volume/file-write/boot-session contracts, and actual SYS instruction
execution. The instruction fixture additionally checks the BOP registration
strings FATCMP95.DLL, FatInit and FatDispatch.

Passed first-stage setup profile tests, installed LFN profile tests, and
Win95 setup profile/FAT pair/media-recovery tests. These are script fixtures,
not a fresh Windows installation. Other-session TMRCMP98 outputs were not
available: the two installed-profile fixtures used explicitly non-executable
TMRCMP98 placeholder files in a private payload copy. FATCMP95 and other
available payloads were copied from release. No placeholder was published.

JavaScript syntax and documentation governance passed. CURRENT's pre-existing
size warning is unrelated. No full Windows runtime regression is claimed.
Local logs and fixture reports are under build/fatcmp95-split and build/fc95p2.

## Released pair

| File | SHA-256 |
| --- | --- |
| FATCMP95.SYS | CE85C01E65D25609118006A90C82B737ECD39A386179D716324819FF1EB3ACC3 |
| FATCMP95.DLL | D8AD8DC17400D0FA0D8F2F3FD0F69C966A152DCB970ABE3143094CBCB76821C7 |

The pair was published with PublishTransaction; only its two manifest entries
were then replaced, preserving unrelated manifest entries. The full-addon
transaction was not used because the shared manifest already contains another
session's not-yet-published TMRCMP98 entries. This is local publication of the
pair, not certification of the entire shared addon release. O:\WINNT and the
guest archive were not touched. No commit or push was made by this task.

## Final integration successor

The [interactive Setup audit](t495-s5-interactive-setup.md) supersedes the preliminary
verification limits above: actual released TMRCMP98 dependencies,603 units, isolated
DOS/Win95, both CAB media families and no-argument setup entrypoints were verified.
