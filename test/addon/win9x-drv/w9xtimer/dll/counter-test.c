#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static ULONG low, high, carry;
void WINAPI setEAX(ULONG v) { low = v; }
void WINAPI setEDX(ULONG v) { high = v; }
void WINAPI setCF(ULONG v) { carry = v; }
static const char *missing;
static FARPROC worker_export(HMODULE worker, const char *name)
{
    if (worker != (HMODULE)&low || (missing && !strcmp(name, missing))) return NULL;
    if (!strcmp(name, "setEAX")) return (FARPROC)setEAX;
    if (!strcmp(name, "setEDX")) return (FARPROC)setEDX;
    return !strcmp(name, "setCF") ? (FARPROC)setCF : NULL;
}
#define GetModuleHandleW(name) ((name) == NULL ? (HMODULE)&low : NULL)
#define GetProcAddress worker_export
static LONGLONG ticks, test_rate;
static BOOL query_ok = TRUE, rate_ok = TRUE;
static BOOL WINAPI fake_qpc(LARGE_INTEGER *p) { p->QuadPart = ticks; return query_ok; }
static BOOL WINAPI fake_qpf(LARGE_INTEGER *p) { p->QuadPart = test_rate; return rate_ok; }
#define QueryPerformanceCounter fake_qpc
#define QueryPerformanceFrequency fake_qpf
#define DllMain TestDllMain
#define TmrInit TestInit
#define TmrRead TestRead
#include "../../../../../src/addon/win9x-drv/w9xtimer/dll/w9xtimer.c"
#undef QueryPerformanceCounter
#undef QueryPerformanceFrequency
#undef GetModuleHandleW
#undef GetProcAddress
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); exit(1); } } while (0)
static void reset(LONGLONG f) { ready=FALSE;last_value=0;ticks=100;test_rate=f;query_ok=rate_ok=TRUE; }
static void expect(uint64_t value, ULONG flag) { TestRead();CHECK((((uint64_t)high<<32)|low)==value && carry==flag); }
static void verify_memory(void)
{
    const char *setters[] = {"setEAX", "setEDX", "setCF"};
    for (unsigned i = 0; i < 3; ++i) {
        missing = setters[i];
        CHECK(!TestDllMain(NULL, DLL_PROCESS_ATTACH, NULL));
    }
    missing = NULL;
    CHECK(TestDllMain(NULL, DLL_PROCESS_ATTACH, NULL));
    CHECK(put_cf == setCF);
    reset(10000000);expect(0,1);TestInit();CHECK(!carry);expect(0,0);
    ticks+=10000000;expect(1193180,0);TestInit();expect(1193180,0);
    ticks+=5000000;expect(1789770,0);--ticks;expect(1789770,1);
    query_ok=FALSE;expect(1789770,1);query_ok=TRUE;
    ticks=100+4000LL*10000000;expect(4000ULL*1193180,0);
    ticks=99;expect(4000ULL*1193180,1);
    reset(0);TestInit();CHECK(carry);expect(0,1);
    reset(-1);TestInit();CHECK(carry);
    reset(INT64_MAX);TestInit();CHECK(carry);
    reset(10);rate_ok=FALSE;TestInit();CHECK(carry);
    reset(10);query_ok=FALSE;TestInit();CHECK(carry);
    query_ok=TRUE;TestInit();CHECK(!carry);
    reset(10);ticks=-1;TestInit();CHECK(carry);
    reset(1);ticks=0;TestInit();ticks=INT64_MAX;expect(0,1);
    reset(3);ticks=0;TestInit();ticks=2;expect(795453,0);
    puts("PASS TMRCMP98 conversion, failure, overflow, epoch and worker bindings");
}

int main(int argc, char **argv)
{
    HMODULE dll;
    void (WINAPI *init)(void), (WINAPI *read)(void);
    uint64_t before;
    /* Standalone CTest passes only the DLL and exercises both contracts. */
    CHECK(argc == 2 || (argc == 3 && !strcmp(argv[1], "--abi")));
    if (argc == 2) {
        verify_memory();
        if (!strcmp(argv[1], "--memory")) return 0;
    }
    dll=LoadLibraryA(argv[argc-1]);CHECK(dll);
    init=(void (WINAPI *)(void))GetProcAddress(dll,"TmrInit");
    read=(void (WINAPI *)(void))GetProcAddress(dll,"TmrRead");CHECK(init&&read);
    init();CHECK(!carry);read();CHECK(!carry);before=((uint64_t)high<<32)|low;
    Sleep(20);read();CHECK(!carry && (((uint64_t)high<<32)|low)>before);
    CHECK(FreeLibrary(dll));
    puts("PASS TMRCMP98 VDD ABI");return 0;
}
