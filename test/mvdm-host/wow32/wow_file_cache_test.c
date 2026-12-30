/* Runs the selected WOW cache object; only Win32 imports are redirected.
 * Model file, mapping and view lifetimes separately, including failed opens. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
typedef struct Cache {struct Cache *next; HANDLE file,mapping; BYTE *view; DWORD offset,size; BOOL access;} Cache;
extern Cache * __stdcall AllocMapFileCache(void);
extern Cache * __stdcall FindMapFileCache(HANDLE);
extern void __stdcall InitMapFileCache(void),FlushMapFileCaches(void),FreeMapFileCache(HANDLE);
extern BOOL __stdcall W32MapViewOfFile(Cache *,HANDLE);
extern Cache *gpCacheHead;
static int mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures,mvdm_host_wow32_test_fail_view,mvdm_host_wow32_test_fail_create,mvdm_host_wow32_test_alive,mvdm_host_wow32_test_closes,mvdm_host_wow32_test_unmaps;
#define MVDM_HOST_WOW32_TEST_CHECK(x) do {++mvdm_host_wow32_test_checks;if(!(x)){++mvdm_host_wow32_test_failures;printf("FAIL line=%d %s\n",__LINE__,#x);}}while(0)
typedef struct { BYTE bytes[64]; DWORD offset; BOOL open,mapped,viewed; } mvdm_host_wow32_test_file;
static mvdm_host_wow32_test_file mvdm_host_wow32_test_files[11];
static HANDLE mvdm_host_wow32_test_make_file(int i) {
    mvdm_host_wow32_test_file *file=&mvdm_host_wow32_test_files[i];
    MVDM_HOST_WOW32_TEST_CHECK(!file->open&&!file->mapped&&!file->viewed);
    for(int j=0;j<64;j++)file->bytes[j]=(BYTE)(j+i);
    file->open=TRUE;file->offset=2;
    return file;
}
static DWORD WINAPI mvdm_host_wow32_test_size(HANDLE h,LPDWORD high) {
    mvdm_host_wow32_test_file *file=h;
    MVDM_HOST_WOW32_TEST_CHECK(file->open&&!high);
    return sizeof(file->bytes);
}
static DWORD WINAPI mvdm_host_wow32_test_seek(HANDLE h,LONG delta,PLONG high,DWORD mode) {
    mvdm_host_wow32_test_file *file=h;
    MVDM_HOST_WOW32_TEST_CHECK(file->open&&!high&&(mode==FILE_CURRENT||mode==FILE_BEGIN));
    return file->offset=(mode==FILE_BEGIN?0:file->offset)+delta;
}
static BOOL mvdm_host_wow32_test_close(HANDLE h) {
    mvdm_host_wow32_test_file *file=h;
    BOOL live=file->open&&!file->mapped&&!file->viewed;
    file->open=FALSE;
    return live;
}
static HANDLE WINAPI mvdm_host_wow32_test_create_map(HANDLE h,LPSECURITY_ATTRIBUTES a,DWORD p,DWORD hi,DWORD lo,LPCSTR n) {
    mvdm_host_wow32_test_file *file=h;
    MVDM_HOST_WOW32_TEST_CHECK(!a&&p==PAGE_READONLY&&!hi&&!lo&&!n);
    if(mvdm_host_wow32_test_fail_create)return NULL;
    if(mvdm_host_wow32_test_fail_view){mvdm_host_wow32_test_alive=1;return (HANDLE)42;}
    MVDM_HOST_WOW32_TEST_CHECK(file->open&&!file->mapped);
    file->mapped=TRUE;
    return &file->mapped;
}
static LPVOID WINAPI mvdm_host_wow32_test_map_view(HANDLE h,DWORD a,DWORD hi,DWORD lo,SIZE_T n) {
    if(mvdm_host_wow32_test_fail_view)return NULL;
    mvdm_host_wow32_test_file *file=CONTAINING_RECORD(h,mvdm_host_wow32_test_file,mapped);
    MVDM_HOST_WOW32_TEST_CHECK(file->mapped&&!file->viewed&&a==FILE_MAP_READ&&!hi&&!lo&&!n);
    file->viewed=TRUE;
    return file->bytes;
}
static BOOL WINAPI mvdm_host_wow32_test_close_map(HANDLE h) {
    ++mvdm_host_wow32_test_closes;if(mvdm_host_wow32_test_fail_view){BOOL was=mvdm_host_wow32_test_alive;MVDM_HOST_WOW32_TEST_CHECK(h==(HANDLE)42);mvdm_host_wow32_test_alive=0;return was;}
    BOOL *mapped=h;
    MVDM_HOST_WOW32_TEST_CHECK(*mapped);
    *mapped=FALSE;
    return TRUE;
}
static BOOL WINAPI mvdm_host_wow32_test_unmap_view(LPCVOID p){
    mvdm_host_wow32_test_file *file=CONTAINING_RECORD(p,mvdm_host_wow32_test_file,bytes);
    ++mvdm_host_wow32_test_unmaps;
    MVDM_HOST_WOW32_TEST_CHECK(file->viewed);
    file->viewed=FALSE;
    return TRUE;
}
void *cache_imp_Size=(void*)mvdm_host_wow32_test_size,*cache_imp_Seek=(void*)mvdm_host_wow32_test_seek;
void *cache_imp_Create=(void*)mvdm_host_wow32_test_create_map,*cache_imp_Map=(void*)mvdm_host_wow32_test_map_view;
void *cache_imp_Close=(void*)mvdm_host_wow32_test_close_map,*cache_imp_Unmap=(void*)mvdm_host_wow32_test_unmap_view;
int main(void) {
    Cache *p;HANDLE files[11],failed_file;BYTE fallback[3];int count,remaining;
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
            MVDM_HOST_WOW32_TEST_CHECK(((mvdm_host_wow32_test_file *)files[i])->offset==(DWORD)(3+i));
            FreeMapFileCache(files[i]); /* also retires baseline skipped tail */
            MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_close(files[i]));
        }
        FlushMapFileCaches();MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==count&&mvdm_host_wow32_test_unmaps==count);
    }
    /* Holes and reordered nodes must also flush all live ownership. */
    InitMapFileCache();mvdm_host_wow32_test_closes=mvdm_host_wow32_test_unmaps=0;
    for(int i=0;i<11;i++){files[i]=mvdm_host_wow32_test_make_file(i);p=AllocMapFileCache();MVDM_HOST_WOW32_TEST_CHECK(W32MapViewOfFile(p,files[i]));}
    for(int i=0;i<11;i+=2)FreeMapFileCache(files[i]);
    FlushMapFileCaches();MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==11&&mvdm_host_wow32_test_unmaps==11);
    for(int i=0;i<11;i++){FreeMapFileCache(files[i]);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_close(files[i]));}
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
    for(int i=0;i<11;i++)MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_close(files[i]));
    InitMapFileCache();mvdm_host_wow32_test_fail_view=1;mvdm_host_wow32_test_closes=mvdm_host_wow32_test_unmaps=0;
    failed_file=mvdm_host_wow32_test_make_file(0);p=AllocMapFileCache();MVDM_HOST_WOW32_TEST_CHECK(!W32MapViewOfFile(p,failed_file));
    mvdm_host_wow32_test_file *failed=failed_file;
    MVDM_HOST_WOW32_TEST_CHECK(failed->open&&failed->offset==2);
    memcpy(fallback,failed->bytes+failed->offset,sizeof(fallback));
    MVDM_HOST_WOW32_TEST_CHECK(fallback[0]==2&&fallback[2]==4);
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==1&&!mvdm_host_wow32_test_alive&&p->mapping==NULL);
    mvdm_host_wow32_test_alive=1; /* deterministic reuse of numeric 42 by an unrelated owner */
    FreeMapFileCache(failed_file);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==1&&mvdm_host_wow32_test_alive&&mvdm_host_wow32_test_unmaps==0);
    FreeMapFileCache(failed_file);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==1);MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_close(failed_file));
    InitMapFileCache();mvdm_host_wow32_test_closes=0;mvdm_host_wow32_test_alive=0;p=AllocMapFileCache();MVDM_HOST_WOW32_TEST_CHECK(!W32MapViewOfFile(p,(HANDLE)7));
    for(int i=0;i<10;i++){p=AllocMapFileCache();p->file=(HANDLE)(intptr_t)(100+i);}
    mvdm_host_wow32_test_alive=1;p=AllocMapFileCache();MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==1&&mvdm_host_wow32_test_alive); /* eviction */
    InitMapFileCache();mvdm_host_wow32_test_fail_view=0;mvdm_host_wow32_test_fail_create=1;mvdm_host_wow32_test_closes=mvdm_host_wow32_test_unmaps=0;
    p=AllocMapFileCache();MVDM_HOST_WOW32_TEST_CHECK(!W32MapViewOfFile(p,(HANDLE)7));FreeMapFileCache((HANDLE)7);
    MVDM_HOST_WOW32_TEST_CHECK(mvdm_host_wow32_test_closes==0&&mvdm_host_wow32_test_unmaps==0);
    printf("WOW_FILE_CACHE checks=%d failures=%d\n",mvdm_host_wow32_test_checks,mvdm_host_wow32_test_failures);
    return mvdm_host_wow32_test_failures?1:0;
}
