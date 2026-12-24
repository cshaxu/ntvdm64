/* Original handler/converters, controlled public NetAPI response. */
#include "xactsrvp.h"
#include <remdef.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
static BOOL expect_domain;
static unsigned mode,calls,frees,failures,checks;
static SERVER_INFO_100 info0={500,L"ALPHA"};
static SERVER_INFO_101 info1[]={
    {500,L"BETA",6,1,SV_TYPE_SERVER,L"COMMENT"},
    {500,L"GAMMA",6,2,SV_TYPE_SERVER,L"NEXT"}
};
static USE_INFO_1 useInfo={L"M:",L"\\\\HOST\\\x4e2d",L"K",1,2,3,4};
static USE_INFO_1 mixed[]={
    {L"012345678",L"\\\\a\\b"},
    {L"N:",L"\\\\host\\nested\\path"},
    {L"M:",L"\\\\HOST\\\x8868"}
};
NET_API_STATUS WINAPI fixture_use_enum(LPCWSTR server,DWORD level,LPBYTE *out,DWORD bytes,
    LPDWORD read,LPDWORD total,LPDWORD resume)
{
    ++calls;
    if(server || level!=1 || !bytes || resume)++failures;
    if(mode==7){
        *out=(LPBYTE)mixed;
        *read=*total=ARRAYSIZE(mixed);
        return NERR_Success;
    }
    *out=(LPBYTE)&useInfo;
    *read=1;*total=mode?2:1;
    return mode?ERROR_MORE_DATA:NERR_Success;
}
NET_API_STATUS WINAPI fixture_server_enum(LPCWSTR server,DWORD level,LPBYTE *out,DWORD bytes,
    LPDWORD read,LPDWORD total,DWORD type,LPCWSTR domain,LPDWORD resume)
{
    if(!bytes || type!=SV_TYPE_ALL || (expect_domain ? (!domain || wcscmp(domain,L"DOMAIN")) : domain!=NULL))++failures;
    ++calls;if(server || resume || (level!=100 && level!=101))++failures;
    *out=level==100?(LPBYTE)&info0:(LPBYTE)&info1;
    *read=mode==4?0:(mode==6||mode==7)?2:1;*total=mode==3?3:*read;
    if(mode==5)RaiseException(EXCEPTION_ACCESS_VIOLATION,0,0,NULL);
    return mode==1?ERROR_ACCESS_DENIED:mode==3?ERROR_MORE_DATA:0;
}
NET_API_STATUS WINAPI fixture_net_free(LPVOID p)
{
    if(p!=&info0 && p!=&info1 && p!=&useInfo && p!=mixed)++failures;
    ++frees;return 0;
}
static void check(int good,const char *name)
{++checks;if(!good)++failures;printf("%s %s\n",good?"PASS":"FAIL",name);}
static void run(unsigned m,WORD level,WORD capacity,BOOL private_transport,BOOL with_domain)
{
    XS_PARAMETER_HEADER h={0};XS_NET_SERVER_ENUM_2 p={0};
    BYTE buffer[1026];memset(buffer,0xa5,sizeof(buffer));
    expect_domain=with_domain;
    mode=m;calls=frees=0;
    h.Converter=0xbeef;
    h.ClientTransportName=private_transport?L"private":NULL;
    SmbPutUshort(&p.Level,level);SmbPutUshort(&p.BufLen,capacity);
    SmbPutUlong(&p.Buffer,(ULONG)(ULONG_PTR)(buffer+1));
    SmbPutUlong(&p.ServerType,SV_TYPE_ALL);
    if(with_domain)
        SmbPutUlong(&p.Domain,(ULONG)(ULONG_PTR)"DOMAIN");
    NTSTATUS status=XsNetServerEnum2(&h,&p,level?REM16_server_info_1:REM16_server_info_0,NULL);
    check(status==0,"original handler NTSTATUS completion");
    /* Failed replies have no data; the original handler leaves Converter unused. */
    if(m==1 || m==5 || level>1 || private_transport)check(h.Converter==0xbeef,"early-failure unused converter preserved");
    check(buffer[0]==0xa5 && buffer[capacity+1]==0xa5,"output capacity canaries");
    if(private_transport)check(h.Status==ERROR_CALL_NOT_IMPLEMENTED && !calls && !frees && !p.BufLen,"private browser remains unavailable");
    else if(level>1)check(h.Status==ERROR_INVALID_LEVEL && !calls && !frees && !p.BufLen,"invalid level skips provider");
    else {
        check(calls==1 && frees==1,"public provider and exactly-once buffer retirement");
        if(m==1)check(h.Status==ERROR_ACCESS_DENIED && !p.BufLen && buffer[1]==0xa5,"native error with allocated buffer cleaned");
        else if(m==5)check(h.Status==ERROR_NOACCESS && !p.BufLen && buffer[1]==0xa5,"XP exception converted and allocated buffer cleaned");
        else if(capacity==1)check(h.Status==ERROR_MORE_DATA && !p.EntriesRead,"short buffer returns zero entries");
        else if(m==7) {
            check(!h.Status&&p.EntriesRead==1&&p.TotalAvail==1&&p.BufLen==31&&!h.Converter,
                  "oversized server name does not consume a row");
            check(!memcmp(buffer+1,"GAMMA",6)&&SmbGetUlong(buffer+23)==26&&!memcmp(buffer+27,"NEXT",5),
                  "second server survives a rejected first row");
        }
        else if(m==6) {
            /* Two 26-byte rows plus eight and five trailing bytes. */
            check(p.EntriesRead==2 && p.TotalAvail==2,"two fixed server rows");
            check(h.Status==(capacity==64?ERROR_MORE_DATA:0) && !h.Converter &&
                p.BufLen==capacity,"missing final comment reports partial data");
            check(!memcmp(buffer+27,"GAMMA",6) && SmbGetUlong((LPDWORD)(buffer+23))==capacity-8 &&
                !memcmp(buffer+1+capacity-8,"COMMENT",8),"separate row and first offset");
            check(SmbGetUlong((LPDWORD)(buffer+49))==(capacity==64?0:52) &&
                (capacity==64 || !memcmp(buffer+53,"NEXT",5)),"second offset and missing terminator");
        }
        else if(m==4)check(!h.Status && !p.EntriesRead && !p.TotalAvail && !p.BufLen,"empty enumeration");
        else {
            check(h.Status==(m==3?ERROR_MORE_DATA:0) && p.EntriesRead==1 && p.TotalAvail==(m==3?3:1),"converted count and continuation status");
            check(!strcmp((char*)buffer+1,level?"BETA":"ALPHA"),"original native-to-RAP name conversion");
            if(level) {
                check(memcmp(buffer+1+16,"\x06\x01",2)==0,"original version fields");
                check(p.BufLen==34 && h.Converter==capacity-34 &&
                    SmbGetUlong((LPDWORD)(buffer+23))==capacity-8 &&
                    !memcmp(buffer+27,"COMMENT",8),"packed server comment and converter");
            } else check(!h.Converter && p.BufLen==16,"fixed server row size");
        }
    }
}
/* B9BzzWWWW: local name, pad, two 32-bit offsets and four WORDs. */
static void use_enum(int gap,BOOL partial)
{
    XS_PARAMETER_HEADER h={0};XS_NET_USE_ENUM p={0};
    BYTE buffer[256],*data=buffer+1;
    static const char remote[]="\\\\HOST\\\x92\x86"; /* CP932 U+4E2D */
    int bytes=sizeof(remote);
    int needed=26+bytes+2,capacity=needed+gap;
    memset(buffer,0xa5,sizeof(buffer));
    calls=frees=0;mode=partial;
    SmbPutUshort(&p.Level,1);SmbPutUshort(&p.BufLen,capacity);
    SmbPutUlong(&p.Buffer,(ULONG)(ULONG_PTR)data);
    check(XsNetUseEnum(&h,&p,REM16_use_info_1,NULL)==0,"use enum completed");
    check(calls==1 && frees==1,"use result freed once including partial response");
    check(buffer[0]==0xa5 && data[capacity]==0xa5,"use output capacity canaries");
    check(h.Status==(partial?ERROR_MORE_DATA:0) && p.EntriesRead==1 &&
          p.TotalAvail==(partial?2:1),"use counts and native continuation");
    check(!memcmp(data,"M:",3) && !memcmp(data+18,"\1\0\2\0\3\0\4\0",8),"use fixed fields");
    check(h.Converter==(gap>100?gap:0) && p.BufLen==capacity-h.Converter,"use packing adjustment");
    check(SmbGetUlong((LPDWORD)(data+10))==capacity-bytes &&
          p.BufLen==(gap>100?needed:capacity) && !memcmp(data+p.BufLen-bytes,remote,bytes),
          "use CP932 name and offset");
    if(gap<0)
        check(!SmbGetUlong((LPDWORD)(data+14)),"one byte short leaves last offset null");
    else
        check(SmbGetUlong((LPDWORD)(data+14))==capacity-bytes-2 &&
              !memcmp(data+26+(gap>100?0:gap),"K",2),"use final string offset");
}
static void filtered_uses(WORD capacity)
{
    BYTE buffer[202],*data=buffer+1;
    XS_PARAMETER_HEADER h={0};
    XS_NET_USE_ENUM q={0};
    static const char remote[]="\\\\HOST\\\x95\x5c"; /* CP932 trail byte is not a separator. */
    memset(buffer,0xa5,sizeof(buffer));
    mode=7;calls=frees=0;
    q.Level=1;q.Buffer=data;q.BufLen=capacity;
    check(!XsNetUseEnum(&h,&q,REM16_use_info_1,NULL)&&!h.Status,"mixed use conversion completed");
    check(calls==1&&frees==1&&buffer[0]==0xa5&&data[capacity]==0xa5,"mixed use bounds and lifetime");
    check(q.EntriesRead==1&&q.TotalAvail==1&&!memcmp(data,"M:",3),"invalid uses do not consume rows");
    check(!h.Converter&&q.BufLen==capacity&&!SmbGetUlong(data+14),"absent last field prevents packing");
    check(SmbGetUlong(data+10)==capacity-sizeof(remote)&&
          !memcmp(data+capacity-sizeof(remote),remote,sizeof(remote)),"invalid uses do not consume strings");
}
int main(void)
{
    filtered_uses(36);filtered_uses(200);
    use_enum(0,FALSE);use_enum(-1,FALSE);use_enum(128,FALSE);use_enum(0,TRUE);
    use_enum(100,FALSE);use_enum(101,FALSE);
    run(6,1,64,FALSE,FALSE);run(6,1,65,FALSE,FALSE);
    for(BOOL with_domain=FALSE;with_domain<=TRUE;++with_domain){
        run(0,0,1024,FALSE,with_domain);run(0,1,1024,FALSE,with_domain);run(1,0,1024,FALSE,with_domain);
        run(0,2,1024,FALSE,with_domain);run(0,0,1,FALSE,with_domain);run(3,0,1024,FALSE,with_domain);
        run(5,0,1024,FALSE,with_domain);run(4,0,1024,FALSE,with_domain);run(0,0,1024,TRUE,with_domain);
    }
    info1[0].sv101_name=L"ABCDEFGHIJKLMNOP";
    run(7,1,31,FALSE,FALSE);
    printf("SERVER_ENUM checks=%u failures=%u\n",checks,failures);
    return failures?1:0;
}
