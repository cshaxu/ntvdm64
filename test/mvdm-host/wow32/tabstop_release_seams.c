#include <windows.h>
static void mvdm_host_wow32_test_unexpected(void) { ExitProcess(91); }
int mvdm_host_wow32_test_seam_free_count;
void *mvdm_host_wow32_test_seam_expected_free;
void *__stdcall opennt_support_current_teb(void) { mvdm_host_wow32_test_unexpected(); return 0; }
void __stdcall getrect16(DWORD p, void *q) { (void)p; (void)q; mvdm_host_wow32_test_unexpected(); }
void __stdcall putrect16(DWORD p, void *q) { (void)p; (void)q; mvdm_host_wow32_test_unexpected(); }
void __stdcall getintarray16(DWORD p, int n, void *q) { (void)p; (void)n; (void)q; mvdm_host_wow32_test_unexpected(); }
void *__stdcall malloc_w(unsigned n) { (void)n; mvdm_host_wow32_test_unexpected(); return 0; }
void __stdcall free_w(void *p) { if(!mvdm_host_wow32_test_seam_expected_free || p!=mvdm_host_wow32_test_seam_expected_free || mvdm_host_wow32_test_seam_free_count++) mvdm_host_wow32_test_unexpected(); if(!HeapFree(GetProcessHeap(),0,p)) mvdm_host_wow32_test_unexpected(); }
void *__stdcall GetPModeVDMPointerAssert(DWORD p) { (void)p; mvdm_host_wow32_test_unexpected(); return 0; }
DWORD __stdcall WU32PostMessage(void *p) { (void)p; mvdm_host_wow32_test_unexpected(); return 0; }
LRESULT __stdcall wow_native_SendMessageA(HWND h, UINT m, WPARAM w, LPARAM l) { (void)h; (void)m; (void)w; (void)l; mvdm_host_wow32_test_unexpected(); return 0; }
void *aw32WOW[1];
