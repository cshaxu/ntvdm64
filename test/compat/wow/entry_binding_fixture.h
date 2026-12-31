#include "../../../src/compat/wow/wow_thunk_provider_interface.h"
#include "../../../src/compat/wow/wow_common_dialog_callback_interface.h"

BOOLEAN WINAPI W32DllInitialize(PVOID,ULONG,PCONTEXT);
void WINAPI compat_wow_registry_binding_shutdown(void);

unsigned compat_wow_test_failure, compat_wow_test_steps;

static VOID WINAPI wow_original_thunk_capture(wow_thunk_mode *mode) { mode->who_called=TRUE; }
static VOID WINAPI wow_original_thunk_restore(const wow_thunk_mode *mode) { (void)mode; }
static VOID WINAPI wow_original_thunk_frame(struct _VDMFRAME *args,wow_thunk_frame *frame)
{ (void)args; frame->call=0; }

#define COMPAT_WOW_TEST_HOOK(name,id) \
    static UINT WINAPI name(HWND w,UINT m,WPARAM a,LPARAM b) \
    { (void)w; (void)m; (void)a; (void)b; return id; }
COMPAT_WOW_TEST_HOOK(WowOriginalDialogProc,1)
COMPAT_WOW_TEST_HOOK(WowOriginalPrintSetupDialogProc,2)
COMPAT_WOW_TEST_HOOK(WowOriginalFindReplaceDialogProc,3)

BOOL WINAPI compat_wow_thunk_bind(const compat_wow_thunk_provider *api)
{
    compat_wow_test_steps=10*compat_wow_test_steps+1;
    return compat_wow_test_failure!=1 && api && api->capture==wow_original_thunk_capture &&
        api->restore==wow_original_thunk_restore && api->frame==wow_original_thunk_frame;
}

BOOL WINAPI compat_wow_common_dialog_bind(const compat_wow_common_dialog_callbacks *hooks)
{
    compat_wow_test_steps=10*compat_wow_test_steps+2;
    return compat_wow_test_failure!=2 && hooks && hooks->dialog==WowOriginalDialogProc &&
        hooks->setup==WowOriginalPrintSetupDialogProc && hooks->find==WowOriginalFindReplaceDialogProc;
}
