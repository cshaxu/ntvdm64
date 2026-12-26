#include <vdm.h>
NTSTATUS whp_initial_context(HANDLE thread, WOW64_CONTEXT *c) {
    if(GetThreadId(thread)!=GetCurrentThreadId()) return STATUS_NOT_IMPLEMENTED;
    c->FloatSave.ControlWord=0x37f;
    c->FloatSave.TagWord=0xffff;
    c->Dr6=0xffff0ff0;
    c->Dr7=0x400;
    return 0;
}
// WHP handles guest BOP by exception exit. Use XP's no-fast-BOP result.
void GetFastBopEntryAddress(WOW64_CONTEXT *c) {
    c->Ebx &= 0xffff0000u;
    c->Edx &= 0xffff0000u;
    c->SegEs=0;
}
