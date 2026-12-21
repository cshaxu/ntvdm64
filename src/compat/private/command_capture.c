#include <nt.h>
#include "compat/include/guest_fs.h"
#include "compat/include/host_context.h"
#include "compat/include/command_native_child.h"
#include <strsafe.h>

typedef struct native_capture {
    char command[MAX_PATH],tail[124],cwd[MAX_PATH],guest[MAX_PATH];
    char mapped[MAX_PATH*2+4],environment[32768];
    ULONG streams[3];
    unsigned service,drive;
    size_t env_bytes;
} child;

static child *current(void)
{
    compat_host_context *h=compat_host_context_current();
    return h?h->mvdm_command_native_child:NULL;
}
static void cleanup(void *arg)
{
    compat_host_context *h=arg;
    if(h&&h->mvdm_command_native_child){
        free(h->mvdm_command_native_child);
        h->mvdm_command_native_child=NULL;
    }
}
void mvdm_command_native_child_finish(void){cleanup(compat_host_context_current());}
void mvdm_command_native_child_abort(void){mvdm_command_native_child_finish();}

static int fail(DWORD err){SetLastError(err);return 0;}
static int read_at(DWORD base,WORD seg,WORD off,void *out,DWORD n,BOOL consume)
{
    const compat_command_services *s=compat_command_current_services();
    mvdm_guest_location loc={seg,off,1};
    mvdm_guest_location_lease p;
    if(!s||n>65536u-off||!s->acquire_vm(&loc,base,n,GUEST_MEMORY_ACCESS_READ,&p))
        return fail(ERROR_INVALID_ADDRESS);
    memcpy(out,p.bytes,n);
    char *end=consume?memchr(out,'\r',n):NULL;
    if(!s->release_location(&p,FALSE))return fail(ERROR_INVALID_ADDRESS);
    if(!consume)return TRUE;
    if(!end)return fail(ERROR_BAD_FORMAT);
    loc.offset+=(WORD)(end-(char *)out);
    if(!s->acquire_vm(&loc,base,1,GUEST_MEMORY_ACCESS_WRITE,&p))return fail(ERROR_INVALID_ADDRESS);
    *end=*p.bytes=0;
    return s->release_location(&p,TRUE)||fail(ERROR_INVALID_ADDRESS);
}
static size_t read_environment(DWORD base,WORD seg,WORD off,PSTR env)
{
    DWORD i=0;
    while(i<32768){
        DWORD count=min(256,65536u-off-i);
        if(!count||!read_at(base,seg,(WORD)(off+i),env+i,count,FALSE))return fail(ERROR_INVALID_ADDRESS);
        for(;count;--count,++i)if(i&&!env[i]&&!env[i-1])return i+1;
    }
    return fail(ERROR_BAD_ENVIRONMENT);
}
static BOOL cwd_pair(child *c,BYTE drive)
{
    WCHAR dos[MAX_PATH],physical[MAX_PATH];
    return guest_directory_pair(drive,dos,physical)&&
        guest_host_ansi(physical,c->cwd,MAX_PATH)&&
        WideCharToMultiByte(CP_ACP,0,dos,-1,c->guest,MAX_PATH,NULL,NULL);
}
BOOL mvdm_command_capture_create(const mvdm_command_capture_input *i,child **out)
{
    if(!out)return fail(ERROR_INVALID_PARAMETER);
    *out=NULL;
    if(!i||i->default_drive>=26||i->service>MVDM_COMMAND_SERVICE_EXECUTE)return fail(ERROR_INVALID_PARAMETER);
    if(i->host_command&&strnlen(i->host_command,MAX_PATH)>=MAX_PATH)return fail(ERROR_BAD_FORMAT);
    child *c=calloc(1,sizeof(*c));
    if(!c)return fail(ERROR_NOT_ENOUGH_MEMORY);
    DWORD base=i->vm_linear_base;
    c->service=i->service;c->drive=i->default_drive;
    if(!read_at(base,i->standard_segment,i->standard_offset,c->streams,sizeof(c->streams),FALSE)||
        !(c->env_bytes=read_environment(base,i->environment_segment,i->environment_offset,c->environment))||
        (!i->host_command&&!read_at(base,i->command_segment,i->command_offset,c->command,124,TRUE))){
        DWORD error=GetLastError();free(c);return fail(error);
    }
    if(i->host_command)strcpy_s(c->command,MAX_PATH,i->host_command);
    *out=c;
    return TRUE;
}
BOOL mvdm_command_capture_read(const child *c,mvdm_command_capture_view *v)
{
    if(!c||!v)return fail(ERROR_INVALID_PARAMETER);
    v->command=c->command;v->environment=c->environment;v->environment_bytes=c->env_bytes;
    v->directory=c->guest;v->service=c->service;v->default_drive=c->drive;
    memcpy(v->standard_handles,c->streams,sizeof(c->streams));
    return TRUE;
}
void mvdm_command_capture_destroy(child *c){free(c);}
static int capture(PCSTR host,WORD ds,WORD si,WORD es,WORD eo,WORD ss,WORD bp,BYTE drive)
{
    compat_host_context *h=compat_host_context_current();
    if(!h||current()||!compat_host_context_register(h,cleanup,h))return fail(ERROR_INVALID_STATE);
    mvdm_command_capture_input input={host,0,ds,si,es,eo,ss,bp,drive,0};
    child *c;
    if(!mvdm_command_capture_create(&input,&c))return FALSE;
    if(!cwd_pair(c,drive)){DWORD e=GetLastError();free(c);return fail(e);}
    h->mvdm_command_native_child=c;
    return TRUE;
}
int mvdm_command_native_child_capture_guest(WORD ds,WORD si,WORD es,WORD eo,WORD ss,WORD bp,BYTE drive)
{return capture(NULL,ds,si,es,eo,ss,bp,drive);}
int mvdm_command_native_child_capture_host_command(PCSTR host,WORD es,WORD eo,WORD ss,WORD bp,BYTE drive)
{return host&&capture(host,0,0,es,eo,ss,bp,drive);}
PCSTR mvdm_command_native_child_command(void){child *c=current();return c?c->command:NULL;}
PCSTR mvdm_command_native_child_environment(void){child *c=current();return c?c->environment:NULL;}
PCSTR mvdm_command_native_child_directory(void){child *c=current();return c?c->cwd:NULL;}
PCSTR mvdm_command_native_child_guest_directory(void){child *c=current();return c?c->guest:NULL;}
PSTR mvdm_command_native_child_host_command(void){child *c=current();return c&&*c->mapped?c->mapped:NULL;}
int mvdm_command_native_child_replace_command(PCSTR cmd)
{
    child *c=current();
    if(!c||!cmd||strnlen(cmd,MAX_PATH)>=MAX_PATH)return fail(ERROR_BAD_FORMAT);
    c->mapped[0]=0;
    strcpy_s(c->command,MAX_PATH,cmd);
    return TRUE;
}
int mvdm_command_native_child_select_command_service(unsigned service)
{
    child *c=current();
    if(!c||service>MVDM_COMMAND_SERVICE_EXECUTE)return fail(ERROR_INVALID_STATE);
    if(service==MVDM_COMMAND_SERVICE_EXECUTE){
        if(strlen(c->command)>=sizeof(c->tail))return fail(ERROR_BAD_FORMAT);
        strcpy_s(c->tail,sizeof(c->tail),c->command);
    }
    c->service=service;
    return TRUE;
}
unsigned mvdm_command_native_child_command_service(PCSTR *tail)
{
    child *c=current();
    if(tail)*tail=c&&c->service==MVDM_COMMAND_SERVICE_EXECUTE?c->tail:NULL;
    return c?c->service:MVDM_COMMAND_SERVICE_NONE;
}
const ULONG *mvdm_command_native_child_prepare_launch(void)
{
    child *c=current();
    if(!c){SetLastError(ERROR_INVALID_STATE);return NULL;}
    if(!c->service&&compat_guest_fs_active()){
        if(guest_map_command(c->command,c->environment,CP_OEMCP,c->mapped,sizeof(c->mapped)))return NULL;
    }
    return c->streams;
}
BOOL mvdm_command_native_child_is_dos(WORD ds,WORD si,WORD es)
{
    DWORD saved=GetLastError(),type;
    char cmd[124],env[32768];
    WCHAR path[MAX_PATH];
    BOOL yes=FALSE;
    if(read_at(0,ds,si,cmd,sizeof(cmd),FALSE)&&read_environment(0,es,0,env)){
        char *end=memchr(cmd,'\r',sizeof(cmd));
        if(end){*end=0;yes=guest_executable(cmd,env,CP_OEMCP,path)&&GetBinaryTypeW(path,&type)&&type==SCS_DOS_BINARY;}
    }
    SetLastError(saved);
    return yes;
}
DWORD mvdm_command_prepare_comspec(PSTR cmd,PCSTR tail)
{
    DWORD n=GetEnvironmentVariableA("COMSPEC",cmd,MAX_PATH);
    if(!n||n>=MAX_PATH)return ERROR_BAD_ENVIRONMENT;
    if(tail&&FAILED(StringCchPrintfA(cmd+n,MAX_PATH-n," /c %s",tail)))return ERROR_BAD_ENVIRONMENT;
    return 0;
}

#include "compat/include/mvdm_vm_capture.h"
#include "compat/include/mvdm_vm_text.h"

DWORD mvdm_vm_command_snapshot(uint32_t address,uint32_t bytes,child **capture,ntvdm_vm_text **text)
{
    DWORD d[5],f[18];
    BYTE op;
    char dir[64],comspec[MAX_PATH];
    if(!capture||!text)return ERROR_INVALID_PARAMETER;
    *capture=NULL;*text=NULL;
    if(bytes!=sizeof(d))return ERROR_INVALID_DATA;
    if(!read_at(address,0,0,d,sizeof(d),FALSE)||!read_at(d[0],0,0,f,sizeof(f),FALSE)||
       !read_at(d[1],(WORD)f[10],(WORD)(f[9]-1),&op,1,FALSE)||
       !read_at(d[2],0,0,dir,sizeof(dir),FALSE))return ERROR_INVALID_ADDRESS;
    if(op!=8&&op!=10)return ERROR_INVALID_FUNCTION;
    if(!memchr(dir,0,sizeof(dir)))return ERROR_BAD_PATHNAME;
    mvdm_command_capture_input input={NULL,d[1],(WORD)f[15],(WORD)f[1],(WORD)f[14],0,(WORD)f[13],(WORD)f[2],(BYTE)f[7],0};
    if(op==10||((f[7]>>8)&255)){
        DWORD err=mvdm_command_prepare_comspec(comspec,NULL);
        if(err)return err;
        input.service=op==10?MVDM_COMMAND_SERVICE_INTERACTIVE:MVDM_COMMAND_SERVICE_EXECUTE;
        if(op==10)input.host_command=comspec;
    }
    if(d[4]<sizeof(ntvdm_vm_text_header)||d[4]>sizeof(ntvdm_vm_text_header)+2*160*96)return ERROR_INVALID_DATA;
    mvdm_guest_location_lease frame;
    const compat_command_services *s=compat_command_current_services();
    mvdm_guest_location linear={0,0,1};
    if(!s->acquire_vm(&linear,d[3],d[4],GUEST_MEMORY_ACCESS_READ,&frame))return ERROR_INVALID_ADDRESS;
    DWORD error=ntvdm_vm_text_create(frame.bytes,d[4],text);
    if(!s->release_location(&frame,0))error=ERROR_INVALID_ADDRESS;
    if(!error&&!mvdm_command_capture_create(&input,capture))error=GetLastError();
    if(error){ntvdm_vm_text_destroy(*text);*text=NULL;return error;}
    StringCchPrintfA((*capture)->guest,MAX_PATH,"%c:\\%s",'A'+input.default_drive,dir);
    return 0;
}
