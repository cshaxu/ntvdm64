/* S2 parent-façade contract.  The runner supplies a new, build-owned leaf in
 * T478_EMBEDDING_ROOT.  This fixture refuses pre-existing input and
 * only removes the exact file it created. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

DWORD compat_guest_fs_product_path_a(LPCWSTR relative, LPSTR path, DWORD capacity)
{
    DWORD length;
    (void)relative;
    length=GetEnvironmentVariableA("T478_EMBEDDING_ROOT",path,capacity);
    if (!length || length>=capacity || length+11u>capacity) return ERROR_PATH_NOT_FOUND;
    if (path[length-1u]!='\\') { path[length++]='\\'; path[length]=0; }
    lstrcatA(path,"NTVDM.REG");
    return ERROR_SUCCESS;
}

DWORD compat_guest_fs_product_path_w(LPCWSTR relative, LPWSTR path, DWORD capacity)
{
    char file[MAX_PATH];
    DWORD rc=compat_guest_fs_product_path_a(relative,file,MAX_PATH);
    if(rc)return rc;
    return MultiByteToWideChar(CP_ACP,0,file,-1,path,capacity)?0:GetLastError();
}
#include "embedding_provider_path.h"
#include "../../../src/compat/wow/wow_registry_binding.c"
#include <setjmp.h>


static unsigned compat_wow_test_checks,compat_wow_test_failures,compat_wow_test_calls,compat_wow_test_updated;
static HKEY compat_wow_test_enum_override;
static jmp_buf compat_wow_test_budget;
static void compat_wow_test_check(int ok,const char *name){++compat_wow_test_checks;if(!ok){++compat_wow_test_failures;printf("FAIL %s\n",name);}}
static LONG compat_wow_test_enum_original(HKEY h,DWORD i,LPSTR n,DWORD c){if(++compat_wow_test_calls>16)longjmp(compat_wow_test_budget,1);return wow_registry_enum_key(compat_wow_test_enum_override?compat_wow_test_enum_override:h,i,n,c);}
static VOID UpdateEmbeddingKey(LPSTR name){compat_wow_test_check(!strcmp(name,"Alpha")||!strcmp(name,"Beta"),"valid original callback key");++compat_wow_test_updated;}
#undef RegEnumKey
#define RegEnumKey compat_wow_test_enum_original
#undef RegCreateKey
#undef RegSetValue
#undef RegCloseKey
#define RegCreateKey wow_registry_create_key
#define RegSetValue wow_registry_set_value
#define RegCloseKey wow_registry_close_key
static char szServerKey[]="protocol\\StdFileEditing\\server";
#define WOW32_strchr strchr
#include "embedding_exact.h"
static void compat_wow_test_enumeration(HKEY handle){compat_wow_test_calls=compat_wow_test_updated=0;compat_wow_test_enum_override=handle;if(!setjmp(compat_wow_test_budget)){UpdateEmbeddingAllKeys();compat_wow_test_check(compat_wow_test_calls==4&&compat_wow_test_updated==2,"original skip-too-long then end");}else compat_wow_test_check(0,"original enumeration terminates");}
int main(void){
 char path[MAX_PATH],data[1024],longname[271],name[32];DWORD written;HANDLE f;HKEY opened;LONG status;char profile[]="Description,Class,Server,Forms",out[32];LONG size;
 if(compat_guest_fs_product_path_a(L"",path,sizeof(path)))return 2;
 memset(longname,'x',270);longname[270]=0;
 sprintf_s(data,sizeof(data),"Windows Registry Editor Version 5.00\r\n[HKEY_CLASSES_ROOT\\Alpha]\r\n[HKEY_CLASSES_ROOT\\%s]\r\n[HKEY_CLASSES_ROOT\\Beta]\r\n",longname);
 f=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);if(f==INVALID_HANDLE_VALUE)return 3;
 if(!WriteFile(f,data,(DWORD)strlen(data),&written,NULL)){CloseHandle(f);DeleteFileA(path);return 4;}CloseHandle(f);
 compat_wow_test_check(compat_wow_shadow_registry_initialize(),"initialize actual shadow provider");
 compat_wow_test_enumeration(NULL);
 compat_wow_test_check(wow_registry_enum_key(HKEY_CLASSES_ROOT,0,name,2)==ERROR_MORE_DATA,"short name buffer unchanged error");
 compat_wow_test_check(wow_registry_enum_key(HKEY_CLASSES_ROOT,0,name,0)==ERROR_INVALID_HANDLE,"zero name capacity rejected");
 compat_wow_test_check(wow_registry_enum_key(HKEY_LOCAL_MACHINE,0,name,sizeof(name))==ERROR_INVALID_HANDLE,"no new HKLM root enumeration");
 status=wow_registry_open_key(HKEY_CLASSES_ROOT,"",&opened);compat_wow_test_check(status==ERROR_SUCCESS,"opened root control");
 if(!status){compat_wow_test_enumeration(opened);compat_wow_test_check(wow_registry_close_key(opened)==ERROR_SUCCESS,"close root control");compat_wow_test_check(wow_registry_enum_key(opened,0,name,sizeof(name))==ERROR_INVALID_HANDLE,"stale opened root rejected");}
 {
  ULONG_PTR saved_token=compat_wow_next_id;
  compat_wow_next_id=0x80000000u; /* first reserved key identity */
  opened=(HKEY)(ULONG_PTR)123;
  compat_wow_test_check(wow_registry_open_key(HKEY_CLASSES_ROOT,"",&opened)==ERROR_NOT_ENOUGH_MEMORY,"failed token publication");
  compat_wow_test_check(opened==NULL&&compat_wow_open_keys==NULL,"exhaustion publishes no open key");
  compat_wow_next_id=saved_token;
 }
 UpdateClassesRootSubKey("FromEmbedding",profile);
 compat_wow_test_check(profile[17]==0&&profile[24]==0,"original parser delimiter mutation retained");
 compat_wow_test_check(compat_wow_open_keys==NULL,"original parser closes both handles");
 memset(out,0xcc,sizeof(out));size=sizeof(out);status=wow_registry_query_value(HKEY_CLASSES_ROOT,"FromEmbedding",out,&size);
 compat_wow_test_check(status==ERROR_SUCCESS&&size==6&&!memcmp(out,"Class",6),"original class stored with terminator");
 memset(out,0xcc,sizeof(out));size=sizeof(out);status=wow_registry_query_value(HKEY_CLASSES_ROOT,"FromEmbedding\\protocol\\StdFileEditing\\server",out,&size);
 compat_wow_test_check(status==ERROR_SUCCESS&&size==7&&!memcmp(out,"Server",7),"original server stored with terminator");
 status=wow_registry_open_key(HKEY_CLASSES_ROOT,"FromEmbedding",&opened);compat_wow_test_check(status==ERROR_SUCCESS,"open legacy size control");
 if(!status){
  compat_wow_test_check(wow_registry_set_value(opened,NULL,REG_SZ,"Zero",0)==ERROR_SUCCESS,"legacy ignored size write");
  memset(out,0xcc,sizeof(out));size=sizeof(out);status=wow_registry_query_value(opened,NULL,out,&size);
  compat_wow_test_check(status==ERROR_SUCCESS&&size==5&&!memcmp(out,"Zero",5),"legacy size computed from string");
  compat_wow_test_check(wow_registry_close_key(opened)==ERROR_SUCCESS,"legacy control handle retired");
 }
 compat_wow_test_check(wow_registry_set_value(HKEY_CLASSES_ROOT,"Direct",REG_SZ,"Direct",999)==ERROR_SUCCESS,"legacy direct-root set");
 memset(out,0xcc,sizeof(out));size=sizeof(out);status=wow_registry_query_value(HKEY_CLASSES_ROOT,"Direct",out,&size);
 compat_wow_test_check(status==ERROR_SUCCESS&&size==7&&!memcmp(out,"Direct",7),"legacy direct-root query");
 compat_wow_test_check(wow_registry_delete_key(HKEY_CLASSES_ROOT,"Direct")==ERROR_SUCCESS,"legacy direct-root delete");
 size=sizeof(out);compat_wow_test_check(wow_registry_query_value(HKEY_CLASSES_ROOT,"Direct",out,&size)==ERROR_FILE_NOT_FOUND,"deleted root child absent");
 compat_wow_test_check(wow_registry_enum_key((HKEY)(ULONG_PTR)123,0,name,sizeof(name))==ERROR_INVALID_HANDLE,"foreign key rejected");
 status=wow_registry_open_key(HKEY_CLASSES_ROOT,"",&opened);
 compat_wow_test_check(status==ERROR_SUCCESS&&opened!=NULL,"root opened before shutdown");
 compat_wow_registry_binding_shutdown();
 compat_wow_shadow_registry_shutdown();
 compat_wow_test_check(wow_registry_enum_key(opened,0,name,sizeof(name))==ERROR_INVALID_HANDLE,"shutdown root rejected");
 /* The predefined root outlives the shadow image. No stale entry may be returned. */
 strcpy_s(name,sizeof(name),"untouched");
 status=wow_registry_enum_key(HKEY_CLASSES_ROOT,0,name,sizeof(name));
 compat_wow_test_check(status==ERROR_NO_MORE_ITEMS&&!strcmp(name,"untouched"),"shutdown clears predefined root");
 compat_wow_test_check(compat_wow_shadow_registry_initialize(),"restart persisted provider");
 memset(out,0xcc,sizeof(out));size=sizeof(out);status=wow_registry_query_value(HKEY_CLASSES_ROOT,"FromEmbedding",out,&size);
 compat_wow_test_check(status==ERROR_SUCCESS&&size==5&&!memcmp(out,"Zero",5),"legacy string survives persistence");
 memset(out,0xcc,sizeof(out));size=sizeof(out);status=wow_registry_query_value(HKEY_CLASSES_ROOT,"FromEmbedding\\protocol\\StdFileEditing\\server",out,&size);
 compat_wow_test_check(status==ERROR_SUCCESS&&size==7&&!memcmp(out,"Server",7),"original server survives persistence");
 compat_wow_registry_binding_shutdown();compat_wow_shadow_registry_shutdown();compat_wow_test_check(DeleteFileA(path),"fixture file retired");
 printf("EMBEDDING_ROOT checks=%u failures=%u\n",compat_wow_test_checks,compat_wow_test_failures);return compat_wow_test_failures?1:0;
}
