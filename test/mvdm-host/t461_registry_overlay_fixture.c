/* S2 parent-façade contract.  The runner supplies a new, build-owned leaf in
 * T461_REGISTRY_FIXTURE_ROOT.  This fixture refuses pre-existing input and
 * only removes the exact file it created. */
#define WIN32_NO_STATUS
#include <windows.h>
#undef WIN32_NO_STATUS
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

DWORD compat_product_path_a(LPCWSTR relative, LPSTR path, DWORD capacity)
{
    DWORD length;
    (void)relative;
    length=GetEnvironmentVariableA("T461_REGISTRY_FIXTURE_ROOT",path,capacity);
    if (!length || length>=capacity || length+11u>capacity) return ERROR_PATH_NOT_FOUND;
    if (path[length-1u]!='\\') { path[length++]='\\'; path[length]=0; }
    lstrcatA(path,"NTVDM.REG");
    return ERROR_SUCCESS;
}

static unsigned clone_failure,clone_calls,clone_live;
static BOOL clone_tracking;
static void *clone_malloc(size_t bytes)
{
    void *value;
    if(clone_tracking && ++clone_calls==clone_failure)return NULL;
    value=malloc(bytes);if(clone_tracking && value)++clone_live;
    return value;
}
static void *clone_calloc(size_t count,size_t bytes)
{
    void *value;
    if(clone_tracking && ++clone_calls==clone_failure)return NULL;
    value=calloc(count,bytes);if(clone_tracking && value)++clone_live;
    return value;
}
static void clone_free(void *value)
{
    if(clone_tracking && value)--clone_live;
    free(value);
}
#define malloc clone_malloc
#define calloc clone_calloc
#define free clone_free
#include "../../src/compat/mvdm_shadow_registry.c"
#undef malloc
#undef calloc
#undef free

static int require(LONG actual, LONG expected, LPCSTR label)
{
    if (actual==expected) return 0;
    printf("FAIL %s got=%ld expected=%ld\n",label,actual,expected);
    return 1;
}

static int clone_failures(void)
{
    MVDM_SHADOW_OVERLAY_KEY keys[2]={0},saved_keys[2];
    MVDM_SHADOW_OVERLAY_VALUE values[6]={0},saved_values[6];
    BYTE data[6]={1,2,3,4,5,6};unsigned i,fail;
    for(i=0;i<2;++i) {
        keys[i].section=i ? "second" : "first";keys[i].created=TRUE;
        keys[i].next=i ? NULL : &keys[1];keys[i].values=&values[i*3];
    }
    for(i=0;i<6;++i) {
        values[i].name="value";values[i].data=&data[i];values[i].data_size=1;
        values[i].type=REG_BINARY;values[i].next=i%3==2 ? NULL : &values[i+1];
    }
    memcpy(saved_keys,keys,sizeof(keys));memcpy(saved_values,values,sizeof(values));
    shadow_overlay_keys=keys;
    for(fail=1;fail<=23;++fail) {
        BOOL ok;MVDM_SHADOW_OVERLAY_KEY *copy;
        clone_failure=fail;clone_calls=clone_live=0;clone_tracking=TRUE;
        copy=shadow_clone_overlay_keys(&ok);
        if(fail<=22) {
            if(ok || copy || clone_calls!=fail || clone_live)return 90;
        } else {
            MVDM_SHADOW_OVERLAY_KEY *key=copy;
            if(!ok || !copy || clone_calls!=22 || clone_live!=22)return 91;
            for(i=0;i<2;++i,key=key->next) {
                MVDM_SHADOW_OVERLAY_VALUE *value;unsigned j;
                if(!key || key==&keys[i] || strcmp(key->section,keys[i].section))return 92;
                value=key->values;
                for(j=0;j<3;++j,value=value->next)
                    if(!value || value==&values[i*3+j] || value->data==values[i*3+j].data ||
                        value->data_size!=1 || *value->data!=data[i*3+j])return 93;
                if(value)return 94;
            }
            if(key)return 95;
            shadow_overlay_keys=copy;free_overlay_keys();shadow_overlay_keys=keys;
            if(clone_live)return 96;
        }
        clone_tracking=FALSE;
        if(shadow_overlay_keys!=keys || memcmp(keys,saved_keys,sizeof(keys)) ||
            memcmp(values,saved_values,sizeof(values)))return 97;
    }
    shadow_overlay_keys=NULL;
    puts("PASS clone 22 allocation failures and deep-copy success: original unchanged, zero live allocations");
    return 0;
}
int main(int argc, char **argv)
{
    HKEY root,child,leaf,stale; char value[32],name[32]; LONG size; DWORD count,written,type,data_size,values;
    HANDLE file; char path[MAX_PATH], executable[MAX_PATH], command_line[MAX_PATH+32];
    PROCESS_INFORMATION first,second; STARTUPINFOA startup;
    static const char baseline[]="Windows Registry Editor Version 5.00\r\n\r\n"
        "[HKEY_CLASSES_ROOT\\Baseline]\r\n@=\"baseline\"\r\n\"Old\"=\"old\"\r\n";

    if (argc==3 && !strcmp(argv[1],"writer")) {
        if (!ntvdm_shadow_registry_initialize()) {
            fprintf(stderr,"WRITER_INIT_ERROR=%lu\n",GetLastError());
            return 40;
        }
        if (ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"S2",&root)!=ERROR_SUCCESS) return 41;
        if (ntvdm_shadow_reg_set_value_ex(root,argv[2],0,REG_SZ,(const BYTE *)argv[2],
            (DWORD)strlen(argv[2])+1u)!=ERROR_SUCCESS) return 42;
        ntvdm_shadow_reg_close_key(root); ntvdm_shadow_registry_shutdown(); return 0;
    }
    { int error=clone_failures();if(error)return error; }
    if (compat_product_path_a(L"",path,sizeof(path))) return 2;
    /* CREATE_NEW is intentional: never replace an existing product overlay. */
    file=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if (file==INVALID_HANDLE_VALUE) return 3;
    if (!WriteFile(file,baseline,sizeof(baseline)-1u,&written,NULL) || written!=sizeof(baseline)-1u) return 4;
    CloseHandle(file);
    if (!ntvdm_shadow_registry_initialize()) return 5;
    if (require(ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"Baseline",&root),ERROR_SUCCESS,"open baseline")) return 52;
    /* Native full-value ABI uses class 1; class 2 is partial information.
     * Check wire offsets independently of the provider's private C layout. */
    {
        ULONG record[64], required=0;
        memset(record,0xcc,sizeof(record));
        if (require(ntvdm_shadow_nt_enumerate_value_key(root,1,1,record,
                sizeof(record),&required),STATUS_SUCCESS,"native full enum")) return 84;
        if (record[1]!=REG_SZ || record[2]!=28 || record[3]!=6 ||
            record[4]!=6 || required!=34 ||
            memcmp((BYTE *)record+20,L"Old",6) ||
            memcmp((BYTE *)record+28,L"old",6)) return 85;
        if (require(ntvdm_shadow_nt_enumerate_value_key(root,1,1,record,
                20,&required),STATUS_BUFFER_TOO_SMALL,"native enum short")) return 86;
        if (require(ntvdm_shadow_nt_enumerate_value_key(root,0,2,record,
                sizeof(record),&required),STATUS_UNSUCCESSFUL,"native partial unsupported")) return 87;
    }
    if (require(ntvdm_shadow_reg_set_value_ex(root,"Old",0,REG_SZ,(const BYTE *)"new",4),ERROR_SUCCESS,"override baseline")) return 53;
    if (require(ntvdm_shadow_reg_set_value_ex(root,"Added",0,REG_SZ,(const BYTE *)"added",6),ERROR_SUCCESS,"add baseline value")) return 54;
    data_size=sizeof(value);
    if (require(ntvdm_shadow_reg_query_value_ex(root,"Old",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"query override") || strcmp(value,"new")) return 55;
    if (require(ntvdm_shadow_reg_query_info_key(root,NULL,NULL,NULL,NULL,NULL,NULL,&values,NULL,NULL,NULL,NULL),ERROR_SUCCESS,"merged query info") || values!=3) return 56;
    if (require(ntvdm_shadow_reg_close_key(root),ERROR_SUCCESS,"close baseline")) return 57;
    if (require(ntvdm_shadow_reg_create_key(HKEY_LOCAL_MACHINE,"Software\\Unadmitted",&root),ERROR_FILE_NOT_FOUND,"unadmitted machine reject")) return 51;
    if (require(ntvdm_shadow_reg_create_key(HKEY_CLASSES_ROOT,"S2",&root),ERROR_SUCCESS,"create root")) return 6;
    if (require(ntvdm_shadow_reg_set_value(root,"",REG_SZ,"value",6),ERROR_SUCCESS,"set default")) return 7;
    size=sizeof(value);
    if (require(ntvdm_shadow_reg_query_value(root,"",value,&size),ERROR_SUCCESS,"query default") || size!=6 || strcmp(value,"value")) return 8;
    data_size=sizeof(value); count=sizeof(name);
    if (require(ntvdm_shadow_reg_enum_value(root,0,name,&count,NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"enum default") ||
        count!=0 || type!=REG_SZ || data_size!=6 || strcmp(value,"value")) return 81;
    if (require(ntvdm_shadow_reg_set_value_ex(root,"Named",0,REG_SZ,(const BYTE *)"named",6),ERROR_SUCCESS,"set named")) return 82;
    data_size=sizeof(value);
    if (require(ntvdm_shadow_reg_query_value_ex(root,"Named",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"query named") ||
        type!=REG_SZ || data_size!=6 || strcmp(value,"named")) return 83;
    if (require(ntvdm_shadow_reg_create_key(root,"Child",&child),ERROR_SUCCESS,"create child")) return 9;
    if (require(ntvdm_shadow_reg_delete_key(root,"Child"),ERROR_SUCCESS,"delete leaf")) return 10;
    if (require(ntvdm_shadow_reg_open_key(root,"Child",&leaf),ERROR_FILE_NOT_FOUND,"deleted leaf absent")) return 11;
    if (require(ntvdm_shadow_reg_create_key(root,"Nested",&child),ERROR_SUCCESS,"create nested")) return 12;
    if (require(ntvdm_shadow_reg_create_key(child,"Leaf",&leaf),ERROR_SUCCESS,"create nested leaf")) return 13;
    if (require(ntvdm_shadow_reg_delete_key(root,"Nested"),ERROR_ACCESS_DENIED,"nonleaf delete")) return 14;
    if (require(ntvdm_shadow_reg_close_key(leaf),ERROR_SUCCESS,"close leaf") || require(ntvdm_shadow_reg_close_key(child),ERROR_SUCCESS,"close nested")) return 15;
    count=0; while (ntvdm_shadow_reg_enum_key(root,count,name,sizeof(name))==ERROR_SUCCESS) ++count;
    if (!count) return 16;
    stale=root;
    if (require(ntvdm_shadow_reg_close_key(root),ERROR_SUCCESS,"close root")) return 17;
    size=sizeof(value);
    if (require(ntvdm_shadow_reg_query_value(stale,"",value,&size),ERROR_INVALID_HANDLE,"stale reject")) return 18;
    /* The serialized footer is part of the sole NTVDM.REG view: reopening
     * proves value replacement and explicit deletion survive a new parent. */
    ntvdm_shadow_registry_shutdown();
    if (!ntvdm_shadow_registry_initialize()) return 19;
    if (require(ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"Baseline",&root),ERROR_SUCCESS,"restart baseline")) return 20;
    data_size=sizeof(value);
    if (require(ntvdm_shadow_reg_query_value_ex(root,"Old",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"restart override") || strcmp(value,"new")) return 21;
    if (require(ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"S2",&child),ERROR_SUCCESS,"restart created")) return 22;
    if (require(ntvdm_shadow_reg_open_key(child,"Child",&leaf),ERROR_FILE_NOT_FOUND,"restart tombstone")) return 23;
    if (require(ntvdm_shadow_reg_close_key(child),ERROR_SUCCESS,"restart close created") ||
        require(ntvdm_shadow_reg_close_key(root),ERROR_SUCCESS,"restart close baseline")) return 24;

    /* Two separate parent processes start from the same file.  Both writes
     * must survive; the named commit mutex serializes read-modify-replace. */
    if (!GetModuleFileNameA(NULL,executable,sizeof(executable))) return 29;
    memset(&startup,0,sizeof(startup)); startup.cb=sizeof(startup);
    memset(&first,0,sizeof(first)); memset(&second,0,sizeof(second));
    wsprintfA(command_line,"\"%s\" writer CrossA",executable);
    if (!CreateProcessA(NULL,command_line,NULL,NULL,FALSE,0,NULL,NULL,&startup,&first)) return 30;
    wsprintfA(command_line,"\"%s\" writer CrossB",executable);
    if (!CreateProcessA(NULL,command_line,NULL,NULL,FALSE,0,NULL,NULL,&startup,&second)) return 31;
    WaitForSingleObject(first.hProcess,INFINITE); WaitForSingleObject(second.hProcess,INFINITE);
    GetExitCodeProcess(first.hProcess,&count); CloseHandle(first.hThread); CloseHandle(first.hProcess);
    if (count) { fprintf(stderr,"FIRST_WRITER_EXIT=%lu\n",count); CloseHandle(second.hThread); CloseHandle(second.hProcess); return 32; }
    GetExitCodeProcess(second.hProcess,&count); CloseHandle(second.hThread); CloseHandle(second.hProcess);
    if (count) { fprintf(stderr,"SECOND_WRITER_EXIT=%lu\n",count); return 33; }
    ntvdm_shadow_registry_shutdown();
    if (!ntvdm_shadow_registry_initialize()) return 34;
    if (require(ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"S2",&root),ERROR_SUCCESS,"concurrent reopen")) return 35;
    data_size=sizeof(value);
    if (require(ntvdm_shadow_reg_query_value_ex(root,"CrossA",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"concurrent CrossA") || strcmp(value,"CrossA")) return 36;
    data_size=sizeof(value);
    if (require(ntvdm_shadow_reg_query_value_ex(root,"CrossB",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"concurrent CrossB") || strcmp(value,"CrossB")) return 37;
    ntvdm_shadow_reg_close_key(root);

    /* An exclusive unrelated reader prevents replacement.  The failed write
     * must leave both the accepted in-memory view and the durable value intact. */
    /* Permit the transaction's read phase but deny replacement/delete sharing,
     * so this exercises atomic commit failure rather than a preflight read. */
    file=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if (file==INVALID_HANDLE_VALUE) return 25;
    if (require(ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"Baseline",&root),ERROR_SUCCESS,"rollback baseline")) return 26;
    if (ntvdm_shadow_reg_set_value_ex(root,"Old",0,REG_SZ,(const BYTE *)"bad",4)==ERROR_SUCCESS) return 27;
    data_size=sizeof(value);
    if (require(ntvdm_shadow_reg_query_value_ex(root,"Old",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"rollback query") || strcmp(value,"new")) return 28;
    ntvdm_shadow_reg_close_key(root); CloseHandle(file);
    ntvdm_shadow_registry_shutdown();
    DeleteFileA(path);
    puts("T461_S3_REGISTRY_PERSISTENCE_OK");
    return 0;
}
