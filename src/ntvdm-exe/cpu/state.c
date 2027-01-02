#include "cpu.h"

static const WHV_REGISTER_NAME ntvdm_exe_cpu_names[] = {
    WHvX64RegisterRax, WHvX64RegisterRcx, WHvX64RegisterRdx, WHvX64RegisterRbx,
    WHvX64RegisterRsp, WHvX64RegisterRbp, WHvX64RegisterRsi, WHvX64RegisterRdi,
    WHvX64RegisterRip, WHvX64RegisterRflags, WHvX64RegisterEs, WHvX64RegisterCs,
    WHvX64RegisterSs, WHvX64RegisterDs, WHvX64RegisterFs, WHvX64RegisterGs,
    WHvX64RegisterIdtr, WHvX64RegisterGdtr, WHvX64RegisterCr0, WHvX64RegisterLdtr,
    WHvX64RegisterTr, WHvX64RegisterCr3, WHvX64RegisterCr2
};
C_ASSERT(ARRAYSIZE(ntvdm_exe_cpu_names)==NTVDM_EXE_R_COUNT);

static void ntvdm_exe_cpu_segment(WHV_X64_SEGMENT_REGISTER *s, unsigned i)
{
    unsigned limit = !GET_PE() && i==CS_REG ? 65535 : GET_SR_LIMIT(i);
    if (GET_PE() && s->Selector==GET_SR_SELECTOR(i) && s->Base==GET_SR_BASE(i) &&
        s->Limit==limit && s->Default==GET_SR_AR_X(i) && s->Present) return;
    s->Selector=GET_SR_SELECTOR(i);
    s->Base=GET_SR_BASE(i);
    s->Limit=limit;
    unsigned type=i==CS_REG ? 8 | GET_SR_AR_R(i)<<1 | GET_SR_AR_C(i)<<2 :
        GET_SR_AR_W(i)<<1 | GET_SR_AR_E(i)<<2;
    s->Attributes=(UINT16)(GET_PE() ? 0x91 | type | GET_SR_AR_DPL(i)<<5 | (limit>0xfffff ? 0x8000 : 0)
                           : i==CS_REG ? 0x9b : 0x93);
    s->Default=!!GET_SR_AR_X(i);
    if (GET_PE() && !s->Selector && !GET_VM() && !GET_SR_AR_R(i) && i!=CS_REG) s->Attributes=0;
}

void ntvdm_exe_cpu_push(ntvdm_exe_cpu_image v)
{
    for (int i=0;i<8;i++) v[i].Reg64=CCPU_GR[i];
    v[NTVDM_EXE_R_IP].Reg64=GET_EIP();
    v[NTVDM_EXE_R_FLAGS].Reg64=c_getEFLAGS() | 2;
    for (int i=0;i<6;i++) ntvdm_exe_cpu_segment(&v[NTVDM_EXE_R_ES+i].Segment,i);
    /* A real-mode guest can issue LIDT before setting PE. Preserve that
       table across exits. Only initial entry and host DPMI transitions
       to real mode need the IVT instead of the cached protected IDT. */
    if (GET_PE()) {
        v[NTVDM_EXE_R_IDT].Table.Base=GET_IDT_BASE();
        v[NTVDM_EXE_R_IDT].Table.Limit=GET_IDT_LIMIT();
    } else if (!v[NTVDM_EXE_R_CR0].Reg32 || (v[NTVDM_EXE_R_CR0].Reg32 & 1)) {
        v[NTVDM_EXE_R_IDT].Table.Base=0;
        v[NTVDM_EXE_R_IDT].Table.Limit=1023;
    }
    v[NTVDM_EXE_R_GDT].Table.Base=GET_GDT_BASE();
    v[NTVDM_EXE_R_GDT].Table.Limit=GET_GDT_LIMIT();
    v[NTVDM_EXE_R_CR0].Reg64=CCPU_CR[0]|16;
    v[NTVDM_EXE_R_CR2].Reg64=CCPU_CR[2];
    v[NTVDM_EXE_R_CR3].Reg64=CCPU_CR[3];
    v[NTVDM_EXE_R_LDT].Segment=(WHV_X64_SEGMENT_REGISTER){GET_LDT_BASE(),GET_LDT_LIMIT(),GET_LDT_SELECTOR(),{.Attributes=0x82}};
    v[NTVDM_EXE_R_TR].Segment=(WHV_X64_SEGMENT_REGISTER){GET_TR_BASE(),GET_TR_LIMIT(),GET_TR_SELECTOR(),{.Attributes=(UINT16)(0x82|GET_TR_AR_SUPER())}};
    NTVDM_EXE_CHECK(WHvSetVirtualProcessorRegisters(NTVDM_EXE_VP,0,ntvdm_exe_cpu_names,NTVDM_EXE_R_COUNT,v));
}

void ntvdm_exe_cpu_pull(ntvdm_exe_cpu_image v)
{
    NTVDM_EXE_CHECK(WHvGetVirtualProcessorRegisters(NTVDM_EXE_VP,0,ntvdm_exe_cpu_names,NTVDM_EXE_R_COUNT,v));
    for (int i=0;i<8;i++) CCPU_GR[i]=v[i].Reg32;
    SET_EIP(v[NTVDM_EXE_R_IP].Reg32);
    SET_CPL(0);
    c_setEFLAGS(v[NTVDM_EXE_R_FLAGS].Reg32);
    SET_IF((v[NTVDM_EXE_R_FLAGS].Reg32>>9)&1);
    SET_VM((v[NTVDM_EXE_R_FLAGS].Reg32>>17)&1);
    for (int i=0;i<6;i++) {
        WHV_X64_SEGMENT_REGISTER *s=&v[NTVDM_EXE_R_ES+i].Segment;
        SET_SR_SELECTOR(i,s->Selector);
        SET_SR_BASE(i,(IU32)s->Base);
        SET_SR_LIMIT(i,s->Limit);
        SET_SR_AR_X(i,s->Default);
        SET_SR_AR_DPL(i,s->DescriptorPrivilegeLevel);
        SET_SR_AR_R(i,s->Present && (!(s->SegmentType&8)||(s->SegmentType&2)));
        SET_SR_AR_W(i,(s->SegmentType&10)==2);
        SET_SR_AR_C(i,(s->SegmentType&12)==12);
        SET_SR_AR_E(i,(s->SegmentType&12)==4);
    }
    CCPU_CR[0]=v[NTVDM_EXE_R_CR0].Reg32;
    CCPU_CR[2]=v[NTVDM_EXE_R_CR2].Reg32;
    CCPU_CR[3]=v[NTVDM_EXE_R_CR3].Reg32;
    if (GET_PE()) { SET_IDT_BASE((IU32)v[NTVDM_EXE_R_IDT].Table.Base); SET_IDT_LIMIT(v[NTVDM_EXE_R_IDT].Table.Limit); }
    SET_GDT_BASE((IU32)v[NTVDM_EXE_R_GDT].Table.Base);
    SET_GDT_LIMIT(v[NTVDM_EXE_R_GDT].Table.Limit);
    SET_CPL(GET_PE()?v[NTVDM_EXE_R_SS].Segment.DescriptorPrivilegeLevel:0);
    SET_LDT_SELECTOR(v[NTVDM_EXE_R_LDT].Segment.Selector);
    SET_LDT_BASE((IU32)v[NTVDM_EXE_R_LDT].Segment.Base);
    SET_LDT_LIMIT(v[NTVDM_EXE_R_LDT].Segment.Limit);
    SET_TR_SELECTOR(v[NTVDM_EXE_R_TR].Segment.Selector);
    SET_TR_BASE((IU32)v[NTVDM_EXE_R_TR].Segment.Base);
    SET_TR_LIMIT(v[NTVDM_EXE_R_TR].Segment.Limit);
    /* Like CPU40 LTR, cache the busy type. WHP can report type 1 for a
       loaded 286 TSS. CPU40 otherwise reads SS0 at the 386 offset. */
    SET_TR_AR_SUPER(v[NTVDM_EXE_R_TR].Segment.SegmentType | 2);
}
