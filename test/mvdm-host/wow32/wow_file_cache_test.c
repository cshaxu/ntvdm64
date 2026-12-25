/* Runs the selected WOW cache object; only Win32 imports are redirected.
 * Normal cases use real private files/mappings. Failure reuse is simulated. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
typedef struct Cache {struct Cache *next; HANDLE file,mapping; BYTE *view; DWORD offset,size; BOOL access;} Cache;
extern Cache * __stdcall AllocMapFileCache(void);
extern Cache * __stdcall FindMapFileCache(HANDLE);
extern void __stdcall InitMapFileCache(void),FlushMapFileCaches(void),FreeMapFileCache(HANDLE);
extern BOOL __stdcall W32MapViewOfFile(Cache *,HANDLE);
extern Cache *gpCacheHead;
static int mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures,mvdm_host_wow32_test_fail_view,mvdm_host_wow32_test_fail_create,mvdm_host_wow32_test_alive,mvdm_host_wow32_test_closes,mvdm_host_wow32_test_unmaps;
#define MVDM_HOST_WOW32_TEST_CHECK(x) do {++mvdm_host_wow32_test_checks;if(!(x)){++mvdm_host_wow32_test_failures;printf("FAIL line=%d %s\n",__LINE__,#x);}}while(0)
static HANDLE WINAPI mvdm_host_wow32_test_create_map(HANDLE h,LPSECURITY_ATTRIBUTES a,DWORD p,DWORD hi,DWORD lo,LPCSTR n) {
    if(mvdm_host_wow32_test_fail_create)return NULL;
    if(mvdm_host_wow32_test_fail_view){mvdm_host_wow32_test_alive=1;return (HANDLE)42;}
    return CreateFileMappingA(h,a,p,hi,lo,n);
}
static LPVOID WINAPI mvdm_host_wow32_test_map_view(HANDLE h,DWORD a,DWORD hi,DWORD lo,SIZE_T n) {
    return mvdm_host_wow32_test_fail_view ? NULL : MapViewOfFile(h,a,hi,lo,n);
}
static BOOL WINAPI mvdm_host_wow32_test_close_map(HANDLE h) {
    ++mvdm_host_wow32_test_closes;if(mvdm_host_wow32_test_fail_view){BOOL was=mvdm_host_wow32_test_alive;MVDM_HOST_WOW32_TEST_CHECK(h==(HANDLE)42);mvdm_host_wow32_test_alive=0;return was;}
    return CloseHandle(h);
}
static BOOL WINAPI mvdm_host_wow32_test_unmap_view(LPCVOID p){++mvdm_host_wow32_test_unmaps;return UnmapViewOfFile(p);}
void *cache_imp_Create=(void*)mvdm_host_wow32_test_create_map,*cache_imp_Map=(void*)mvdm_host_wow32_test_map_view;
void *cache_imp_Close=(void*)mvdm_host_wow32_test_close_map,*cache_imp_Unmap=(void*)mvdm_host_wow32_test_unmap_view;
static HANDLE mvdm_host_wow32_test_make_file(int i) {
    char name[80];BYTE data[64];DWORD done;HANDLE h;
    sprintf(name,"wow-cache-%lu-%d.tmp",GetCurrentProcessId(),i);
    h=CreateFileA(name,GENERIC_READ|GENERIC_WRITE,0,NULL,CREATE_NEW,
        FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,NULL);
    MVDM_HOST_WOW32_TEST_CHECK(h!=INVALID_HANDLE_VALUE);if(h==INVALID_HANDLE_VALUE)ExitProcess(90);
    for(int j=0;j<64;j++)data[j]=(BYTE)(j+i);
    MVDM_HOST_WOW32_TEST_CHECK(WriteFile(h,data,64,&done,NULL)&&done==64);
    MVDM_HOST_WOW32_TEST_CHECK(SetFilePointer(h,2,NULL,FILE_BEGIN)==2);return h;
}
int main(void) {
    Cache *p;HANDLE files[11],failed_file;BYTE fallback[3];DWORD read;int count,remaining;
    FlushMapFileCaches(); /* original uninitialized no-op */
    for(count=1;count<=11;count++) {
        InitMapFileCache();mvdm_host_wow32_test_closes=mvdm_host_wow32_test_unmaps=0;
        for(int i=0;i<count;i++) {
            files[i]=mvdm_host_wow32_test_make_file(i);p=AllocMapFileCache();MVDM_HOST_WOW32_TEST_CHECK(W32MapViewOfFile(p,files[i]));
            MVDM_HOST_WOW32_TEST_CHECK(p->size==64&&p->offset==2&&p->view[9]==(BYTE)(9+i));
            p->offset=3+i; /* selected read path's logical file position */
        }
        /* Lookup promotes a non-head entry, as normal reads do. */
        MVDM_HOST_WOW32_TEST_CHECK(FindMapFileCache(files[0])!=NULL);
        FlushMapFileCaches();remaining=0;
        for(p=gpCacheHead;p;p=p->next)if(p->file)remaining++;
        MVDM_HOST_WOW32_TEST_CHECK(remaining==0);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==count&&mvdm_host_wow32_test_unmaps==count);
        for(int i=0;i<count;i++) {
            MVDM_HOST_WOW32_TEST_CHECK(SetFilePointer(files[i],0,NULL,FILE_CURRENT)==(DWORD)(3+i));
            FreeMapFileCache(files[i]); /* also retires baseline skipped tail */
            MVDM_HOST_WOW32_TEST_CHECK(CloseHandle(files[i]));
        }
        FlushMapFileCaches();MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==count&&mvdm_host_wow32_test_unmaps==count);
    }
    /* Holes and reordered nodes must also flush all live ownership. */
    InitMapFileCache();mvdm_host_wow32_test_closes=mvdm_host_wow32_test_unmaps=0;
    for(int i=0;i<11;i++){files[i]=mvdm_host_wow32_test_make_file(i);p=AllocMapFileCache();MVDM_HOST_WOW32_TEST_CHECK(W32MapViewOfFile(p,files[i]));}
    for(int i=0;i<11;i+=2)FreeMapFileCache(files[i]);
    FlushMapFileCaches();MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==11&&mvdm_host_wow32_test_unmaps==11);
    for(int i=0;i<11;i++){FreeMapFileCache(files[i]);MVDM_HOST_WOW32_TEST_CHECK(CloseHandle(files[i]));}
    /* Exercise every live/empty arrangement after lookup has reordered nodes. */
    for(int i=0;i<11;i++)files[i]=mvdm_host_wow32_test_make_file(i);
    for(unsigned mask=0;mask<2048;mask++){
        InitMapFileCache();mvdm_host_wow32_test_closes=mvdm_host_wow32_test_unmaps=count=0;
        for(int i=0;i<11;i++){p=AllocMapFileCache();MVDM_HOST_WOW32_TEST_CHECK(W32MapViewOfFile(p,files[i]));}
        Cache *nodes[11];p=gpCacheHead;
        for(int i=0;i<11;i++){nodes[i]=p;p=p->next;}
        for(int i=0;i<11;i++)if(!(mask&(1u<<i)))FreeMapFileCache(nodes[i]->file);
        gpCacheHead=nodes[0];
        for(int i=0;i<11;i++)nodes[i]->next=i==10?NULL:nodes[i+1];
        FlushMapFileCaches();
        MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==11&&mvdm_host_wow32_test_unmaps==11);
        for(p=gpCacheHead;p&&count<12;p=p->next){MVDM_HOST_WOW32_TEST_CHECK(!p->file&&!p->mapping&&!p->view);count++;}
        MVDM_HOST_WOW32_TEST_CHECK(count==11);
        for(int i=0;i<11;i++)FreeMapFileCache(files[i]);
    }
    for(int i=0;i<11;i++)MVDM_HOST_WOW32_TEST_CHECK(CloseHandle(files[i]));
    InitMapFileCache();mvdm_host_wow32_test_fail_view=1;mvdm_host_wow32_test_closes=mvdm_host_wow32_test_unmaps=0;
    failed_file=mvdm_host_wow32_test_make_file(0);p=AllocMapFileCache();MVDM_HOST_WOW32_TEST_CHECK(!W32MapViewOfFile(p,failed_file));
    MVDM_HOST_WOW32_TEST_CHECK(ReadFile(failed_file,fallback,3,&read,NULL)&&read==3&&fallback[0]==2&&fallback[2]==4);
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==1&&!mvdm_host_wow32_test_alive&&p->mapping==NULL);
    mvdm_host_wow32_test_alive=1; /* deterministic reuse of numeric 42 by an unrelated owner */
    FreeMapFileCache(failed_file);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==1&&mvdm_host_wow32_test_alive&&mvdm_host_wow32_test_unmaps==0);
    FreeMapFileCache(failed_file);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==1);MVDM_HOST_WOW32_TEST_CHECK(CloseHandle(failed_file));
    InitMapFileCache();mvdm_host_wow32_test_closes=0;mvdm_host_wow32_test_alive=0;p=AllocMapFileCache();MVDM_HOST_WOW32_TEST_CHECK(!W32MapViewOfFile(p,(HANDLE)7));
    for(int i=0;i<10;i++){p=AllocMapFileCache();p->file=(HANDLE)(intptr_t)(100+i);}
    mvdm_host_wow32_test_alive=1;p=AllocMapFileCache();MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==1&&mvdm_host_wow32_test_alive); /* eviction */
    InitMapFileCache();mvdm_host_wow32_test_fail_view=0;mvdm_host_wow32_test_fail_create=1;mvdm_host_wow32_test_closes=mvdm_host_wow32_test_unmaps=0;
    p=AllocMapFileCache();MVDM_HOST_WOW32_TEST_CHECK(!W32MapViewOfFile(p,(HANDLE)7));FreeMapFileCache((HANDLE)7);
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==0&&mvdm_host_wow32_test_unmaps==0);
    printf("WOW_FILE_CACHE checks=%d failures=%d\n",mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures);
    return mvdm_host_wow32_test_failures?1:0;
}
