/* C-owned USER class assembly: reuse original layouts for the retained tables.
 * Consumed by classc.c only; not a B translation-unit interface. */
#include "compat/include/control-client/precomp.h"
#include "sxstypes.h"
UINT WINAPI wow_class_client_atom_name(ATOM, PUNICODE_STRING);
#define NtUserGetAtomName wow_class_client_atom_name

/* Original class icon/cursor query returns the native class handle. */
#define SFI_GETCLASSICOCUR GetClassLongPtrW

/* XP windows/published/winuser.w:1761,2862-2897: internal class constants
 * omitted from the public Windows SDK, used by original _GetClassData. */
#define GCLP_WOWWORDS (-27)
#define CS_KEYCVTWINDOW 0x0004
#define CS_OEMCHARS 0x0010
#define CS_NOKEYCVT 0x0100
#define CS_VALID (CS_VREDRAW | CS_HREDRAW | CS_KEYCVTWINDOW | CS_DBLCLKS | \
    CS_OEMCHARS | CS_OWNDC | CS_CLASSDC | CS_PARENTDC | CS_NOKEYCVT | \
    CS_NOCLOSE | CS_SAVEBITS | CS_BYTEALIGNCLIENT | CS_BYTEALIGNWINDOW | \
    CS_GLOBALCLASS | CS_DROPSHADOW | CS_IME)
