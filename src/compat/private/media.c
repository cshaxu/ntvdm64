#include "mvdm_softpc_firmware.h"
#include "host_context.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int locate(char *out,uint32_t size,const char *suffix,const char *file)
{
    compat_host_context *h=compat_host_context_current();
    if(!out || !size)return 0;
    *out=0;
    if(!h || !*h->mvdm_system_root || (file && (!*file || strpbrk(file,"/\\:"))))return 0;
    if(_snprintf_s(out,size,_TRUNCATE,"%s%s%s%s",h->mvdm_system_root,suffix,file?"\\":"",file?file:"")>=0){
        DWORD attributes=GetFileAttributesA(out);
        if(attributes!=INVALID_FILE_ATTRIBUTES && !!(attributes&FILE_ATTRIBUTE_DIRECTORY)==!file)return 1;
    }
    *out=0;return 0;
}
int mvdm_softpc_system_copy_root(char *p,uint32_t n){return locate(p,n,"",NULL);}
int mvdm_softpc_system_copy_system_directory(char *p,uint32_t n){return locate(p,n,"\\system32",NULL);}
int mvdm_softpc_system_find_file(const char *file,char *p,uint32_t n)
{
    return locate(p,n,file && !_stricmp(file,"system.ini")?"":"\\system32",file?file:"");
}
static void discard(void *name){DeleteFileA(name);free(name);}
int mvdm_softpc_profile_shadow_system_ini(char *p,uint32_t n)
{
    static SRWLOCK lock=SRWLOCK_INIT;
    compat_host_context *h=compat_host_context_current();
    char src[MAX_PATH],dir[MAX_PATH],*path=NULL;
    if(!p || !n)return 0;
    *p=0;
    if(!h)return 0;
    AcquireSRWLockExclusive(&lock);
    for(unsigned i=0;i<h->cleanup_count;i++)
        if(h->cleanup[i].release==discard)path=h->cleanup[i].arg;
    if(!path && mvdm_softpc_system_find_file("system.ini",src,sizeof(src))){
        DWORD len=GetTempPathA(MAX_PATH,dir);
        if(len && len<MAX_PATH && (path=malloc(MAX_PATH))){
            if(!GetTempFileNameA(dir,"vdm",0,path)){free(path);path=NULL;}
            else if(!CopyFileA(src,path,FALSE) || !SetFileAttributesA(path,FILE_ATTRIBUTE_NORMAL) ||
                    !compat_host_context_register(h,discard,path)){discard(path);path=NULL;}
        }
    }
    if(path && strlen(path)<n)strcpy_s(p,n,path);
    ReleaseSRWLockExclusive(&lock);
    return *p!=0;
}
