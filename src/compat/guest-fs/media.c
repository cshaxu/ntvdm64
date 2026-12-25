#include "../worker/mvdm_softpc_firmware_interface.h"
#include "../include/host_context.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static int compat_guest_fs_resolve_system(char *out,uint32_t cap,BOOL system,const char *leaf)
{
    compat_host_context *ctx=compat_host_context_current();
    if(!cap || !out)return 0;
    out[0]=0;
    if(!ctx || !ctx->mvdm_system_root[0] || (leaf && (!*leaf || strpbrk(leaf,"\\/:"))))return 0;
    int n=snprintf(out,cap,"%s%s%s%s",ctx->mvdm_system_root,system?"\\system32":"",
        leaf?"\\":"",leaf?leaf:"");
    DWORD attr=n>0 && (uint32_t)n<cap?GetFileAttributesA(out):INVALID_FILE_ATTRIBUTES;
    if(attr!=INVALID_FILE_ATTRIBUTES && ((attr&FILE_ATTRIBUTE_DIRECTORY)!=0)==(leaf==NULL))return 1;
    *out=0;
    return 0;
}
int mvdm_softpc_system_copy_root(char *dst,uint32_t cap){return compat_guest_fs_resolve_system(dst,cap,FALSE,NULL);}
int mvdm_softpc_system_copy_system_directory(char *dst,uint32_t cap){return compat_guest_fs_resolve_system(dst,cap,TRUE,NULL);}
int mvdm_softpc_system_find_file(const char *name,char *dst,uint32_t cap)
{ return compat_guest_fs_resolve_system(dst,cap,name && _stricmp("system.ini",name),name?name:""); }

static void compat_guest_fs_erase_ini(void *file){DeleteFileA(file);free(file);}
static char *compat_guest_fs_copy_ini(compat_host_context *h)
{
    for(compat_worker_host_release *r=h->cleanup;r!=h->cleanup+h->cleanup_count;r++)
        if(r->release==compat_guest_fs_erase_ini)return r->arg;
    char ini[MAX_PATH],dir[MAX_PATH];
    if(!mvdm_softpc_system_find_file("system.ini",ini,sizeof ini))return NULL;
    DWORD n=GetTempPathA(MAX_PATH,dir);
    char *file=n && n<MAX_PATH?malloc(MAX_PATH):NULL;
    if(!file)return NULL;
    if(!GetTempFileNameA(dir,"vdm",0,file))free(file);
    else if(CopyFileA(ini,file,FALSE) && SetFileAttributesA(file,FILE_ATTRIBUTE_NORMAL) &&
            compat_worker_host_context_register(h,compat_guest_fs_erase_ini,file))return file;
    else compat_guest_fs_erase_ini(file);
    return NULL;
}
int mvdm_softpc_profile_shadow_system_ini(char *out,uint32_t cap)
{
    static SRWLOCK serial=SRWLOCK_INIT;
    if(!out || !cap)return 0;
    *out=0;
    compat_host_context *ctx=compat_host_context_current();
    if(!ctx)return 0;
    AcquireSRWLockExclusive(&serial);
    char *path=compat_guest_fs_copy_ini(ctx);
    if(path && strlen(path)<cap)strcpy_s(out,cap,path);
    ReleaseSRWLockExclusive(&serial);
    return *out!=0;
}
