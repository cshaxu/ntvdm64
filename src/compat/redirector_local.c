#include "xactsrvp.h"
#include <winternl.h>
/* VDMREDIR enters VrDllInitialize directly, without CRT heap startup. */

/* RAP sends fixed x86 rows followed by OEM bytes. String slots on the wire
   are offsets; the consumer performs the eventual segment conversion. */
typedef struct { BYTE *base; DWORD capacity,fixed,end,needed; } packet;
static int encoded(PCWSTR s)
{
    return s?WideCharToMultiByte(CP_OEMCP,0,s,-1,NULL,0,NULL,NULL):0;
}
static WCHAR *wide(PCSTR s)
{
    if(!s)return NULL;
    int count=MultiByteToWideChar(CP_OEMCP,0,s,-1,NULL,0);
    WCHAR *buf=count?LocalAlloc(LMEM_FIXED,sizeof(WCHAR)*count):NULL;
    if(buf && !MultiByteToWideChar(CP_OEMCP,0,s,-1,buf,count)){
        LocalFree(buf); return NULL;
    }
    return buf;
}
static BOOL field(void *out,int capacity,PCWSTR s)
{
    return s && WideCharToMultiByte(CP_OEMCP,0,s,-1,out,capacity,NULL,NULL)>0;
}
static void word(BYTE *p,WORD val){memcpy(p,&val,sizeof(val));}
static void dword(BYTE *p,DWORD val){memcpy(p,&val,sizeof(val));}
static WORD getword(const BYTE *p){ WORD v;memcpy(&v,p,2);return v; }
static DWORD getdword(const BYTE *p){ DWORD v;memcpy(&v,p,4);return v; }
static WORD limit(DWORD n){return (WORD)min(n,65535u);}
static BOOL append(packet *p,BYTE *slot,PCWSTR value)
{
    int n=encoded(value);
    if(!n)return !value;
    p->needed+=n;
    if(p->end-p->fixed<(DWORD)n)return FALSE;
    p->end-=n;
    if(!field(p->base+p->end,n,value))return FALSE;
    dword(slot,p->end);
    return TRUE;
}
static WORD finish(packet *p,XS_PARAMETER_HEADER *h)
{
    DWORD gap=p->end-p->fixed;
    h->Converter=0;
    if(!p->fixed || p->end==p->capacity)return (WORD)p->fixed;
    if(!h->Status && gap>100){
        memmove(p->base+p->fixed,p->base+p->end,p->capacity-p->end);
        h->Converter=(WORD)gap;
    }
    return (WORD)(p->capacity-h->Converter);
}
static NTSTATUS done(XS_PARAMETER_HEADER *h,DWORD status,void *data)
{
    if(data)NetApiBufferFree(data);
    h->Status=(WORD)status;
    return STATUS_SUCCESS;
}
#define HANDLER(fn,type) NTSTATUS fn(XS_PARAMETER_HEADER *h,void *args,char *format,char *aux) \
    { type *p=args; (void)format; (void)aux;
HANDLER(XsNetMessageBufferSend,XS_NET_MESSAGE_BUFFER_SEND)
    PWSTR recipient=wide(p->Recipient);
    int n=MultiByteToWideChar(CP_OEMCP,0,(PCSTR)p->Buffer,p->BufLen,NULL,0);
    PWSTR text=n?LocalAlloc(LMEM_FIXED,n*sizeof(WCHAR)):NULL;
    DWORD result=NERR_NoRoom;
    if(recipient && text && MultiByteToWideChar(CP_OEMCP,0,(PCSTR)p->Buffer,p->BufLen,text,n))
        result=NetMessageBufferSend(NULL,recipient,NULL,(BYTE *)text,n*sizeof(WCHAR));
    LocalFree(text);
    LocalFree(recipient);
    return done(h,result,NULL);
}
HANDLER(XsNetUseDel,XS_NET_USE_DEL)
    PWSTR name=wide(p->UseName);
    DWORD status=name?NetUseDel(NULL,name,p->Force):ERROR_NOT_ENOUGH_MEMORY;
    LocalFree(name);
    return done(h,status,NULL);
}
HANDLER(XsNetUseAdd,XS_NET_USE_ADD)
    if(p->Level!=1)return done(h,ERROR_INVALID_LEVEL,NULL);
    if(p->BufLen<26)return done(h,NERR_BufTooSmall,NULL);
    BYTE *b=p->Buffer,*tail=b+26,*end=b+p->BufLen;
    if(!memchr(b,0,9))return done(h,NERR_InternalError,NULL);
    USE_INFO_1 u={.ui1_local=wide((PCSTR)b),.ui1_status=getword(b+18),
        .ui1_asg_type=(DWORD)(SHORT)getword(b+20),.ui1_refcount=getword(b+22),.ui1_usecount=getword(b+24)};
    DWORD status=u.ui1_local?0:ERROR_NOT_ENOUGH_MEMORY;
    for(int i=0;i<2 && !status;i++){
        if(!getdword(b+10+4*i))continue;
        BYTE *endstr=memchr(tail,0,end-tail);
        if(!endstr){status=NERR_InternalError;break;}
        PWSTR *dest=i?&u.ui1_password:&u.ui1_remote;
        if(!(*dest=wide((PCSTR)tail)))status=ERROR_NOT_ENOUGH_MEMORY;
        tail=endstr+1;
    }
    if(!status)status=NetUseAdd(NULL,1,(LPBYTE)&u,NULL);
    LocalFree(u.ui1_local); LocalFree(u.ui1_remote); LocalFree(u.ui1_password);
    return done(h,status,NULL);
}
static BOOL pack_use(packet *p,BYTE *b,const USE_INFO_1 *u,WORD level)
{
    if(!field(b,9,u->ui1_local?u->ui1_local:L""))return FALSE;
    BOOL full=append(p,b+10,u->ui1_remote);
    if(level){
        if(!append(p,b+14,u->ui1_password))full=FALSE;
        word(b+18,(WORD)u->ui1_status);
        word(b+20,(WORD)u->ui1_asg_type);
        word(b+22,(WORD)u->ui1_refcount);
        word(b+24,(WORD)u->ui1_usecount);
    }
    return full;
}
HANDLER(XsNetUseGetInfo,XS_NET_USE_GET_INFO)
    if(p->Level>1)return done(h,ERROR_INVALID_LEVEL,NULL);
    PWSTR name=wide(p->UseName);
    LPBYTE data=NULL;
    DWORD status=name?NetUseGetInfo(NULL,name,p->Level,&data):ERROR_NOT_ENOUGH_MEMORY;
    LocalFree(name);
    h->Converter=0;
    if(!status){
        DWORD fixed=p->Level?26:14;
        USE_INFO_1 *u=(USE_INFO_1 *)data;
        packet out={p->Buffer,p->BufLen,fixed,p->BufLen,fixed};
        p->TotalAvail=limit(fixed+encoded(u->ui1_remote)+(p->Level?encoded(u->ui1_password):0));
        if(p->BufLen<fixed){status=NERR_BufTooSmall;p->BufLen=0;}
        else{
            memset(p->Buffer,0,fixed);
            if(!pack_use(&out,p->Buffer,u,p->Level))status=ERROR_MORE_DATA;
        }
    }else p->BufLen=0;
    return done(h,status,data);
}
static DWORD enumerate(BOOL server,XS_PARAMETER_HEADER *h,XS_NET_USE_ENUM *p,DWORD mask,PCSTR domain)
{
    DWORD level=p->Level,read=0,total=0,n=p->BufLen;
    p->BufLen=p->TotalAvail=p->EntriesRead=0;
    if(level>1)return ERROR_INVALID_LEVEL;
    if(server && h->ClientTransportName)return ERROR_CALL_NOT_IMPLEMENTED;
    DWORD row=level?26:server?16:14;
    PWSTR filter=wide(domain);
    if(domain && !filter)return ERROR_NOT_ENOUGH_MEMORY;
    LPBYTE data=NULL;
    DWORD status;
    __try {
        status=server?NetServerEnum(NULL,100+level,&data,MAX_PREFERRED_LENGTH,&read,&total,mask,filter,NULL):
            NetUseEnum(NULL,level,&data,MAX_PREFERRED_LENGTH,&read,&total,NULL);
    }__except(EXCEPTION_EXECUTE_HANDLER){status=ERROR_NOACCESS;}
    LocalFree(filter);
    if(!status || status==ERROR_MORE_DATA){
        p->TotalAvail=limit(total);
        p->EntriesRead=(WORD)min(n/row,read);
        if(p->EntriesRead<total)status=ERROR_MORE_DATA;
        DWORD fixed=row*p->EntriesRead;
        packet out={p->Buffer,n,fixed,n,fixed};
        if(fixed)memset(p->Buffer,0,fixed);
        for(UINT i=0;i<p->EntriesRead;i++){
            BYTE *b=p->Buffer+i*row;
            if(server){
                SERVER_INFO_101 *s=(SERVER_INFO_101 *)(data+i*(level?sizeof(SERVER_INFO_101):sizeof(SERVER_INFO_100)));
                if(!field(b,16,s->sv101_name))status=NERR_InternalError;
                if(level){
                    b[16]=(BYTE)s->sv101_version_major;
                    b[17]=(BYTE)s->sv101_version_minor;
                    dword(b+18,s->sv101_type);
                    if(!append(&out,b+22,s->sv101_comment))status=ERROR_MORE_DATA;
                }
            }else{
                const USE_INFO_1 *u=(const USE_INFO_1 *)(data+i*(level?sizeof(USE_INFO_1):sizeof(USE_INFO_0)));
                /* Use enumeration counts a returned row even when a trailing string did not fit. */
                pack_use(&out,b,u,(WORD)level);
            }
        }
        h->Status=(WORD)status;
        p->BufLen=finish(&out,h);
    }
    if(data)NetApiBufferFree(data);
    return status;
}
HANDLER(XsNetServerEnum2,XS_NET_SERVER_ENUM_2)
    XS_NET_USE_ENUM rows;
    memcpy(&rows,p,sizeof(rows));
    DWORD status=enumerate(TRUE,h,&rows,p->ServerType,p->Domain);
    memcpy(p,&rows,sizeof(rows));
    return done(h,status,NULL);
}
HANDLER(XsNetUseEnum,XS_NET_USE_ENUM)
    return done(h,enumerate(FALSE,h,p,0,NULL),NULL);
}
static PCWSTR service_name(PCWSTR name,BOOL to_native)
{
    if(!name)return NULL;
    static const struct { PCWSTR legacy,modern; } names[]={
        {L"SERVER",L"LanmanServer"},{L"WORKSTATION",L"LanmanWorkstation"}
    };
    for(UINT i=0;i<_countof(names);i++){
        if(CompareStringOrdinal(name,-1,to_native?names[i].legacy:names[i].modern,-1,TRUE)==CSTR_EQUAL)
            return to_native?names[i].modern:names[i].legacy;
    }
    return name;
}
HANDLER(XsNetServiceControl,XS_NET_SERVICE_CONTROL)
    PWSTR name=wide(p->Service);
    LPBYTE data=NULL;
    DWORD status=name?NetServiceControl(NULL,service_name(name,TRUE),(BYTE)p->OpCode,(BYTE)p->Arg,&data):ERROR_NOT_ENOUGH_MEMORY;
    LocalFree(name);
    BYTE row[88]={0};
    if(!status){
        const SERVICE_INFO_2 *s=(const SERVICE_INFO_2 *)data;
        if(p->BufLen<sizeof(row))status=NERR_BufTooSmall;
        else if(!field(row,16,service_name(s->svci2_name,FALSE)) ||
            (s->svci2_text && !field(row+24,64,s->svci2_text)))status=NERR_InternalError;
        else{
            DWORD code=s->svci2_code;
            DWORD state=s->svci2_status&SERVICE_INSTALL_STATE;
            if((state==SERVICE_INSTALL_PENDING || state==SERVICE_UNINSTALL_PENDING) &&
                SERVICE_NT_WAIT_GET(code)>SERVICE_MAXTIME)code=SERVICE_NT_CCP_CODE(SERVICE_MAXTIME,LOBYTE(code));
            else if(LOWORD(code)==ERROR_SERVICE_SPECIFIC_ERROR)code=s->svci2_specific_error;
            word(row+16,(WORD)s->svci2_status);
            dword(row+18,code);
            word(row+22,(WORD)s->svci2_pid);
            memcpy(p->Buffer,row,sizeof(row));
        }
    }
    p->BufLen=status?0:sizeof(row);
    return done(h,status,data);
}
static void workstation_settings(BYTE *row,const WKSTA_INFO_502 *w,WCHAR *bits)
{
    /* RAP 0/1 have the same 44-byte numeric block between the version
       fields and the logon server. All wire fields are little-endian. */
    const WORD tuning[]={
        limit(w->wki502_char_wait),LOWORD(w->wki502_collection_time),HIWORD(w->wki502_collection_time),
        limit(w->wki502_maximum_collection_count),0,0,limit(w->wki502_keep_conn),600,
        limit(w->wki502_max_threads),limit(w->wki502_max_cmds),0,15,4096,64,
        limit(w->wki502_sess_timeout),512,12,8,100,60,5,512
    };
    memcpy(row+28,tuning,sizeof(tuning));
    word(row+80,1);  /* mailslots */
    word(row+90,14); /* level 1 datagram buffers */
    static const BYTE offsets[]={0,4,5,19,21,23,24,27};
    BOOL flags[]={w->wki502_use_opportunistic_locking,w->wki502_buf_named_pipes,w->wki502_use_lock_read_unlock,
        w->wki502_use_512_byte_max_transfer,w->wki502_use_encryption,w->wki502_buf_files_deny_write,
        w->wki502_buf_read_only_files,w->wki502_force_core_create_mode};
    for(unsigned i=0;i<_countof(flags);i++)bits[offsets[i]]=flags[i]?L'0':L'1';
}
HANDLER(XsNetWkstaGetInfo,XS_NET_WKSTA_GET_INFO)
    WORD level=p->Level,capacity=p->BufLen;
    p->BufLen=p->TotalAvail=0;
    if(level>1 && level!=10)return done(h,ERROR_INVALID_LEVEL,NULL);
    LPBYTE data=NULL,settings=NULL;
    DWORD status=NetWkstaGetInfo(NULL,level==10?100:101,&data);
    if(!status && level!=10)status=NetWkstaGetInfo(NULL,502,&settings);
    if(!status){
        WKSTA_INFO_100 *w=(WKSTA_INFO_100 *)data;
        DWORD fixed=level==10?22:level?92:82;
        BYTE row[92]={0};
        WCHAR root[MAX_PATH]={0},bits[56]=L"0111000121311100100000100020011020000000000000000000000";
        if(level!=10){
            if(GetSystemDirectoryW(root,MAX_PATH)>=MAX_PATH)root[0]=0;
            workstation_settings(row,(WKSTA_INFO_502 *)settings,bits);
        }
        struct { BYTE offset; PCWSTR text; } longfields[]={
            {82,L""},{86,L""},{6,root},{10,w->wki100_computername},{18,w->wki100_langroup},
            {76,bits},{72,L""},{14,L""}
        },shortfields[]={{0,w->wki100_computername},{8,w->wki100_langroup},{4,L""},{14,L""},{18,L""}};
        BOOL brief=level==10;
        DWORD pos=fixed;
        h->Converter=0;
        if(capacity>=fixed){
            memcpy(p->Buffer,row,fixed);
            p->Buffer[brief?12:22]=(BYTE)w->wki100_ver_major;
            p->Buffer[brief?13:23]=(BYTE)w->wki100_ver_minor;
            p->BufLen=capacity;
        }
        for(UINT i=level?0:2;i<(brief?_countof(shortfields):_countof(longfields));i++){
            PCWSTR value=brief?shortfields[i].text:longfields[i].text;
            DWORD off=brief?shortfields[i].offset:longfields[i].offset;
            int bytes=encoded(value);
            if(bytes && pos+bytes<=capacity){
                dword(p->Buffer+off,pos);
                field(p->Buffer+pos,bytes,value);
            }
            pos+=bytes;
        }
        p->TotalAvail=limit(pos+!brief);
        if(capacity<fixed)status=NERR_BufTooSmall;
        else if(capacity<p->TotalAvail)status=ERROR_MORE_DATA;
    }
    if(settings)NetApiBufferFree(settings);
    return done(h,status,data);
}
void NetpCopyWStrToStr(char *dest,const WCHAR *text)
{
    /* The original caller allocates just one byte per UTF-16 code unit. */
    if(!field(dest,(int)wcslen(text)+1,text))*dest=0;
}
DWORD NetpNtStatusToApiStatus(NTSTATUS status)
{
    if(status>=0 || status==(NTSTATUS)0x80000025)return 0;
    switch((DWORD)status){
    case 0xc0000023:return NERR_BufTooSmall;
    case 0xc0000061:return ERROR_ACCESS_DENIED;
    default:return RtlNtStatusToDosError(status);
    }
}
