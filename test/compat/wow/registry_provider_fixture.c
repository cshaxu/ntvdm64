#define WIN32_NO_STATUS
#include <windows.h>
#undef WIN32_NO_STATUS
#include <stdio.h>
#include <string.h>
static const char *compat_wow_test_fixture_path;
DWORD compat_guest_fs_product_path_w(LPCWSTR relative, LPWSTR path, DWORD capacity)
{
    (void)relative;
    if (!compat_wow_test_fixture_path || strlen(compat_wow_test_fixture_path)>=capacity) return ERROR_INSUFFICIENT_BUFFER;
    return MultiByteToWideChar(CP_ACP,0,compat_wow_test_fixture_path,-1,path,capacity)?0:GetLastError();
}
#include "compat/wow/wow_registry.c"
#include "compat/wow/wow_registry_binding.c"
static HANDLE compat_wow_test_start_event;
static HKEY compat_wow_test_native_key, compat_wow_test_token;
static BOOL compat_wow_test_single_value(DWORD bytes)
{
    DWORD children, values, name_max, data_max;
    return ntvdm_shadow_reg_query_info_key(compat_wow_test_native_key,NULL,NULL,NULL,&children,NULL,NULL,
        &values,&name_max,&data_max,NULL,NULL)==ERROR_SUCCESS &&
        !children && values==1 && name_max==1 && data_max==bytes;
}

static DWORD WINAPI compat_wow_test_reader(void *argument)
{
    unsigned i;
    if (WaitForSingleObject(compat_wow_test_start_event,5000)!=WAIT_OBJECT_0) return 1;
    for(i=0;i<500;++i) {
        char value[32]; DWORD size=sizeof(value), type=0;
        LONG result=argument ? wow_registry_query_value_ex(compat_wow_test_token,"V",NULL,&type,(BYTE *)value,&size) :
            ntvdm_shadow_reg_query_value_ex(compat_wow_test_native_key,"V",NULL,&type,(BYTE *)value,&size);
        if(result || type!=REG_SZ || !((size==2 && !strcmp(value,"A")) ||
            (size==9 && !strcmp(value,"BBBBBBBB")))) return 2;
    }
    return 0;
}
static DWORD WINAPI compat_wow_test_writer(void *argument)
{
    unsigned i;
    (void)argument;
    if (WaitForSingleObject(compat_wow_test_start_event,5000)!=WAIT_OBJECT_0) return 3;
    for(i=0;i<32;++i) {
        HKEY temporary;
        const char *value=i%2 ? "BBBBBBBB" : "A";
        if(ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"Concurrent",&temporary) ||
            ntvdm_shadow_reg_set_value_ex(temporary,"V",0,REG_SZ,(const BYTE *)value,(DWORD)strlen(value)+1) ||
            ntvdm_shadow_reg_close_key(temporary)) return 4;
    }
    return 0;
}
/* Same binding, two queries and ANSI MULTI_SZ as GetSupportedFaxDrivers. */
#define COMPAT_WOW_TEST_WOW_PATH "Software\\Microsoft\\Windows NT\\CurrentVersion\\WOW\\"
#define COMPAT_WOW_TEST_FAX_PATH COMPAT_WOW_TEST_WOW_PATH "WowFax\\SupportedFaxDrivers"
static LONG compat_wow_test_fax_reader(void)
{
    HKEY key;
    BYTE data[5];
    DWORD size=0,type;
    LONG e=wow_registry_open_key_ex(HKEY_LOCAL_MACHINE,COMPAT_WOW_TEST_FAX_PATH,0,KEY_READ,&key);
    if(e)return e;
    if(wow_registry_query_value_ex(key,"DriverNames",NULL,&type,NULL,&size) ||
       type!=REG_MULTI_SZ || size!=sizeof(data) ||
       wow_registry_query_value_ex(key,"DriverNames",NULL,&type,data,&size) ||
       type!=REG_MULTI_SZ || size!=sizeof(data) || memcmp(data,"A\0B\0",sizeof(data)) ||
       wow_registry_close_key(key))return ERROR_INVALID_DATA;
    if(wow_registry_open_key_ex(HKEY_LOCAL_MACHINE,COMPAT_WOW_TEST_FAX_PATH,0,KEY_WRITE,&key)!=ERROR_ACCESS_DENIED ||
       wow_registry_open_key(HKEY_LOCAL_MACHINE,COMPAT_WOW_TEST_WOW_PATH "WowFaxOther",&key)!=ERROR_FILE_NOT_FOUND)
        return ERROR_INVALID_ACCESS;
    return 0;
}

int main(int argc,char **argv)
{
    static const char contents[]="Windows Registry Editor Version 5.00\r\n"
        "[HKEY_LOCAL_MACHINE\\" COMPAT_WOW_TEST_FAX_PATH "]\r\n\"DriverNames\"=hex(7):41,00,42,00,00\r\n"
        "[HKEY_LOCAL_MACHINE\\" COMPAT_WOW_TEST_WOW_PATH "WowFaxOther]\r\n"
        "[HKEY_CLASSES_ROOT\\Concurrent]\r\n\"V\"=\"A\"\r\n";
    HANDLE file, threads[5]; DWORD written, code; unsigned i;
    LARGE_INTEGER frequency, begin, end;
    BOOL caught=FALSE;
    if(argc!=2)return 5; compat_wow_test_fixture_path=argv[1];
    file=CreateFileA(compat_wow_test_fixture_path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE)return 6;
    if(!WriteFile(file,contents,sizeof(contents)-1,&written,NULL) || written!=sizeof(contents)-1)return 7;
    CloseHandle(file);
    if(!compat_wow_shadow_registry_initialize() ||
        ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"Concurrent",&compat_wow_test_native_key) ||
        wow_registry_open_key(HKEY_CLASSES_ROOT,"Concurrent",&compat_wow_test_token))return 8;
    {
        HKEY missing=compat_wow_test_native_key;
        if(ntvdm_shadow_reg_open_key_ex(HKEY_CLASSES_ROOT,"Absent",0,KEY_QUERY_VALUE,&missing)
                !=ERROR_FILE_NOT_FOUND || missing!=NULL)return 18;
    }
    LONG error=compat_wow_test_fax_reader();
    if(error){fprintf(stderr,"WOW fax reader error=%ld\n",error);return 21;}
    if(!compat_wow_test_single_value(2) || !*compat_wow_lookup(compat_wow_test_token) || wow_registry_close_key(compat_wow_test_native_key)!=ERROR_INVALID_HANDLE)return 19;
    compat_wow_test_start_event=CreateEventW(NULL,TRUE,FALSE,NULL); if(!compat_wow_test_start_event)return 9;
    for(i=0;i<4;++i) { threads[i]=CreateThread(NULL,0,compat_wow_test_reader,(void *)(ULONG_PTR)(i%2),0,NULL); if(!threads[i])return 10; }
    threads[4]=CreateThread(NULL,0,compat_wow_test_writer,NULL,0,NULL); if(!threads[4])return 10;
    QueryPerformanceFrequency(&frequency); QueryPerformanceCounter(&begin);
    SetEvent(compat_wow_test_start_event);
    if(WaitForMultipleObjects(5,threads,TRUE,30000)!=WAIT_OBJECT_0)return 11;
    QueryPerformanceCounter(&end);
    for(i=0;i<5;++i) { GetExitCodeThread(threads[i],&code); CloseHandle(threads[i]); if(code)return 12; }
    if(!compat_wow_test_single_value(9))return 20;
    __try {
        char value[32];
        (void)wow_registry_query_value_ex(compat_wow_test_token,"V",NULL,NULL,(BYTE *)value,(DWORD *)(ULONG_PTR)1);
    } __except(GetExceptionCode()==EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH) {
        caught=TRUE;
    }
    if(!caught)return 13;
    threads[0]=CreateThread(NULL,0,compat_wow_test_reader,(void *)1,0,NULL);
    if(!threads[0] || WaitForSingleObject(threads[0],5000)!=WAIT_OBJECT_0)return 14;
    GetExitCodeThread(threads[0],&code); CloseHandle(threads[0]); if(code)return 15;
    if(wow_registry_close_key(compat_wow_test_token) || ntvdm_shadow_reg_close_key(compat_wow_test_native_key))return 16;
    compat_wow_registry_binding_shutdown(); compat_wow_shadow_registry_shutdown();
    CloseHandle(compat_wow_test_start_event);
    if(!DeleteFileA(compat_wow_test_fixture_path))return 17;
    printf("PROVIDER concurrent_reads=2000 writes=32 native_and_wow=1 exception_unlock=1 absent_null=1 ms=%.3f\n",
        1000.0*(double)(end.QuadPart-begin.QuadPart)/(double)frequency.QuadPart);
    return 0;
}
