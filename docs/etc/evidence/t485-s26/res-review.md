# File77: res.rc

Pinned XP blob7bb09bbd3738d83a1eaad30f9701adbec57ee574; original SHA256
29176f6e7d4a09f0c8ff734a230f817fb482732cbcef7199b1e5b81eea11bca7.
Nonerror4points/89lines ->3/13, delta-1/-76. No excluded branches.
Source review and scoped delivery verification complete; final receipt below.

Restore original usercli.h and winuserp.h includes. Existing RC-only resource
ABI supplies IDs whose original full header is not selected; extend that same
ABI with38 exact original OEM definitions, rather than introducing a resource
loader. Actual original include trial first lacked wingdip.h; adding the real
header search roots exposed STR_OK missing from the current usercli composition.
The existing resource ABI supplies this boundary. Missing search roots alone
were not used as retention evidence. tools/build/wow32/units.cmake now includes
the existing compat/private declaration roots for this actual RC producer.

Restore the complete original resource block140-211:41 unchanged XP image
materials,155476bytes, at their original relative paths. The imported-materials
manifest in build/t485-s26/p31 records every SHA256 and origin; the main file
register includes all41 exact files. They are resource dependencies, not41
additional reviewed entries in the frozen99-file worklist. No original guest
or winnt.zip is changed. No resource ID is renumbered.

X07853 shrinks from5 to2diff lines, using the original two includes plus the
existing RC ABI boundary. X07856 is entirely restored, not moved into another
source/shim. The symbols are exact declarations, not replicated behavior.
317 equal nonblank lines preserve original logical lines; original LF/EOF match.

Remaining X07854 removes USER32 common.ver because WOW32's own common.ver owns
VERSION:1. Restoring it produces CVT1100 duplicate VERSION:name1,language0409,
and LNK1123 when linked with the actual WOW32 resource object.
Remaining X07855 removes the original three low-ID strings. XP USER IDs2,13,14
share STRING block1 with WOW32's critical error strings. Restoring them produces
CVT1100 duplicate STRING:name1,language0409 plus LNK1123. Renumbering either
side would change original consumers; neither an unused-string assumption nor
a generic resource policy is the reason for the omission.

The restored image candidate compiles and links successfully with that same
WOW32 resource object. Final-source RC compilation also passes. Raw logs:
resource-compile/link, final-resource, strings-compile/link, version-compile/link
under build/t485-s26/p31. These targeted composition checks do not yet constitute
product delivery. Three remaining points stay pending owner retention decision.

Final P31 cached build0,dual26,controls42/42,real SOL Options and all41 restored
image loads pass; see [receipt](p31-result.json). Residual retention remains pending.

The added image probe initially used the wrong package path and then interpreted
RC decimal036 as C octal30. Both probe errors are recorded in the receipt; final
41/41 pass uses the published SYSTEM32/WOW32.DLL. No product change or full-suite
rerun was made during these retries. Existing controls42/42 and SOL were retained.
