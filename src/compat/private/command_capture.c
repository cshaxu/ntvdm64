#include <nt.h>
#include "compat/include/host_context.h"
#include "compat/include/guest_fs.h"
#include "compat/include/mvdm_vm_capture.h"
#include "compat/include/mvdm_vm_text.h"
#include <strsafe.h>

typedef struct native_capture {
    mvdm_command_capture_view view;
    char text[MAX_PATH],guest[MAX_PATH],cwd[MAX_PATH],args[124],resolved[2*MAX_PATH+4],vars[32768];
} capture;

static BOOL invalid(DWORD rc){SetLastError(rc);return FALSE;}
static BOOL read_guest(DWORD base,WORD segment,WORD offset,void *dst,DWORD size)
{
    const compat_command_services *ops=compat_command_current_services();
    mvdm_guest_location address={segment,offset,TRUE};
    mvdm_guest_location_lease mem;
    if(!ops || size>0x10000u-offset || !ops->acquire_vm(&address,base,size,GUEST_MEMORY_ACCESS_READ,&mem))
        return invalid(ERROR_INVALID_ADDRESS);
    memcpy(dst,mem.bytes,size);
    return ops->release_location(&mem,FALSE) || invalid(ERROR_INVALID_ADDRESS);
}
static BOOL read_text(const mvdm_command_capture_input *in,PSTR dst)
{
    if(in->host_command)return !strcpy_s(dst,MAX_PATH,in->host_command);
    DWORD base=in->vm_linear_base;
    if(!read_guest(base,in->command_segment,in->command_offset,dst,124))return FALSE;
    char *cr=memchr(dst,'\r',124);
    if(!cr)return invalid(ERROR_BAD_FORMAT);
    mvdm_guest_location address={in->command_segment,(WORD)(in->command_offset+(cr-dst)),TRUE};
    mvdm_guest_location_lease mem;
    const compat_command_services *ops=compat_command_current_services();
    if(!ops->acquire_vm(&address,base,1,GUEST_MEMORY_ACCESS_WRITE,&mem))return invalid(ERROR_INVALID_ADDRESS);
    *mem.bytes=0;*cr=0;
    return ops->release_location(&mem,TRUE) || invalid(ERROR_INVALID_ADDRESS);
}
static size_t environment_size(DWORD base,WORD segment,WORD offset,char *block)
{
    DWORD limit=min(32768u,65536u-offset);
    for(DWORD pos=0;pos<limit;){
        DWORD bytes=min(limit-pos,256u);
        if(!read_guest(base,segment,(WORD)(offset+pos),block+pos,bytes))return 0;
        DWORD stop=pos+bytes;
        for(;pos<stop;pos++)if(pos && !block[pos-1] && !block[pos])return pos+1;
    }
    return invalid(limit==32768?ERROR_BAD_ENVIRONMENT:ERROR_INVALID_ADDRESS);
}
BOOL mvdm_command_capture_create(const mvdm_command_capture_input *in,capture **result)
{
    if(!result)return invalid(ERROR_INVALID_PARAMETER);
    *result=NULL;
    if(!in || in->service>MVDM_COMMAND_SERVICE_EXECUTE || in->default_drive>25)return invalid(ERROR_INVALID_PARAMETER);
    if(in->host_command && strnlen(in->host_command,MAX_PATH)==MAX_PATH)return invalid(ERROR_BAD_FORMAT);
    capture *c=calloc(1,sizeof *c);
    if(!c)return invalid(ERROR_NOT_ENOUGH_MEMORY);
    mvdm_command_capture_view *v=&c->view;
    v->command=c->text;v->environment=c->vars;v->directory=c->guest;
    v->default_drive=in->default_drive;v->service=in->service;
    if(read_guest(in->vm_linear_base,in->standard_segment,in->standard_offset,v->standard_handles,sizeof v->standard_handles))
        v->environment_bytes=environment_size(in->vm_linear_base,in->environment_segment,in->environment_offset,c->vars);
    if(v->environment_bytes && read_text(in,c->text)){*result=c;return TRUE;}
    DWORD error=GetLastError();free(c);return invalid(error);
}
BOOL mvdm_command_capture_read(const capture *c,mvdm_command_capture_view *view)
{
    if(!view || !c)return invalid(ERROR_INVALID_PARAMETER);
    *view=c->view;return TRUE;
}
void mvdm_command_capture_destroy(capture *c){free(c);}
static capture *pending(void)
{
    compat_host_context *ctx=compat_host_context_current();
    return ctx?ctx->mvdm_command_native_child:NULL;
}
static void detach_child(void *arg)
{
    compat_host_context *ctx=arg;
    if(!ctx)return;
    mvdm_command_capture_destroy(ctx->mvdm_command_native_child);
    ctx->mvdm_command_native_child=NULL;
}
void mvdm_command_native_child_finish(void){detach_child(compat_host_context_current());}
static BOOL bind_child(mvdm_command_capture_input in)
{
    compat_host_context *ctx=compat_host_context_current();
    if(!ctx || ctx->mvdm_command_native_child || !compat_host_context_register(ctx,detach_child,ctx))return invalid(ERROR_INVALID_STATE);
    capture *c;
    if(!mvdm_command_capture_create(&in,&c))return FALSE;
    WCHAR dos[MAX_PATH],host[MAX_PATH];
    if(guest_directory_pair((BYTE)in.default_drive,dos,host) && guest_host_ansi(host,c->cwd,sizeof c->cwd) &&
        WideCharToMultiByte(CP_ACP,0,dos,-1,c->guest,sizeof c->guest,NULL,NULL)){
        ctx->mvdm_command_native_child=c;return TRUE;
    }
    DWORD err=GetLastError();free(c);return invalid(err);
}
int mvdm_command_native_child_capture_host_command(PCSTR cmd,WORD es,WORD eo,WORD ss,WORD bp,BYTE drive)
{return cmd && bind_child((mvdm_command_capture_input){cmd,0,0,0,es,eo,ss,bp,drive,MVDM_COMMAND_SERVICE_INTERACTIVE});}
int mvdm_command_native_child_capture_guest(WORD ds,WORD si,WORD es,WORD eo,WORD ss,WORD bp,BYTE drive)
{return bind_child((mvdm_command_capture_input){NULL,0,ds,si,es,eo,ss,bp,drive,MVDM_COMMAND_SERVICE_NONE});}
PCSTR mvdm_command_native_child_command(void){capture *c=pending();return c?c->view.command:NULL;}
PCSTR mvdm_command_native_child_environment(void){capture *c=pending();return c?c->view.environment:NULL;}
int mvdm_command_native_child_execute(PCSTR exe)
{
    capture *c=pending();
    if(!c || !exe || strnlen(exe,MAX_PATH)==MAX_PATH || strlen(c->text)>=sizeof c->args)return invalid(ERROR_BAD_FORMAT);
    memcpy(c->args,c->text,strlen(c->text)+1);
    memmove(c->text,exe,strlen(exe)+1);
    c->view.service=MVDM_COMMAND_SERVICE_EXECUTE;return TRUE;
}
void mvdm_command_native_child_apply(compat_command_child_request *r)
{
    capture *c=pending();
    if(c){
        r->directory=c->cwd;r->guest_directory=c->guest;r->service=c->view.service;
        r->service_tail=r->service==MVDM_COMMAND_SERVICE_EXECUTE?c->args:NULL;
        if(!r->service && c->resolved[0])r->command=c->resolved;
    }
}
const ULONG *mvdm_command_native_child_prepare_launch(void)
{
    capture *c=pending();
    if(!c){SetLastError(ERROR_INVALID_STATE);return NULL;}
    if(!c->view.service && compat_guest_fs_active() &&
        guest_map_command(c->text,c->vars,CP_OEMCP,c->resolved,sizeof c->resolved))return NULL;
    return c->view.standard_handles;
}
BOOL mvdm_command_native_child_is_dos(WORD ds,WORD si,WORD es)
{
    DWORD error=GetLastError(),type;
    char line[124],vars[32768];
    WCHAR image[MAX_PATH];
    char *cr=read_guest(0,ds,si,line,sizeof line)?memchr(line,'\r',sizeof line):NULL;
    if(cr)*cr=0;
    BOOL dos=cr && environment_size(0,es,0,vars) && guest_executable(line,vars,CP_OEMCP,image) &&
             GetBinaryTypeW(image,&type) && type==SCS_DOS_BINARY;
    SetLastError(error);return dos;
}
DWORD mvdm_vm_command_snapshot(uint32_t address,uint32_t size,capture **cmd,ntvdm_vm_text **text)
{
    struct {DWORD regs,base,cwd,frame,length;} desc;
    DWORD regs[18];
    BYTE op;
    char dir[64],shell[MAX_PATH];
    if(!cmd || !text)return ERROR_INVALID_PARAMETER;
    *cmd=NULL;*text=NULL;
    if(size!=sizeof desc)return ERROR_INVALID_DATA;
    if(!read_guest(address,0,0,&desc,size) || !read_guest(desc.regs,0,0,regs,sizeof regs) ||
       !read_guest(desc.base,(WORD)regs[10],(WORD)(regs[9]-1),&op,1) ||
       !read_guest(desc.cwd,0,0,dir,sizeof dir))return ERROR_INVALID_ADDRESS;
    if(op!=10 && op!=8)return ERROR_INVALID_FUNCTION;
    if(!memchr(dir,0,sizeof dir))return ERROR_BAD_PATHNAME;
    mvdm_command_capture_input in={.vm_linear_base=desc.base,.default_drive=(BYTE)regs[7],
        .command_segment=(WORD)regs[15],.command_offset=(WORD)regs[1],.environment_segment=(WORD)regs[14],
        .standard_segment=(WORD)regs[13],.standard_offset=(WORD)regs[2]};
    if(op==10 || (regs[7]&0xff00)){
        DWORD n=GetEnvironmentVariableA("COMSPEC",shell,sizeof shell);
        if(!n || n>=sizeof shell)return ERROR_BAD_ENVIRONMENT;
        in.service=MVDM_COMMAND_SERVICE_EXECUTE;
        if(op==10){in.service=MVDM_COMMAND_SERVICE_INTERACTIVE;in.host_command=shell;}
    }
    if(desc.length<sizeof(ntvdm_vm_text_header) || desc.length-sizeof(ntvdm_vm_text_header)>160*96*2)return ERROR_INVALID_DATA;
    const compat_command_services *ops=compat_command_current_services();
    mvdm_guest_location loc={0,0,TRUE};
    mvdm_guest_location_lease bytes;
    if(!ops->acquire_vm(&loc,desc.frame,desc.length,GUEST_MEMORY_ACCESS_READ,&bytes))return ERROR_INVALID_ADDRESS;
    DWORD rc=ntvdm_vm_text_create(bytes.bytes,desc.length,text);
    if(!ops->release_location(&bytes,FALSE))rc=ERROR_INVALID_ADDRESS;
    if(!rc && !mvdm_command_capture_create(&in,cmd))rc=GetLastError();
    if(rc){ntvdm_vm_text_destroy(*text);*text=NULL;}
    else StringCchPrintfA((*cmd)->guest,MAX_PATH,"%c:\\%s",'A'+in.default_drive,dir);
    return rc;
}
