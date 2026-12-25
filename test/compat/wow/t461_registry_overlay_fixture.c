/* S2 parent-façade contract.  The runner supplies a new, build-owned leaf in
 * T461_REGISTRY_FIXTURE_ROOT.  This fixture refuses pre-existing input and
 * only removes the exact file it created. */
#define WIN32_NO_STATUS
#include <windows.h>
#undef WIN32_NO_STATUS
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

DWORD compat_guest_fs_product_path_a(LPCWSTR relative, LPSTR path, DWORD capacity)
{
    DWORD length;
    (void)relative;
    length=GetEnvironmentVariableA("T461_REGISTRY_FIXTURE_ROOT",path,capacity);
    if (!length || length>=capacity || length+11u>capacity) return ERROR_PATH_NOT_FOUND;
    if (path[length-1u]!='\\') { path[length++]='\\'; path[length]=0; }
    lstrcatA(path,"NTVDM.REG");
    return ERROR_SUCCESS;
}

DWORD compat_guest_fs_product_path_w(LPCWSTR relative, LPWSTR path, DWORD capacity)
{
    char file[MAX_PATH];
    DWORD status=compat_guest_fs_product_path_a(relative,file,ARRAYSIZE(file));
    if (status) return status;
    return MultiByteToWideChar(CP_ACP,0,file,-1,path,capacity)?0:GetLastError();
}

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
#define ReplaceFileW(a,b,c,d,e,f) (compat_wow_test_reload_tracking ? (SetLastError(ERROR_CANCELLED),FALSE) : ReplaceFileW(a,b,c,d,e,f))
#define _strdup compat_wow_test_reload_strdup
#define malloc compat_wow_test_reload_malloc
#define calloc compat_wow_test_reload_calloc
#define free compat_wow_test_reload_free
#include "../../../src/compat/wow/wow_registry.c"
#undef ReplaceFileW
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
static int compat_wow_test_reload_failures(HKEY key, const char *path)
{
    compat_wow_shadow_image saved=compat_wow_image;
    DWORD saved_size=(DWORD)strlen(saved.contents);
    compat_wow_value *value=saved.keys ? saved.keys->values : NULL;
    unsigned fail;
    LONG status;
    HANDLE file;
    DWORD written;
    static const char bad[]=";K:x\r\n";
    if (!value || value->data_size!=4 || memcmp(value->data,"new",4)) return 90;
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
    /* Corrupt only the file this fixture created. Reload must leave both
     * layers unchanged even when parsing fails after the first valid key. */
    file=CreateFileA(path,GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL);
    if(file==INVALID_HANDLE_VALUE || SetFilePointer(file,0,NULL,FILE_END)!=saved_size ||
            !WriteFile(file,bad,sizeof(bad)-1,&written,NULL) || written!=sizeof(bad)-1)
        return 93;
    CloseHandle(file);
    status=ntvdm_shadow_reg_set_value_ex(key,"Old",0,REG_SZ,(const BYTE *)"bad",4);
    if(status!=ERROR_BAD_FORMAT || compat_wow_image.contents!=saved.contents ||
            compat_wow_image.base_size!=saved.base_size ||
            compat_wow_image.keys!=saved.keys) return 94;
    file=CreateFileA(path,GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL);
    if(file==INVALID_HANDLE_VALUE || SetFilePointer(file,saved_size,NULL,FILE_BEGIN)!=saved_size ||
            !SetEndOfFile(file)) return 95;
    CloseHandle(file);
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

int main(int argc, char **argv)
{
    HKEY root,child,leaf,stale; char value[32],name[32]; LONG size; DWORD count,written,type,data_size,values;
    HANDLE file; char path[MAX_PATH], executable[MAX_PATH], command_line[MAX_PATH+32];
    PROCESS_INFORMATION first,second; STARTUPINFOA startup;
    static const char baseline[]="Windows Registry Editor Version 5.00\r\n\r\n"
        "[HKEY_CLASSES_ROOT\\S2\\Base]\r\n\"Old\"=\"old\"\r\n\"Old\"=-\r\n"
        "[HKEY_CLASSES_ROOT\\S2\\Hidden]\r\n"
        "[HKEY_CLASSES_ROOT\\Baseline]\r\n@=\"baseline\"\r\n\"Old\"=\"old\"";

    if (argc==3 && !strcmp(argv[1],"writer")) {
        if (!compat_wow_shadow_registry_initialize()) {
            fprintf(stderr,"WRITER_INIT_ERROR=%lu\n",GetLastError());
            return 40;
        }
        if (ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"S2",&root)!=ERROR_SUCCESS) return 41;
        if (ntvdm_shadow_reg_set_value_ex(root,argv[2],0,REG_SZ,(const BYTE *)argv[2],
            (DWORD)strlen(argv[2])+1u)!=ERROR_SUCCESS) return 42;
        ntvdm_shadow_reg_close_key(root); compat_wow_shadow_registry_shutdown(); return 0;
    }
    { int error=compat_wow_test_native_boundaries();if(error)return error;
      error=compat_wow_test_persistence_boundary();if(error)return error;
    }
    if (compat_guest_fs_product_path_a(L"",path,sizeof(path))) return 2;
    /* CREATE_NEW is intentional: never replace an existing product overlay. */
    file=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if (file==INVALID_HANDLE_VALUE) return 3;
    if (!WriteFile(file,baseline,sizeof(baseline)-1u,&written,NULL) || written!=sizeof(baseline)-1u) return 4;
    CloseHandle(file);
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
    { int error=compat_wow_test_reload_failures(root,path);if(error)return error; }
    if (compat_wow_test_require(ntvdm_shadow_reg_set_value_ex(root,"Added",0,REG_SZ,(const BYTE *)"added",6),ERROR_SUCCESS,"add baseline value")) return 54;
    data_size=sizeof(value);
    if (compat_wow_test_require(ntvdm_shadow_reg_query_value_ex(root,"Old",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"query override") || strcmp(value,"new")) return 55;
    if (compat_wow_test_require(ntvdm_shadow_reg_query_info_key(root,NULL,NULL,NULL,NULL,NULL,NULL,&values,NULL,NULL,NULL,NULL),ERROR_SUCCESS,"merged query info") || values!=3) return 56;
    if (compat_wow_test_require(ntvdm_shadow_reg_close_key(root),ERROR_SUCCESS,"close baseline")) return 57;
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
    compat_wow_shadow_registry_shutdown();
    if (!compat_wow_shadow_registry_initialize()) return 34;
    if (compat_wow_test_require(ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"S2",&root),ERROR_SUCCESS,"concurrent reopen")) return 35;
    data_size=sizeof(value);
    if (compat_wow_test_require(ntvdm_shadow_reg_query_value_ex(root,"CrossA",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"concurrent CrossA") || strcmp(value,"CrossA")) return 36;
    data_size=sizeof(value);
    if (compat_wow_test_require(ntvdm_shadow_reg_query_value_ex(root,"CrossB",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"concurrent CrossB") || strcmp(value,"CrossB")) return 37;
    ntvdm_shadow_reg_close_key(root);

    /* An exclusive unrelated reader prevents replacement.  The failed write
     * must leave both the accepted in-memory view and the durable value intact. */
    /* Permit the transaction's read phase but deny replacement/delete sharing,
     * so this exercises atomic commit failure rather than a preflight read. */
    file=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    if (file==INVALID_HANDLE_VALUE) return 25;
    if (compat_wow_test_require(ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"Baseline",&root),ERROR_SUCCESS,"rollback baseline")) return 26;
    if (ntvdm_shadow_reg_set_value_ex(root,"Old",0,REG_SZ,(const BYTE *)"bad",4)==ERROR_SUCCESS) return 27;
    data_size=sizeof(value);
    if (compat_wow_test_require(ntvdm_shadow_reg_query_value_ex(root,"Old",NULL,&type,(BYTE *)value,&data_size),ERROR_SUCCESS,"rollback query") || strcmp(value,"new")) return 28;
    ntvdm_shadow_reg_close_key(root); CloseHandle(file);
    compat_wow_shadow_registry_shutdown();
    if(!compat_wow_shadow_registry_initialize() || ntvdm_shadow_reg_open_key(HKEY_CLASSES_ROOT,"Baseline",&root))return 125;
    data_size=sizeof(value);
    if(ntvdm_shadow_reg_query_value_ex(root,"Old",NULL,NULL,(BYTE *)value,&data_size) || strcmp(value,"new"))return 126;
    compat_wow_shadow_registry_shutdown();
    if(!DeleteFileA(path))return 127;
    puts("T461_S3_REGISTRY_PERSISTENCE_OK");
    return 0;
}
