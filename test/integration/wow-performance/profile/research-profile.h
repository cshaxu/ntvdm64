
#include <windows.h>
#define RP_KINDS 16
#define RP_THREADS 32
typedef struct rp_row { ULONGLONG calls, ticks, exclusive, items; } rp_row;
typedef struct rp_thread { DWORD tid, pad; rp_row rows[RP_KINDS]; } rp_thread;
typedef struct rp_data { DWORD magic, version; ULONGLONG frequency; rp_thread threads[RP_THREADS]; } rp_data;
typedef struct rp_frame { struct rp_frame *previous; LARGE_INTEGER start; ULONGLONG children; unsigned kind; rp_thread *thread; } rp_frame;
extern rp_data ResearchProfile;
void __cdecl rp_begin(rp_frame *, unsigned);
void __cdecl rp_end(rp_frame *, ULONGLONG);
