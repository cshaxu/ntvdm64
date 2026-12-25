#include "../xp-abi/xactsrvp.h"
#include <winternl.h>

/* RAP is an unaligned, little-endian protocol. The x86 caller fixes up
   offsets into segmented pointers after the NetAPI storage is gone. */
typedef struct {BYTE *rows; DWORD fixed,tail;} compat_redirector_output;
static WORD compat_redirector_narrow(DWORD v){return (WORD)min(v,MAXWORD);}
static PWSTR compat_redirector_decode(const void *bytes,int size,int *units)
{
    int n=bytes?MultiByteToWideChar(CP_OEMCP,0,bytes,size,NULL,0):0;
    if(units)*units=n;
    if(!n)return NULL;
    PWSTR s=LocalAlloc(LMEM_FIXED,n*sizeof *s);
    if(!s || MultiByteToWideChar(CP_OEMCP,0,bytes,size,s,n))return s;
    LocalFree(s);
    return NULL;
}
static DWORD compat_redirector_encode(PCWSTR src,void *dst,DWORD capacity)
{ return src?WideCharToMultiByte(CP_OEMCP,0,src,-1,dst,capacity,NULL,NULL):0; }
static BOOL compat_redirector_push(compat_redirector_output *o,BYTE *field,PCWSTR s)
{
    if(!s)return TRUE;
    DWORD n=compat_redirector_encode(s,NULL,0);
    if(!n || n>o->tail-o->fixed)return FALSE;
    o->tail-=n;
    if(!compat_redirector_encode(s,o->rows+o->tail,n))return FALSE;
    SmbPutUlong(field,o->tail);
    return TRUE;
}
static NTSTATUS compat_redirector_reply(XS_PARAMETER_HEADER *header,DWORD result,BYTE *net)
{
    if(net)NetApiBufferFree(net);
    header->Status=(WORD)result;
    return STATUS_SUCCESS;
}
#define COMPAT_REDIRECTOR_RAP(name) NTSTATUS name(XS_PARAMETER_HEADER *h,void *args,char *format,char *aux)
#pragma warning(push)
#pragma warning(disable:4100)
COMPAT_REDIRECTOR_RAP(XsNetMessageBufferSend)
{
    XS_NET_MESSAGE_BUFFER_SEND *q=args;
    int units;
    PWSTR to=compat_redirector_decode(q->Recipient,-1,NULL),msg=compat_redirector_decode(q->Buffer,q->BufLen,&units);
    DWORD rc=msg && to?NetMessageBufferSend(NULL,to,NULL,(BYTE *)msg,units*sizeof(WCHAR)):NERR_NoRoom;
    LocalFree(to);
    LocalFree(msg);
    return compat_redirector_reply(h,rc,NULL);
}
COMPAT_REDIRECTOR_RAP(XsNetUseDel)
{
    XS_NET_USE_DEL *q=args;
    PWSTR share=compat_redirector_decode(q->UseName,-1,NULL);
    DWORD rc=share?NetUseDel(NULL,share,q->Force):ERROR_NOT_ENOUGH_MEMORY;
    LocalFree(share);
    return compat_redirector_reply(h,rc,NULL);
}
COMPAT_REDIRECTOR_RAP(XsNetUseAdd)
{
    XS_NET_USE_ADD *q=args;
    BYTE *row=q->Buffer;
    if(q->Level!=1)return compat_redirector_reply(h,ERROR_INVALID_LEVEL,NULL);
    if(q->BufLen<26)return compat_redirector_reply(h,NERR_BufTooSmall,NULL);
    if(!memchr(row,0,9))return compat_redirector_reply(h,NERR_InternalError,NULL);
    USE_INFO_1 u={0};
    u.ui1_local=compat_redirector_decode(row,-1,NULL);
    if(!u.ui1_local)return compat_redirector_reply(h,ERROR_NOT_ENOUGH_MEMORY,NULL);
    u.ui1_status=SmbGetUshort(row+18);
    u.ui1_asg_type=(DWORD)(SHORT)SmbGetUshort(row+20);
    u.ui1_refcount=SmbGetUshort(row+22);
    u.ui1_usecount=SmbGetUshort(row+24);
    PWSTR *strings[]={&u.ui1_remote,&u.ui1_password};
    BYTE *pos=row+26;
    DWORD rc=0;
    for(unsigned i=0;i<ARRAYSIZE(strings);i++){
        if(!SmbGetUlong(row+10+i*4))continue;
        BYTE *nul=memchr(pos,0,row+q->BufLen-pos);
        if(!nul){rc=NERR_InternalError;break;}
        *strings[i]=compat_redirector_decode(pos,-1,NULL);
        if(!*strings[i]){rc=ERROR_NOT_ENOUGH_MEMORY;break;}
        pos=nul+1;
    }
    if(!rc)rc=NetUseAdd(NULL,1,(BYTE *)&u,NULL);
    LocalFree(u.ui1_password);
    LocalFree(u.ui1_remote);
    LocalFree(u.ui1_local);
    return compat_redirector_reply(h,rc,NULL);
}
static BOOL compat_redirector_use_row(compat_redirector_output *out,BYTE *row,const USE_INFO_1 *src,BOOL details)
{
    BOOL ok=compat_redirector_push(out,row+10,src->ui1_remote);
    if(!details)return ok;
    SmbPutUshort(row+18,src->ui1_status);
    SmbPutUshort(row+20,src->ui1_asg_type);
    SmbPutUshort(row+22,src->ui1_refcount);
    SmbPutUshort(row+24,src->ui1_usecount);
    return compat_redirector_push(out,row+14,src->ui1_password) && ok;
}
/* Keep wire offsets relative to the original buffer. The guest subtracts
   Converter only when the final variable field was present. */
static WORD compat_redirector_compact(compat_redirector_output *out,DWORD space)
{
    DWORD gap=out->tail-out->fixed;
    if(gap<=100)return 0;
    memmove(out->rows+out->fixed,out->rows+out->tail,space-out->tail);
    return (WORD)gap;
}
COMPAT_REDIRECTOR_RAP(XsNetUseGetInfo)
{
    XS_NET_USE_GET_INFO *q=args;
    if(q->Level>1)return compat_redirector_reply(h,ERROR_INVALID_LEVEL,NULL);
    PWSTR name=compat_redirector_decode(q->UseName,-1,NULL);
    BYTE *buf=NULL;
    DWORD rc=name?NetUseGetInfo(NULL,name,q->Level,&buf):ERROR_NOT_ENOUGH_MEMORY;
    LocalFree(name);
    h->Converter=0;
    if(!rc){
        USE_INFO_1 *info=(USE_INFO_1 *)buf;
        compat_redirector_output o={q->Buffer,q->Level?26:14,q->BufLen};
        DWORD extra=q->Level?compat_redirector_encode(info->ui1_password,NULL,0):0;
        q->TotalAvail=compat_redirector_narrow(o.fixed+extra+compat_redirector_encode(info->ui1_remote,NULL,0));
        if(o.fixed>o.tail)rc=NERR_BufTooSmall;
        else{
            ZeroMemory(o.rows,o.fixed);
            if(!compat_redirector_encode(info->ui1_local?info->ui1_local:L"",o.rows,9) ||
               !compat_redirector_use_row(&o,o.rows,info,q->Level))rc=ERROR_MORE_DATA;
            else if(SmbGetUlong(o.rows+(q->Level?14:10))){
                h->Converter=compat_redirector_compact(&o,q->BufLen);
                q->BufLen-=h->Converter;
            }
            return compat_redirector_reply(h,rc,buf);
        }
    }
    q->BufLen=0;
    return compat_redirector_reply(h,rc,buf);
}
/* Parse separators before OEM conversion. A CP932 trail byte may be 0x5c. */
static BOOL compat_redirector_share_name(PCWSTR name)
{
    if(!name)return TRUE;
    if(name[0]!=L'\\' || name[1]!=L'\\')return FALSE;
    PCWSTR slash=wcschr(name+2,L'\\');
    if(!slash || slash==name+2 || !slash[1] || wcschr(slash+1,L'\\'))return FALSE;
    return WideCharToMultiByte(CP_OEMCP,0,name+2,(int)(slash-name-2),NULL,0,NULL,NULL)<=MAX_PATH &&
           compat_redirector_encode(slash+1,NULL,0)<=MAX_PATH+1;
}
static void compat_redirector_server_row(compat_redirector_output *o,BYTE *dst,SERVER_INFO_101 *item,BOOL details,DWORD *status)
{
    if(!details)return;
    dst[16]=(BYTE)item->sv101_version_major;
    dst[17]=(BYTE)item->sv101_version_minor;
    SmbPutUlong(dst+18,item->sv101_type);
    if(!compat_redirector_push(o,dst+22,item->sv101_comment))*status=ERROR_MORE_DATA;
}
static NTSTATUS compat_redirector_rows(XS_PARAMETER_HEADER *h,XS_NET_USE_ENUM *q,XS_NET_SERVER_ENUM_2 *servers)
{
    DWORD level=q->Level,space=q->BufLen,total=0,count=0,rc;
    q->BufLen=q->TotalAvail=q->EntriesRead=0;
    if(level>1)return compat_redirector_reply(h,ERROR_INVALID_LEVEL,NULL);
    if(servers && h->ClientTransportName)return compat_redirector_reply(h,ERROR_CALL_NOT_IMPLEMENTED,NULL);
    PWSTR domain=NULL;
    if(servers && servers->Domain && !(domain=compat_redirector_decode(servers->Domain,-1,NULL)))
        return compat_redirector_reply(h,ERROR_NOT_ENOUGH_MEMORY,NULL);
    BYTE *buf=NULL;
    __try {
        if(servers)rc=NetServerEnum(NULL,level+100,&buf,MAX_PREFERRED_LENGTH,&count,&total,servers->ServerType,domain,NULL);
        else rc=NetUseEnum(NULL,level,&buf,MAX_PREFERRED_LENGTH,&count,&total,NULL);
    } __except(EXCEPTION_EXECUTE_HANDLER){rc=ERROR_NOACCESS;}
    LocalFree(domain);
    if(rc && rc!=ERROR_MORE_DATA)return compat_redirector_reply(h,rc,buf);
    DWORD width=level?26:servers?16:14;
    size_t step=servers?(level?sizeof(SERVER_INFO_101):sizeof(SERVER_INFO_100)):
        (level?sizeof(USE_INFO_1):sizeof(USE_INFO_0));
    compat_redirector_output out={q->Buffer,0,space};
    DWORD last=0;
    for(unsigned i=0;i<count && out.fixed+width<=out.tail;i++){
        BYTE row[26]={0},*item=buf+i*step;
        SERVER_INFO_101 *server=(SERVER_INFO_101 *)item;
        USE_INFO_1 *use=(USE_INFO_1 *)item;
        PCWSTR name=servers?server->sv101_name:use->ui1_local;
        if(!compat_redirector_encode(name?name:L"",row,servers?16:9) || (!servers&&!compat_redirector_share_name(use->ui1_remote))){
            if(total)--total;
            continue;
        }
        BYTE *dst=out.rows+out.fixed;
        out.fixed+=width;
        if(servers)compat_redirector_server_row(&out,row,server,level,&rc);
        else compat_redirector_use_row(&out,row,use,level);
        memcpy(dst,row,width);
        ++q->EntriesRead;
        if(!servers || level)last=SmbGetUlong(row+(servers?22:level?14:10));
    }
    q->TotalAvail=compat_redirector_narrow(total);
    if(total>q->EntriesRead)rc=ERROR_MORE_DATA;
    h->Converter=0;
    q->BufLen=(WORD)out.fixed;
    if(out.fixed && out.tail<space){
        if(!rc && last)h->Converter=compat_redirector_compact(&out,space);
        q->BufLen=(WORD)(space-h->Converter);
    }
    return compat_redirector_reply(h,rc,buf);
}
COMPAT_REDIRECTOR_RAP(XsNetServerEnum2)
{
    XS_NET_USE_ENUM prefix;
    memcpy(&prefix,args,sizeof prefix);
    NTSTATUS status=compat_redirector_rows(h,&prefix,args);
    memcpy(args,&prefix,sizeof prefix);
    return status;
}
COMPAT_REDIRECTOR_RAP(XsNetUseEnum){return compat_redirector_rows(h,args,NULL);}
static PCWSTR compat_redirector_service(PCWSTR s,unsigned from)
{
    static PCWSTR const aliases[][2]={{L"SERVER",L"LanmanServer"},{L"WORKSTATION",L"LanmanWorkstation"}};
    for(unsigned i=0;s && i<ARRAYSIZE(aliases);i++)
        if(CompareStringOrdinal(s,-1,aliases[i][from],-1,TRUE)==CSTR_EQUAL)return aliases[i][!from];
    return s;
}
COMPAT_REDIRECTOR_RAP(XsNetServiceControl)
{
    XS_NET_SERVICE_CONTROL *q=args;
    BYTE *data=NULL,row[88]={0};
    PWSTR name=compat_redirector_decode(q->Service,-1,NULL);
    DWORD rc=name?NetServiceControl(NULL,compat_redirector_service(name,0),(BYTE)q->OpCode,(BYTE)q->Arg,&data):ERROR_NOT_ENOUGH_MEMORY;
    LocalFree(name);
    SERVICE_INFO_2 *s=(SERVICE_INFO_2 *)data;
    if(!rc && q->BufLen<sizeof row)rc=NERR_BufTooSmall;
    if(!rc && (!compat_redirector_encode(compat_redirector_service(s->svci2_name,1),row,16) ||
        (s->svci2_text && !compat_redirector_encode(s->svci2_text,row+24,64))))rc=NERR_InternalError;
    if(!rc){
        DWORD state=s->svci2_status&SERVICE_INSTALL_STATE,code=s->svci2_code;
        BOOL pending=state==SERVICE_INSTALL_PENDING || state==SERVICE_UNINSTALL_PENDING;
        if(pending && SERVICE_NT_WAIT_GET(code)>SERVICE_MAXTIME)
            code=SERVICE_NT_CCP_CODE(SERVICE_MAXTIME,LOBYTE(code));
        else if(LOWORD(code)==ERROR_SERVICE_SPECIFIC_ERROR)code=s->svci2_specific_error;
        SmbPutUshort(row+16,s->svci2_status);
        SmbPutUlong(row+18,code);
        SmbPutUshort(row+22,s->svci2_pid);
        memcpy(q->Buffer,row,sizeof row);
    }
    q->BufLen=rc?0:sizeof row;
    return compat_redirector_reply(h,rc,data);
}
static void compat_redirector_settings502(WKSTA_INFO_502 *s,BYTE *b,WCHAR *flags)
{
    WORD fields[]={compat_redirector_narrow(s->wki502_char_wait),LOWORD(s->wki502_collection_time),
        HIWORD(s->wki502_collection_time),compat_redirector_narrow(s->wki502_maximum_collection_count),0,0,
        compat_redirector_narrow(s->wki502_keep_conn),600,compat_redirector_narrow(s->wki502_max_threads),compat_redirector_narrow(s->wki502_max_cmds),
        0,15,4096,64,compat_redirector_narrow(s->wki502_sess_timeout),512,12,8,100,60,5,512};
    memcpy(b+28,fields,sizeof fields);
    SmbPutUshort(b+80,1);
    SmbPutUshort(b+90,14);
    flags[0]=L'1'-!!s->wki502_use_opportunistic_locking;
    flags[4]=L'1'-!!s->wki502_buf_named_pipes;
    flags[5]=L'1'-!!s->wki502_use_lock_read_unlock;
    flags[19]=L'1'-!!s->wki502_use_512_byte_max_transfer;
    flags[21]=L'1'-!!s->wki502_use_encryption;
    flags[23]=L'1'-!!s->wki502_buf_files_deny_write;
    flags[24]=L'1'-!!s->wki502_buf_read_only_files;
    flags[27]=L'1'-!!s->wki502_force_core_create_mode;
}
COMPAT_REDIRECTOR_RAP(XsNetWkstaGetInfo)
{
    XS_NET_WKSTA_GET_INFO *q=args;
    DWORD size=q->BufLen,level=q->Level;
    q->BufLen=q->TotalAvail=0;
    BOOL brief=level==10;
    if(!brief && level>1)return compat_redirector_reply(h,ERROR_INVALID_LEVEL,NULL);
    BYTE *info=NULL,*options=NULL;
    DWORD rc=NetWkstaGetInfo(NULL,brief?100:101,&info);
    if(!rc && !brief)rc=NetWkstaGetInfo(NULL,502,&options);
    if(rc)return compat_redirector_reply(h,rc,info);
    WKSTA_INFO_100 *w=(WKSTA_INFO_100 *)info;
    WCHAR root[MAX_PATH]={0},flags[]=L"0111000121311100100000100020011020000000000000000000000";
    BYTE row[92]={0};
    if(!brief){
        if(GetSystemDirectoryW(root,MAX_PATH)>=MAX_PATH)root[0]=0;
        compat_redirector_settings502((WKSTA_INFO_502 *)options,row,flags);
        NetApiBufferFree(options);
    }
    row[brief?12:22]=(BYTE)w->wki100_ver_major;
    row[brief?13:23]=(BYTE)w->wki100_ver_minor;
    DWORD fixed=brief?22:level?92:82,pos=fixed;
    h->Converter=0;
    if(size>=fixed){
        memcpy(q->Buffer,row,fixed);
        q->BufLen=(WORD)size;
    }
    typedef struct {BYTE offset;PCWSTR str;} compat_redirector_part;
    compat_redirector_part detail[]={{82,L""},{86,L""},{6,root},{10,w->wki100_computername},{18,w->wki100_langroup},
        {76,flags},{72,L""},{14,L""}};
    compat_redirector_part compat_redirector_compact[]={{0,w->wki100_computername},{8,w->wki100_langroup},{4,L""},{14,L""},{18,L""}};
    compat_redirector_part *parts=brief?compat_redirector_compact:detail;
    unsigned count=brief?ARRAYSIZE(compat_redirector_compact):ARRAYSIZE(detail);
    for(unsigned i=level?0:2;i<count;i++){
        DWORD bytes=compat_redirector_encode(parts[i].str,NULL,0);
        if(bytes && pos+bytes<=size){
            SmbPutUlong(q->Buffer+parts[i].offset,pos);
            compat_redirector_encode(parts[i].str,q->Buffer+pos,bytes);
        }
        pos+=bytes;
    }
    q->TotalAvail=compat_redirector_narrow(pos+!brief);
    return compat_redirector_reply(h,size<fixed?NERR_BufTooSmall:size<q->TotalAvail?ERROR_MORE_DATA:0,info);
}
#pragma warning(pop)
void NetpCopyWStrToStr(char *dst,PCWSTR src)
{ if(!compat_redirector_encode(src,dst,(DWORD)wcslen(src)+1))dst[0]=0; }
DWORD NetpNtStatusToApiStatus(NTSTATUS s)
{
    if(s>=0 || (ULONG)s==0x80000025)return 0;
    if((ULONG)s==0xc0000023)return NERR_BufTooSmall;
    if((ULONG)s==0xc0000061)return ERROR_ACCESS_DENIED;
    return RtlNtStatusToDosError(s);
}
