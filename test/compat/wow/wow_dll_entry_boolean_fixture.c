/* Isolated ABI witness, not a replacement WOW provider or loader test. */
extern unsigned compat_wow_test_failure, compat_wow_test_steps;
static volatile unsigned compat_wow_test_initializations;
#include <stdio.h>
#include <windows.h>

#if !defined(_MSC_VER) || !defined(_M_IX86)
#error This probe requires native MSVC x86.
#endif

typedef char compat_wow_test_boolean_return_is_one_byte[sizeof(BOOLEAN) == 1 ? 1 : -1];
extern BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID);
static unsigned compat_wow_test_cleanups;
static volatile unsigned char compat_wow_test_boolean_result;

/* BOOLEAN uses AL; the remaining EAX bits are not its return value. */
__declspec(naked) BOOLEAN __stdcall W32DllInitialize(
    void *instance, unsigned long reason, void *reserved)
{
    __asm {
        inc compat_wow_test_initializations
        mov eax, 0a55a0000h
        or al, compat_wow_test_boolean_result
        ret 12
    }
}

void __stdcall compat_wow_registry_binding_shutdown(void) { ++compat_wow_test_cleanups; }

int main(void)
{
    int attach, attach_false, thread_false, detach_false;
    compat_wow_test_boolean_result = 1;
    for(unsigned failure=1;failure<=2;++failure){
        compat_wow_test_failure=failure;
        compat_wow_test_steps=0;
        if(DllMain(0,DLL_PROCESS_ATTACH,0) || compat_wow_test_initializations ||
           compat_wow_test_steps!=(failure==1?1u:12u)) return 7;
    }
    compat_wow_test_failure=compat_wow_test_steps=0;
    attach = DllMain(0,1,0);
    compat_wow_test_boolean_result = 0;
    attach_false = DllMain(0,1,0);
    thread_false = DllMain(0,2,0);
    detach_false = DllMain(0,0,0);
    /* Process termination must not run explicit-unload provider cleanup. */
    if (DllMain(0,0,(void *)1) != detach_false || compat_wow_test_cleanups != 1) return 5;
    if (DllMain(0,3,0) != thread_false || compat_wow_test_cleanups != 1) return 6;
    printf("attach=%08lx false_attach=%08lx thread_false=%08lx detach_false=%08lx cleanups=%u\n",
           (unsigned long)attach,(unsigned long)attach_false,(unsigned long)thread_false,
           (unsigned long)detach_false,compat_wow_test_cleanups);
    if (!attach || compat_wow_test_cleanups != 1) return 2;
    if(compat_wow_test_initializations!=6 || compat_wow_test_steps!=1212) return 8;
    if (attach_false || thread_false || detach_false) return 4;
    puts("PASS typed BOOLEAN bridge returns false and preserves cleanup");
    return 0;
}
