/* Shared pagefile-backed image for two independent writer processes. */
#define WIN32_NO_STATUS
#include <windows.h>
#undef WIN32_NO_STATUS
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "registry_store.h"

static unsigned compat_wow_test_reload_failure,compat_wow_test_reload_calls,compat_wow_test_reload_live;
static BOOL compat_wow_test_reload_tracking;
static void *compat_wow_test_reload_malloc(size_t bytes)
{
    void *value;
    if(compat_wow_test_reload_tracking && ++compat_wow_test_reload_calls==compat_wow_test_reload_failure)return NULL;
    value=malloc(bytes);if(compat_wow_test_reload_tracking && value)++compat_wow_test_reload_live;
    return value;
}
static void *compat_wow_test_reload_calloc(size_t count,size_t bytes)
{
    void *value;
    if(compat_wow_test_reload_tracking && ++compat_wow_test_reload_calls==compat_wow_test_reload_failure)return NULL;
    value=calloc(count,bytes);if(compat_wow_test_reload_tracking && value)++compat_wow_test_reload_live;
    return value;
}
static void compat_wow_test_reload_free(void *value)
{
    if(compat_wow_test_reload_tracking && value)--compat_wow_test_reload_live;
    free(value);
}
static char *compat_wow_test_reload_strdup(const char *text)
{
    char *copy;
    if(compat_wow_test_reload_tracking && ++compat_wow_test_reload_calls==compat_wow_test_reload_failure)return NULL;
    copy=_strdup(text);if(compat_wow_test_reload_tracking && copy)++compat_wow_test_reload_live;
    return copy;
}
static BOOL compat_wow_test_memory,compat_wow_test_locked;
#define CreateMutexW(a,b,c) (compat_wow_test_memory?(HANDLE)&compat_wow_test_pending:CreateMutexW(a,b,c))
#define WaitForSingleObject(h,t) (compat_wow_test_memory ? \
    (!compat_wow_test_locked && (h)==&compat_wow_test_pending && (t)==INFINITE ? \
      (compat_wow_test_locked=TRUE,WAIT_OBJECT_0) : WAIT_FAILED) : WaitForSingleObject(h,t))
#define ReleaseMutex(h) (compat_wow_test_memory ? (compat_wow_test_locked=FALSE,TRUE) : ReleaseMutex(h))
#define _strdup compat_wow_test_reload_strdup
#define malloc compat_wow_test_reload_malloc
#define calloc compat_wow_test_reload_calloc
#define free compat_wow_test_reload_free
#include "../../../src/compat/wow/wow_registry.c"
#undef CreateMutexW
#undef WaitForSingleObject
#undef ReleaseMutex
#undef CloseHandle
#undef _strdup
#undef malloc
#undef calloc
#undef free

static int compat_wow_test_require(LONG actual, LONG expected, LPCSTR label)
{
    if (actual==expected) return 0;
    printf("FAIL %s got=%ld expected=%ld\n",label,actual,expected);
    return 1;
}

/* Exercise every allocation in reload, update and commit, then cancel at
 * replacement. Neither the original file nor the published image may change. */
static int compat_wow_test_reload_failures(HKEY key)
{
    compat_wow_shadow_image saved=compat_wow_image;
    DWORD saved_size=(DWORD)strlen(saved.contents);
    compat_wow_value *value=saved.keys ? saved.keys->values : NULL;
    unsigned fail;
    LONG status;
    static const char bad[]=";K:x\r\n";
    if (!value || value->data_size!=4 || memcmp(value->data,"new",4)) return 90;
    compat_wow_test_refusal=ERROR_CANCELLED;
    for(fail=1; ; ++fail) {
        compat_wow_test_reload_failure=fail;
        compat_wow_test_reload_calls=compat_wow_test_reload_live=0;
        compat_wow_test_reload_tracking=TRUE;
        status=ntvdm_shadow_reg_set_value_ex(key,"Old",0,REG_SZ,(const BYTE *)"bad",4);
        compat_wow_test_reload_tracking=FALSE;
        if(compat_wow_test_reload_live || compat_wow_image.contents!=saved.contents ||
                compat_wow_image.base_size!=saved.base_size || compat_wow_image.keys!=saved.keys ||
                compat_wow_image.keys->values!=value || value->data_size!=4 ||
                memcmp(value->data,"new",4)) return 91;
        if(status==ERROR_CANCELLED && compat_wow_test_reload_calls==fail-1 && fail>1) break;
        if(status!=ERROR_NOT_ENOUGH_MEMORY || compat_wow_test_reload_calls<fail) return 92;
    }
    compat_wow_test_refusal=0;
    if(compat_wow_test_store->size!=saved_size || saved_size+sizeof(bad)>sizeof(compat_wow_test_store->bytes))return 93;
    memcpy(compat_wow_test_store->bytes+saved_size,bad,sizeof(bad)-1);
    compat_wow_test_store->size+=sizeof(bad)-1;
    status=ntvdm_shadow_reg_set_value_ex(key,"Old",0,REG_SZ,(const BYTE *)"bad",4);
    if(status!=ERROR_BAD_FORMAT || compat_wow_image.contents!=saved.contents ||
            compat_wow_image.base_size!=saved.base_size ||
            compat_wow_image.keys!=saved.keys) return 94;
    compat_wow_test_store->size=saved_size;
    printf("PASS image rollback across %u allocation failures, cancellation and malformed footer\n",fail-1);
    return 0;
}

/* Native output is UTF-16; Reg*A snapshots remain ANSI. No host registry write. */
static int compat_wow_test_native_boundaries(void)
{
    static const BYTE text[]="abc", multi[]={'a',0,'b',0,0}, raw[]={0x21,0x43,0x65,0x87};
    static const WCHAR wide[]=L"abc", wide_multi[]={L'a',0,L'b',0,0};
    struct value_case { DWORD type; const BYTE *input; DWORD bytes; const void *output; DWORD output_bytes; };
    static const struct value_case cases[]={
        {REG_SZ,text,sizeof(text),wide,sizeof(wide)},
        {REG_EXPAND_SZ,text,sizeof(text),wide,sizeof(wide)},
        {REG_MULTI_SZ,multi,sizeof(multi),wide_multi,sizeof(wide_multi)},
        {REG_SZ,text,0,NULL,0},
        {REG_SZ,text+3,1,wide+3,sizeof(WCHAR)},
        {REG_SZ,text,3,wide,3*sizeof(WCHAR)},
        {REG_BINARY,raw,sizeof(raw),raw,sizeof(raw)},
        {REG_DWORD,raw,sizeof(raw),raw,sizeof(raw)},
        {REG_BINARY,NULL,0,NULL,0}
    };
    static const WCHAR prefix[]=L"\\REGISTRY\\MACHINE\\";
    union { ULONG align; BYTE bytes[128]; } result;
    compat_wow_view key={0}; compat_wow_value value={0};
    ULONG required; unsigned i,j; NTSTATUS status;
    WCHAR path[64]; UNICODE_STRING name; char section[14];
    value.name="AB";key.values=&value; key.handle=(HKEY)&key; key.next=compat_wow_open_keys; compat_wow_open_keys=&key;
    for(i=0;i<ARRAYSIZE(cases);++i) {
        const struct value_case *c=&cases[i];
        value.type=c->type;value.data=(BYTE *)c->input;value.data_size=c->bytes;
        memset(result.bytes,0xcc,sizeof(result.bytes));required=0;
        status=compat_wow_shadow_nt_enumerate_value_key((HANDLE)&key,0,1,result.bytes,
            24+c->output_bytes,&required);
        if(status || required!=24+c->output_bytes ||
            ((ULONG *)result.bytes)[1]!=c->type || ((ULONG *)result.bytes)[2]!=24 ||
            ((ULONG *)result.bytes)[3]!=c->output_bytes || ((ULONG *)result.bytes)[4]!=4 ||
            memcmp(result.bytes+20,L"AB",4) ||
            (c->output_bytes && memcmp(result.bytes+24,c->output,c->output_bytes)))return 100;
        for(j=required;j<sizeof(result.bytes);++j)if(result.bytes[j]!=0xcc)return 101;
        memset(result.bytes,0xcc,sizeof(result.bytes));
        status=compat_wow_shadow_nt_enumerate_value_key((HANDLE)&key,0,1,result.bytes,
            required-1,&required);
        if(status!=STATUS_BUFFER_TOO_SMALL)return 102;
        for(j=0;j<sizeof(result.bytes);++j)if(result.bytes[j]!=0xcc)return 103;
        /* The same snapshot must still publish the original ANSI bytes. */
        { BYTE data[16];DWORD bytes=sizeof(data),type;
          if(ntvdm_shadow_reg_query_value_ex((HKEY)&key,"AB",NULL,&type,data,&bytes) ||
              type!=c->type || bytes!=c->bytes || (bytes && memcmp(data,c->input,bytes)))return 104; }
    }
    /* Empty and odd-length counted names, no terminator in native output. */
    for(i=0;i<2;++i) {
        value.name=i ? "A" : "";value.type=REG_BINARY;value.data_size=0;
        memset(result.bytes,0xcc,sizeof(result.bytes));
        if(compat_wow_shadow_nt_enumerate_value_key((HANDLE)&key,0,1,result.bytes,i ? 24 : 20,&required) ||
            required!=(i ? 24u : 20u) || ((ULONG *)result.bytes)[4]!=i*2)return 105;
        for(j=20+i*2;j<sizeof(result.bytes);++j)if(result.bytes[j]!=0xcc)return 106;
    }
    compat_wow_open_keys=key.next;
    memcpy(path,prefix,sizeof(prefix)-sizeof(WCHAR));
    for(i=ARRAYSIZE(prefix)-1;i<ARRAYSIZE(path);++i)path[i]=L'A';
    name.Buffer=path;name.MaximumLength=sizeof(path);
    name.Length=(USHORT)((ARRAYSIZE(prefix)-1+12)*sizeof(WCHAR));
    memset(section,0xcc,sizeof(section));
    if(compat_wow_section_from_nt_name(&name,section,13) || section[12] || (BYTE)section[13]!=0xcc)return 107;
    name.Length+=sizeof(WCHAR);memset(section,0xcc,sizeof(section));
    if(NT_SUCCESS(compat_wow_section_from_nt_name(&name,section,13)) || (BYTE)section[13]!=0xcc)return 108;
    --name.Length;
    if(NT_SUCCESS(compat_wow_section_from_nt_name(&name,section,13)))return 109;
    name.Length=(USHORT)((ARRAYSIZE(prefix)-1+1)*sizeof(WCHAR));
    memset(section,0xcc,sizeof(section));
    if(NT_SUCCESS(compat_wow_section_from_nt_name(&name,section,1)))return 113;
    for(i=1;i<sizeof(section);++i)if((BYTE)section[i]!=0xcc)return 114;
    OBJECT_ATTRIBUTES object={0};
    HANDLE denied=(HANDLE)&object;
    object.ObjectName=&name;
    object.RootDirectory=denied;
    if(compat_wow_shadow_nt_open_key(&denied,KEY_READ,&object)!=STATUS_INVALID_PARAMETER)return 132;
    object.RootDirectory=NULL;
    if(compat_wow_shadow_nt_open_key(&denied,KEY_WRITE,&object)!=STATUS_ACCESS_DENIED || denied)return 133;
    puts("PASS native registry ANSI/Unicode, counted-name and path boundaries");
    return 0;
}

static int compat_wow_test_persistence_boundary(void)
{
    char *base,*output=NULL;DWORD length;
    size_t bytes=65535u-(sizeof(compat_wow_shadow_overlay_header)-1u)-2u;
    base=malloc(bytes+1);if(!base)return 110;
    memset(base,';',bytes+1);compat_wow_image.contents=base;compat_wow_image.base_size=(DWORD)bytes;
    if(!compat_wow_shadow_build_persisted(&output,&length) || length!=65535u || output[length] ||
        output[bytes]!='\r' || output[bytes+1]!='\n')return 111;
    free(output);output=NULL;
    ++compat_wow_image.base_size;
    if(compat_wow_shadow_build_persisted(&output,&length) || GetLastError()!=ERROR_FILE_TOO_LARGE)return 112;
    free(base);compat_wow_image.contents=NULL;compat_wow_image.base_size=0;
    puts("PASS persisted no-newline separator and 65535-byte boundary");
    return 0;
}

static int compat_wow_test_reopen_writers(void)
{
    HKEY root;
    char value[32];
    DWORD type,data_size;
    compat_wow_shadow_registry_shutdown();
    if (!compat_wow_shadow_registry_initialize()) return 34;
    if (compat_wow_test_require(ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"S2",&root),ERROR_SUCCESS,"concurrent reopen")) return 35;
    data_size=sizeof(value);
    if (compat_wow_test_require(ntvdm_shadow_reg_query_value_ex(root,"CrossA",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"concurrent CrossA") || strcmp(value,"CrossA")) return 36;
    data_size=sizeof(value);
    if (compat_wow_test_require(ntvdm_shadow_reg_query_value_ex(root,"CrossB",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"concurrent CrossB") || strcmp(value,"CrossB")) return 37;
    ntvdm_shadow_reg_close_key(root);

    return 0;
}

static int compat_wow_test_writers(int argc,char **argv,const char *baseline)
{
    HKEY root;
    DWORD count;
    HANDLE mapping; char executable[MAX_PATH], command_line[MAX_PATH+64];
    SECURITY_ATTRIBUTES attributes={sizeof(attributes),NULL,TRUE};
    PROCESS_INFORMATION first,second; STARTUPINFOA startup;
    if (argc==4 && !strcmp(argv[1],"writer")) {
        mapping=(HANDLE)(ULONG_PTR)_strtoui64(argv[3],NULL,16);
        compat_wow_test_store=MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,sizeof(*compat_wow_test_store));
        if (!compat_wow_test_store) return 39;
        if (!compat_wow_shadow_registry_initialize()) {
            fprintf(stderr,"WRITER_INIT_ERROR=%lu\n",GetLastError());
            return 40;
        }
        if (ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"S2",&root)!=ERROR_SUCCESS) return 41;
        if (ntvdm_shadow_reg_set_value_ex(root,argv[2],0,REG_SZ,(const BYTE *)argv[2],
            (DWORD)strlen(argv[2])+1u)!=ERROR_SUCCESS) return 42;
        ntvdm_shadow_reg_close_key(root); compat_wow_shadow_registry_shutdown();
        UnmapViewOfFile(compat_wow_test_store); CloseHandle(mapping); return 0;
    }
    mapping=CreateFileMappingW(INVALID_HANDLE_VALUE,&attributes,PAGE_READWRITE,0,sizeof(*compat_wow_test_store),NULL);
    if(!mapping)return 2;
    compat_wow_test_store=MapViewOfFile(mapping,FILE_MAP_ALL_ACCESS,0,0,sizeof(*compat_wow_test_store));
    if(!compat_wow_test_store)return 3;
    compat_wow_test_seed(compat_wow_test_store,baseline);
    if(!compat_wow_shadow_registry_initialize() ||
       ntvdm_shadow_reg_create_key(HKEY_CLASSES_ROOT,"S2",&root) ||
       ntvdm_shadow_reg_set_value(root,"",REG_SZ,"value",6) ||
       ntvdm_shadow_reg_close_key(root))return 38;
    /* Two separate parent processes share the same committed bytes.  Both writes
     * must survive; the named commit mutex serializes read-modify-replace. */
    if (!GetModuleFileNameA(NULL,executable,sizeof(executable))) return 29;
    memset(&startup,0,sizeof(startup)); startup.cb=sizeof(startup);
    memset(&first,0,sizeof(first)); memset(&second,0,sizeof(second));
    sprintf_s(command_line,sizeof(command_line),"\"%s\" writer CrossA %p",executable,mapping);
    if (!CreateProcessA(NULL,command_line,NULL,NULL,TRUE,0,NULL,NULL,&startup,&first)) return 30;
    sprintf_s(command_line,sizeof(command_line),"\"%s\" writer CrossB %p",executable,mapping);
    if (!CreateProcessA(NULL,command_line,NULL,NULL,TRUE,0,NULL,NULL,&startup,&second)) return 31;
    WaitForSingleObject(first.hProcess,INFINITE); WaitForSingleObject(second.hProcess,INFINITE);
    GetExitCodeProcess(first.hProcess,&count); CloseHandle(first.hThread); CloseHandle(first.hProcess);
    if (count) { fprintf(stderr,"FIRST_WRITER_EXIT=%lu\n",count); CloseHandle(second.hThread); CloseHandle(second.hProcess); return 32; }
    GetExitCodeProcess(second.hProcess,&count); CloseHandle(second.hThread); CloseHandle(second.hProcess);
    if (count) { fprintf(stderr,"SECOND_WRITER_EXIT=%lu\n",count); return 33; }
    int verification=compat_wow_test_reopen_writers();
    if(verification)return verification;
    compat_wow_shadow_registry_shutdown();
    if(!UnmapViewOfFile(compat_wow_test_store) || !CloseHandle(mapping))return 127;
    puts("WOW_REGISTRY_WRITERS_OK");
    return 0;
}

int main(int argc,char **argv)
{
    HKEY root,child,leaf,stale; char value[32],name[32]; LONG size; DWORD count,type,data_size,values;
    static const char baseline[]="Windows Registry Editor Version 5.00\r\n\r\n"
        "[HKEY_CLASSES_ROOT\\S2\\Base]\r\n\"Old\"=\"old\"\r\n\"Old\"=-\r\n"
        "[HKEY_CLASSES_ROOT\\S2\\Hidden]\r\n"
        "[HKEY_CLASSES_ROOT\\Baseline]\r\n@=\"baseline\"\r\n\"Old\"=\"old\"";
    if(argc>1)return compat_wow_test_writers(argc,argv,baseline);
    static compat_wow_test_image memory;
    compat_wow_test_memory=TRUE;
    { int error=compat_wow_test_native_boundaries();if(error)return error;
      error=compat_wow_test_persistence_boundary();if(error)return error;
    }
    compat_wow_test_seed(&memory,baseline);
    if (!compat_wow_shadow_registry_initialize()) return 5;
    if (ntvdm_shadow_reg_open_key(HKEY_LOCAL_MACHINE,"HARDWARE\\DEVICEMAP\\SERIALCOMM",
        &root)!=ERROR_FILE_NOT_FOUND || root) return 112;
    if (compat_wow_test_require(ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"Baseline",&root),ERROR_SUCCESS,"open baseline")) return 52;
    /* Native full-value ABI uses class 1; class 2 is partial information.
     * Check wire offsets independently of the provider's private C layout. */
    {
        ULONG record[64], required=0;
        memset(record,0xcc,sizeof(record));
        if (compat_wow_test_require(compat_wow_shadow_nt_enumerate_value_key(root,1,1,record,
                sizeof(record),&required),STATUS_SUCCESS,"native full enum")) return 84;
        if (record[1]!=REG_SZ || record[2]!=28 || record[3]!=6 ||
            record[4]!=6 || required!=34 ||
            memcmp((BYTE *)record+20,L"Old",6) ||
            memcmp((BYTE *)record+28,L"old",6)) return 85;
        if (compat_wow_test_require(compat_wow_shadow_nt_enumerate_value_key(root,1,1,record,
                20,&required),STATUS_BUFFER_TOO_SMALL,"native enum short")) return 86;
        if (compat_wow_test_require(compat_wow_shadow_nt_enumerate_value_key(root,0,2,record,
                sizeof(record),&required),STATUS_UNSUCCESSFUL,"native partial unsupported")) return 87;
    }
    if (compat_wow_test_require(ntvdm_shadow_reg_set_value_ex(root,"Old",0,REG_SZ,(const BYTE *)"new",4),ERROR_SUCCESS,"override baseline")) return 53;
    { int error=compat_wow_test_reload_failures(root);if(error)return error; }
    if (compat_wow_test_require(ntvdm_shadow_reg_set_value_ex(root,"Added",0,REG_SZ,(const BYTE *)"added",6),ERROR_SUCCESS,"add baseline value")) return 54;
    data_size=sizeof(value);
    if (compat_wow_test_require(ntvdm_shadow_reg_query_value_ex(root,"Old",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"query override") || strcmp(value,"new")) return 55;
    if (compat_wow_test_require(ntvdm_shadow_reg_query_info_key(root,NULL,NULL,NULL,NULL,NULL,NULL,&values,NULL,NULL,NULL,NULL),ERROR_SUCCESS,"merged query info") || values!=3) return 56;
    if (compat_wow_shadow_nt_close(root)!=STATUS_SUCCESS || compat_wow_shadow_nt_close(root)!=STATUS_INVALID_HANDLE) return 57;
    if (compat_wow_test_require(ntvdm_shadow_reg_create_key(HKEY_LOCAL_MACHINE,"Software\\Unadmitted",&root),ERROR_FILE_NOT_FOUND,"unadmitted machine reject")) return 51;
    if (compat_wow_test_require(ntvdm_shadow_reg_create_key(HKEY_CLASSES_ROOT,"S2",&root),ERROR_SUCCESS,"create root")) return 6;
    if (compat_wow_test_require(ntvdm_shadow_reg_set_value(root,"",REG_SZ,"value",6),ERROR_SUCCESS,"set default")) return 7;
    size=sizeof(value);
    if (compat_wow_test_require(ntvdm_shadow_reg_query_value(root,"",value,&size),ERROR_SUCCESS,"query default") || size!=6 || strcmp(value,"value")) return 8;
    data_size=sizeof(value); count=sizeof(name);
    if (compat_wow_test_require(ntvdm_shadow_reg_enum_value(root,0,name,&count,NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"enum default") ||
        count!=0 || type!=REG_SZ || data_size!=6 || strcmp(value,"value")) return 81;
    if (compat_wow_test_require(ntvdm_shadow_reg_set_value_ex(root,"Named",0,REG_SZ,(const BYTE *)"named",6),ERROR_SUCCESS,"set named")) return 82;
    data_size=sizeof(value);
    if (compat_wow_test_require(ntvdm_shadow_reg_query_value_ex(root,"Named",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"query named") ||
        type!=REG_SZ || data_size!=6 || strcmp(value,"named")) return 83;
    if(ntvdm_shadow_reg_open_key(root,"Base",&leaf) ||
       ntvdm_shadow_reg_query_value_ex(leaf,"Old",NULL,NULL,NULL,NULL)!=ERROR_FILE_NOT_FOUND ||
       ntvdm_shadow_reg_close_key(leaf) || ntvdm_shadow_reg_delete_key(root,"Hidden"))return 123;
    if (compat_wow_test_require(ntvdm_shadow_reg_create_key(root,"Child",&child),ERROR_SUCCESS,"create child")) return 9;
    if (compat_wow_test_require(ntvdm_shadow_reg_delete_key(root,"Child"),ERROR_SUCCESS,"delete leaf")) return 10;
    if (compat_wow_test_require(ntvdm_shadow_reg_open_key(root,"Child",&leaf),ERROR_FILE_NOT_FOUND,"deleted leaf absent")) return 11;
    if (compat_wow_test_require(ntvdm_shadow_reg_create_key(root,"Nested",&child),ERROR_SUCCESS,"create nested")) return 12;
    if (compat_wow_test_require(ntvdm_shadow_reg_create_key(child,"Leaf",&leaf),ERROR_SUCCESS,"create nested leaf")) return 13;
    if (compat_wow_test_require(ntvdm_shadow_reg_delete_key(root,"Nested"),ERROR_ACCESS_DENIED,"nonleaf delete")) return 14;
    if (compat_wow_test_require(ntvdm_shadow_reg_close_key(leaf),ERROR_SUCCESS,"close leaf") || compat_wow_test_require(ntvdm_shadow_reg_close_key(child),ERROR_SUCCESS,"close nested")) return 15;
    count=0; while (ntvdm_shadow_reg_enum_key(root,count,name,sizeof(name))==ERROR_SUCCESS) ++count;
    if (count!=2 || ntvdm_shadow_reg_enum_key(root,0,name,sizeof(name)) || strcmp(name,"Base") ||
        ntvdm_shadow_reg_enum_key(root,1,name,sizeof(name)) || strcmp(name,"Nested")) return 16;
    stale=root;
    if (compat_wow_test_require(ntvdm_shadow_reg_close_key(root),ERROR_SUCCESS,"close root")) return 17;
    size=sizeof(value);
    if (compat_wow_test_require(ntvdm_shadow_reg_query_value(stale,"",value,&size),ERROR_INVALID_HANDLE,"stale reject")) return 18;
    /* The serialized footer is part of the sole NTVDM.REG view: reopening
     * proves value replacement and explicit deletion survive a new parent. */
    compat_wow_shadow_registry_shutdown();
    if (!compat_wow_shadow_registry_initialize()) return 19;
    if (compat_wow_test_require(ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"Baseline",&root),ERROR_SUCCESS,"restart baseline")) return 20;
    data_size=sizeof(value);
    if (compat_wow_test_require(ntvdm_shadow_reg_query_value_ex(root,"Old",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"restart override") || strcmp(value,"new")) return 21;
    if (compat_wow_test_require(ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"S2",&child),ERROR_SUCCESS,"restart created")) return 22;
    if (compat_wow_test_require(ntvdm_shadow_reg_open_key(child,"Child",&leaf),ERROR_FILE_NOT_FOUND,"restart tombstone")) return 23;
    if(ntvdm_shadow_reg_open_key(child,"Hidden",&leaf)!=ERROR_FILE_NOT_FOUND)return 124;
    if (compat_wow_test_require(ntvdm_shadow_reg_close_key(child),ERROR_SUCCESS,"restart close created") ||
        compat_wow_test_require(ntvdm_shadow_reg_close_key(root),ERROR_SUCCESS,"restart close baseline")) return 24;

    /* Reader B starts from an older view. Commit A in a fresh view,
     * then restore B without rewinding the shared durable bytes. */
    compat_wow_shadow_image stale_view=compat_wow_image;
    compat_wow_image=(compat_wow_shadow_image){0};
    if(!compat_wow_shadow_registry_initialize() ||
       ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"S2",&root) ||
       ntvdm_shadow_reg_set_value_ex(root,"CrossA",0,REG_SZ,(const BYTE *)"CrossA",7) ||
       ntvdm_shadow_reg_close_key(root))return 128;
    compat_wow_shadow_registry_shutdown();
    compat_wow_image=stale_view;
    if(ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"S2",&root) ||
       ntvdm_shadow_reg_query_value_ex(root,"CrossA",NULL,NULL,NULL,NULL)!=ERROR_FILE_NOT_FOUND ||
       ntvdm_shadow_reg_set_value_ex(root,"CrossB",0,REG_SZ,(const BYTE *)"CrossB",7))return 129;
    /* The existing view only observes its own write. Check durable bytes
     * using the same fresh view as the cross-process reference. */
    if(ntvdm_shadow_reg_close_key(root) || compat_wow_test_reopen_writers())return 130;

    /* An exclusive unrelated reader prevents replacement.  The failed write
     * must leave both the accepted in-memory view and the durable value intact. */
    /* Permit the transaction's read phase but deny replacement/delete sharing,
     * so this exercises atomic commit failure rather than a preflight read. */
    compat_wow_test_refusal=ERROR_SHARING_VIOLATION;
    if (compat_wow_test_require(ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"Baseline",&root),ERROR_SUCCESS,"rollback baseline")) return 26;
    if (ntvdm_shadow_reg_set_value_ex(root,"Old",0,REG_SZ,(const BYTE *)"bad",4)!=ERROR_SHARING_VIOLATION) return 27;
    data_size=sizeof(value);
    if (compat_wow_test_require(ntvdm_shadow_reg_query_value_ex(root,"Old",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"rollback query") || strcmp(value,"new")) return 28;
    ntvdm_shadow_reg_close_key(root); compat_wow_test_refusal=0;
    compat_wow_shadow_registry_shutdown();
    if(!compat_wow_shadow_registry_initialize() || ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"Baseline",&root))return 125;
    data_size=sizeof(value);
    if(ntvdm_shadow_reg_query_value_ex(root,"Old",NULL,NULL,(BYTE *)value,&data_size) || strcmp(value,"new"))return 126;
    compat_wow_shadow_registry_shutdown();
    if(compat_wow_test_locked)return 131;
    puts("T461_S3_REGISTRY_PERSISTENCE_OK");
    return 0;
}
