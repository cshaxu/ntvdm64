/* S2 parent-façade contract.  The runner supplies a new, build-owned leaf in
 * T478_EMBEDDING_ROOT.  This fixture refuses pre-existing input and
 * only removes the exact file it created. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

DWORD compat_product_path_a(LPCWSTR relative, LPSTR path, DWORD capacity)
{
    DWORD length;
    (void)relative;
    length=GetEnvironmentVariableA("T478_EMBEDDING_ROOT",path,capacity);
    if (!length || length>=capacity || length+11u>capacity) return ERROR_PATH_NOT_FOUND;
    if (path[length-1u]!='\\') { path[length++]='\\'; path[length]=0; }
    lstrcatA(path,"NTVDM.REG");
    return ERROR_SUCCESS;
}

DWORD compat_product_path_w(LPCWSTR relative, LPWSTR path, DWORD capacity)
{
    char file[MAX_PATH];
    DWORD rc=compat_product_path_a(relative,file,MAX_PATH);
    if(rc)return rc;
    return MultiByteToWideChar(CP_ACP,0,file,-1,path,capacity)?0:GetLastError();
}
#include "embedding_provider_path.h"
#include "../../../src/compat/wow_registry_binding.c"
#include <setjmp.h>


static unsigned checks,failures,calls,updated;
static HKEY enum_override;
static jmp_buf budget;
static void check(int ok,const char *name){++checks;if(!ok){++failures;printf("FAIL %s\n",name);}}
static LONG enum_original(HKEY h,DWORD i,LPSTR n,DWORD c){if(++calls>16)longjmp(budget,1);return wow_registry_enum_key(enum_override?enum_override:h,i,n,c);}
static VOID UpdateEmbeddingKey(LPSTR name){check(!strcmp(name,"Alpha")||!strcmp(name,"Beta"),"valid original callback key");++updated;}
#undef RegEnumKey
#define RegEnumKey enum_original
#undef RegCreateKey
#undef RegSetValue
#undef RegCloseKey
#define RegCreateKey wow_registry_create_key
#define RegSetValue wow_registry_set_value
#define RegCloseKey wow_registry_close_key
static char szServerKey[]="protocol\\StdFileEditing\\server";
#define WOW32_strchr strchr
#include "embedding_exact.h"
static void enumeration(HKEY handle){calls=updated=0;enum_override=handle;if(!setjmp(budget)){UpdateEmbeddingAllKeys();check(calls==4&&updated==2,"original skip-too-long then end");}else check(0,"original enumeration terminates");}
int main(void){
 char path[MAX_PATH],data[1024],longname[271],name[32];DWORD written;HANDLE f;HKEY opened;LONG status;char profile[]="Description,Class,Server,Forms",out[32];LONG size;
 if(compat_product_path_a(L"",path,sizeof(path)))return 2;
 memset(longname,'x',270);longname[270]=0;
 sprintf_s(data,sizeof(data),"Windows Registry Editor Version 5.00\r\n[HKEY_CLASSES_ROOT\\Alpha]\r\n[HKEY_CLASSES_ROOT\\%s]\r\n[HKEY_CLASSES_ROOT\\Beta]\r\n",longname);
 f=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);if(f==INVALID_HANDLE_VALUE)return 3;
 if(!WriteFile(f,data,(DWORD)strlen(data),&written,NULL)){CloseHandle(f);DeleteFileA(path);return 4;}CloseHandle(f);
 check(ntvdm_shadow_registry_initialize(),"initialize actual shadow provider");
 enumeration(NULL);
 check(wow_registry_enum_key(HKEY_CLASSES_ROOT,0,name,2)==ERROR_MORE_DATA,"short name buffer unchanged error");
 check(wow_registry_enum_key(HKEY_CLASSES_ROOT,0,name,0)==ERROR_INVALID_HANDLE,"zero name capacity rejected");
 check(wow_registry_enum_key(HKEY_LOCAL_MACHINE,0,name,sizeof(name))==ERROR_INVALID_HANDLE,"no new HKLM root enumeration");
 status=wow_registry_open_key(HKEY_CLASSES_ROOT,"",&opened);check(status==ERROR_SUCCESS,"opened root control");
 if(!status){enumeration(opened);check(wow_registry_close_key(opened)==ERROR_SUCCESS,"close root control");check(wow_registry_enum_key(opened,0,name,sizeof(name))==ERROR_INVALID_HANDLE,"stale opened root rejected");}
 {
  DWORD saved_token=wow_registry_next_token;
  wow_registry_next_token=0; /* bounded publication-exhaustion fault */
  opened=(HKEY)(ULONG_PTR)123;
  check(wow_registry_open_key(HKEY_CLASSES_ROOT,"",&opened)==ERROR_NOT_ENOUGH_MEMORY,"failed token publication");
  check(opened==NULL&&openKeys==NULL,"failed publication closes raw key");
  wow_registry_next_token=saved_token;
 }
 UpdateClassesRootSubKey("FromEmbedding",profile);
 check(profile[17]==0&&profile[24]==0,"original parser delimiter mutation retained");
 check(openKeys==NULL,"original parser closes both handles");
 memset(out,0xcc,sizeof(out));size=sizeof(out);status=wow_registry_query_value(HKEY_CLASSES_ROOT,"FromEmbedding",out,&size);
 check(status==ERROR_SUCCESS&&size==6&&!memcmp(out,"Class",6),"original class stored with terminator");
 memset(out,0xcc,sizeof(out));size=sizeof(out);status=wow_registry_query_value(HKEY_CLASSES_ROOT,"FromEmbedding\\protocol\\StdFileEditing\\server",out,&size);
 check(status==ERROR_SUCCESS&&size==7&&!memcmp(out,"Server",7),"original server stored with terminator");
 status=wow_registry_open_key(HKEY_CLASSES_ROOT,"FromEmbedding",&opened);check(status==ERROR_SUCCESS,"open legacy size control");
 if(!status){
  check(wow_registry_set_value(opened,NULL,REG_SZ,"Zero",0)==ERROR_SUCCESS,"legacy ignored size write");
  memset(out,0xcc,sizeof(out));size=sizeof(out);status=wow_registry_query_value(opened,NULL,out,&size);
  check(status==ERROR_SUCCESS&&size==5&&!memcmp(out,"Zero",5),"legacy size computed from string");
  check(wow_registry_close_key(opened)==ERROR_SUCCESS,"legacy control handle retired");
 }
 check(wow_registry_set_value(HKEY_CLASSES_ROOT,"Direct",REG_SZ,"Direct",999)==ERROR_SUCCESS,"legacy direct-root set");
 memset(out,0xcc,sizeof(out));size=sizeof(out);status=wow_registry_query_value(HKEY_CLASSES_ROOT,"Direct",out,&size);
 check(status==ERROR_SUCCESS&&size==7&&!memcmp(out,"Direct",7),"legacy direct-root query");
 check(wow_registry_delete_key(HKEY_CLASSES_ROOT,"Direct")==ERROR_SUCCESS,"legacy direct-root delete");
 size=sizeof(out);check(wow_registry_query_value(HKEY_CLASSES_ROOT,"Direct",out,&size)==ERROR_FILE_NOT_FOUND,"deleted root child absent");
 check(wow_registry_enum_key((HKEY)(ULONG_PTR)123,0,name,sizeof(name))==ERROR_INVALID_HANDLE,"foreign key rejected");
 wow_registry_binding_shutdown();ntvdm_shadow_registry_shutdown();check(wow_registry_enum_key(HKEY_CLASSES_ROOT,0,name,sizeof(name))==ERROR_INVALID_HANDLE,"shutdown root rejected");check(ntvdm_shadow_registry_initialize(),"restart persisted provider");
 memset(out,0xcc,sizeof(out));size=sizeof(out);status=wow_registry_query_value(HKEY_CLASSES_ROOT,"FromEmbedding",out,&size);
 check(status==ERROR_SUCCESS&&size==5&&!memcmp(out,"Zero",5),"legacy string survives persistence");
 memset(out,0xcc,sizeof(out));size=sizeof(out);status=wow_registry_query_value(HKEY_CLASSES_ROOT,"FromEmbedding\\protocol\\StdFileEditing\\server",out,&size);
 check(status==ERROR_SUCCESS&&size==7&&!memcmp(out,"Server",7),"original server survives persistence");
 wow_registry_binding_shutdown();ntvdm_shadow_registry_shutdown();check(DeleteFileA(path),"fixture file retired");
 printf("EMBEDDING_ROOT checks=%u failures=%u\n",checks,failures);return failures?1:0;
}
