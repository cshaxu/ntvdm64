"""Keep the experimental x64 monitor layout out of the shipping XP ABI."""
from pathlib import Path


def vdm_header():
    here = Path(__file__).resolve().parent
    text = (here.parents[1] / "src/compat/xp-abi/vdm.h").read_text()
    first = text.index("struct _Vdm_Tib {")
    end = text.index("    ULONG IntelMSW;", first)
    text = text[:first] + (here / "monitor-fields.inc").read_text() + text[end:]
    return text.replace("#ifdef _M_IX86", "#if defined(_M_IX86) || (defined(_M_X64) && defined(MONITOR))", 1).replace(
        "#define FIXED_NTVDMSTATE_LINEAR 0x714u", "#ifdef _M_IX86\n#define FIXED_NTVDMSTATE_LINEAR 0x714u\n#endif"
    ).replace("C_ASSERT(sizeof(VDM_TIB)==1652);", "C_ASSERT(sizeof(VDM_TIB)==1652);\n#endif\n#if defined(_M_IX86) || (defined(_M_X64) && defined(MONITOR))")
