#include "cpu.h"

static BOOL ntvdm_exe_cpu_batch_started;

int ntvdm_exe_cpu_batch(long *budget)
{
    IU32 ip=GET_EIP(), address=GET_CS_BASE()+ip;
    if (*budget<=1 || cpu_interrupt_map || c_cpu_q_ev_get_count()==1 || ip>65520 || address>=0x9fff0) return 0;
    const BYTE *op=CCPU_M+address;
    switch (op[0]) {
    case 0xf3: if ((op[1]!=0xae && op[1]!=0xaf) || GET_DI()==65535) return 0; break;
    case 0x66: if (op[1]!=0xad || GET_SI()>65532) return 0; break;
    case 0xaa: case 0xab: case 0xac: case 0xad: case 0xa4: case 0xa5:
        if (GET_DI()==65535 || GET_SI()==65535) return 0;
        break;
    case 0x85: case 0x88: case 0x89: case 0x8a: case 0x8b: if (op[1]<192) return 0; break;
    case 0x74: case 0x75: case 0xe2: case 0x90: case 0xeb: break;
    default: return 0;
    }
    --*budget;
    ntvdm_exe_cpu_batch_started=TRUE;
    return 1;
}

static BOOL ntvdm_exe_cpu_translated(UINT32 va, WHV_TRANSLATE_GVA_FLAGS access, UINT64 *pa)
{
    WHV_TRANSLATE_GVA_RESULT result;
    return SUCCEEDED(WHvTranslateGva(NTVDM_EXE_VP,0,va,access,&result,pa)) && !result.ResultCode;
}

/* Batch only LODSD, STOSB, LOOP within a single translated page per operand. */
static BOOL ntvdm_exe_cpu_plane(WHV_RUN_VP_EXIT_CONTEXT *exit, ntvdm_exe_cpu_image v)
{
    WHV_MEMORY_ACCESS_CONTEXT *mem=&exit->MemoryAccess;
    WHV_X64_SEGMENT_REGISTER cs=v[NTVDM_EXE_R_CS].Segment, ds=v[NTVDM_EXE_R_DS].Segment, es=v[NTVDM_EXE_R_ES].Segment;
    UINT32 mask=cs.Default?~0u:65535, prefix=cs.Default?1:2;
    UINT32 count=v[NTVDM_EXE_R_CX].Reg32&mask, si=v[NTVDM_EXE_R_SI].Reg32&mask, di=v[NTVDM_EXE_R_DI].Reg32&mask;
    UINT32 ip=v[NTVDM_EXE_R_IP].Reg32, pc=(UINT32)cs.Base+ip, src=(UINT32)ds.Base+si, dst=(UINT32)es.Base+di;
    if (count<2 || ip<prefix || cs.Limit<3 || ip>min(mask,cs.Limit)-3 || (pc&4095)<prefix || (pc&4095)>4093 ||
        !ds.Present || !es.Present || (ds.SegmentType&12) || (es.SegmentType&14)!=2 || (v[NTVDM_EXE_R_FLAGS].Reg32&0x70500) ||
        di>es.Limit || si>ds.Limit || exit->VpContext.ExecutionState.InterruptShadow) return FALSE;
    UINT64 code, ram, physical;
    if (mem->AccessInfo.GvaValid ? dst!=mem->Gva :
        !ntvdm_exe_cpu_translated(dst,WHvTranslateGvaFlagValidateWrite,&physical) || physical!=mem->Gpa) return FALSE;
    if (!ntvdm_exe_cpu_translated(pc,WHvTranslateGvaFlagValidateExecute,&code) || code<prefix || code+3>Length_of_M_area ||
        (ntvdm_exe_cpu_wrap && code>=0x100000 && code<0x110000)) return FALSE;
    const BYTE *op=CCPU_M+code;
    if (op[-1]!=0xad || (!cs.Default && op[-2]!=0x66) || op[0]!=0xaa || op[1]!=0xe2 || op[2]!=253-prefix) return FALSE;
    if ((src&4095)>4092 || !ntvdm_exe_cpu_translated(src,WHvTranslateGvaFlagValidateRead|WHvTranslateGvaFlagSetPageTableBits,&ram) ||
        ram+4>Length_of_M_area || (ntvdm_exe_cpu_wrap && ram>=0x100000 && ram<0x110000) ||
        (ram>=0xa0000 && ram<0xc0000)) return FALSE;
    UINT32 n=0, ax=v[NTVDM_EXE_R_AX].Reg32;
    do {
        phy_w8((IU32)mem->Gpa+n,(IU8)ax);
        n++;
        if (n==count || n==64 || cpu_interrupt_map || n>=4096-(mem->Gpa&4095) ||
            n>min(mask,es.Limit)-di || n*4>4096-(src&4095) || n*4-1>min(mask,ds.Limit)-si) break;
        memcpy(&ax,CCPU_M+ram+4*(n-1),4);
    } while (TRUE);
    v[NTVDM_EXE_R_AX].Reg64=ax;
    v[NTVDM_EXE_R_CX].Reg32-=n;
    v[NTVDM_EXE_R_DI].Reg32=(v[NTVDM_EXE_R_DI].Reg32&~mask)|((di+n)&mask);
    v[NTVDM_EXE_R_SI].Reg32=(v[NTVDM_EXE_R_SI].Reg32&~mask)|((si+4*(n-1))&mask);
    v[NTVDM_EXE_R_IP].Reg32=n==count?ip+3:ip-prefix;
    return TRUE;
}

void ntvdm_exe_cpu_video(WHV_RUN_VP_EXIT_CONTEXT *e, ntvdm_exe_cpu_image v, void (*interpret)(long))
{
    WHV_MEMORY_ACCESS_CONTEXT *m=&e->MemoryAccess;
    if (!cpu_interrupt_map && m->Gpa>=0xa0000 && m->Gpa<0xc0000) {
        if (GET_PE() && m->AccessInfo.AccessType==WHvMemoryAccessWrite && ntvdm_exe_cpu_plane(e,v)) {
            SET_EAX(v[NTVDM_EXE_R_AX].Reg32); SET_ECX(v[NTVDM_EXE_R_CX].Reg32); SET_ESI(v[NTVDM_EXE_R_SI].Reg32);
            SET_EDI(v[NTVDM_EXE_R_DI].Reg32); SET_EIP(v[NTVDM_EXE_R_IP].Reg32);
            return;
        }
        if (!GET_PE() && !(e->VpContext.Rflags&0x10100) && !GET_SR_AR_X(CS_REG)) {
            ntvdm_exe_cpu_batch_started=FALSE;
            interpret(97);
            if (ntvdm_exe_cpu_batch_started) return;
        }
    }
    NTVDM_EXE_CHECK(lib_win32_whp_emulate(&ntvdm_exe_cpu_machine,e));
    ntvdm_exe_cpu_pull(v);
}
