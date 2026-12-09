/* Offline Windows 3.1 / Windows 95 relocation coordinator. Format owners
 * are sibling executables; no shell, PATH search or host-registry import. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <ctype.h>

#include "discover31.h"
#include "../../common/path-replace.h"

#define MAX_FILES 8192
typedef struct {wchar_t relative[MAX_PATH];BYTE before[32],after[32];DWORD attributes;} Entry;
typedef struct {DWORD magic,count,version,codepage;} Journal;
static wchar_t siblings[MAX_PATH],root[MAX_PATH],stage[MAX_PATH];
static wchar_t old_root[MAX_PATH];static UINT cp=0;static int version;
static Entry entries[MAX_FILES];static DWORD entry_count;
static BOOL slot(wchar_t *,DWORD,const wchar_t *);
static BOOL enumerate(const wchar_t *);
static BOOL run(const wchar_t *,const wchar_t **,DWORD,char *,DWORD);
static BOOL rewrite_fields(const wchar_t *,BOOL);
static BOOL rewrite_group(const wchar_t *);

#include "ini-values.h"
#include "registry-values.h"

static BOOL path(wchar_t *out,const wchar_t *a,const wchar_t *b){return *a?join_path(out,MAX_PATH,a,b):wcscpy_s(out,MAX_PATH,b)==0;}
static BOOL digest(const wchar_t *name,BYTE hash[32])
{
    HANDLE f=INVALID_HANDLE_VALUE;BCRYPT_ALG_HANDLE alg=NULL;BCRYPT_HASH_HANDLE h=NULL;
    BYTE buffer[65536];DWORD n;BOOL ok=FALSE;
    f=CreateFileW(name,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,NULL);
    if(f==INVALID_HANDLE_VALUE)goto done;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)<0 || BCryptCreateHash(alg,&h,NULL,0,NULL,0,0)<0)goto done;
    for(;;){if(!ReadFile(f,buffer,sizeof(buffer),&n,NULL))goto done;if(!n)break;if(BCryptHashData(h,buffer,n,0)<0)goto done;}
    ok=BCryptFinishHash(h,hash,32,0)>=0;
done:if(h)BCryptDestroyHash(h);if(alg)BCryptCloseAlgorithmProvider(alg,0);if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);return ok;
}
static BOOL journal(BOOL write)
{
    wchar_t name[MAX_PATH];HANDLE f;DWORD n;LARGE_INTEGER length;Journal header={0x31505457,entry_count,(DWORD)version,cp};BOOL ok=FALSE;
    if(!path(name,stage,L"JOURNAL"))return FALSE;
    f=CreateFileW(name,write?GENERIC_WRITE:GENERIC_READ,0,NULL,write?CREATE_NEW:OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE)return FALSE;
    if(write){
        if(!WriteFile(f,&header,sizeof(header),&n,NULL)||n!=sizeof(header))goto done;
        if(!WriteFile(f,entries,entry_count*sizeof(Entry),&n,NULL)||n!=entry_count*sizeof(Entry))goto done;
        ok=FlushFileBuffers(f);
    }else{
        DWORD i;
        if(!ReadFile(f,&header,sizeof(header),&n,NULL)||n!=sizeof(header)||header.magic!=0x31505457||header.count>MAX_FILES ||
           (header.version!=30&&header.version!=31&&header.version!=32&&header.version!=95) ||
           header.version!=(DWORD)version || !GetFileSizeEx(f,&length) ||
           length.QuadPart!=(LONGLONG)(sizeof(header)+header.count*sizeof(Entry)))goto done;
        entry_count=header.count;version=(int)header.version;cp=header.codepage;
        if(!ReadFile(f,entries,entry_count*sizeof(Entry),&n,NULL)||n!=entry_count*sizeof(Entry))goto done;
        for(i=0;i<entry_count;i++){
            DWORD j;const wchar_t *s=entries[i].relative;
            if(!wmemchr(s,0,MAX_PATH)||!*s||*s==L'\\'||wcschr(s,L':')||wcsstr(s,L"..")||wcschr(s,L'/')||
               !_wcsnicmp(s,L".WINPATH",8))goto done;
            for(j=0;j<i;j++)if(!_wcsicmp(entries[j].relative,s))goto done;
        }
        ok=TRUE;
    }
done:CloseHandle(f);if(write && !ok)DeleteFileW(name);return ok;
}
static void discard_prepared(void)
{
    DWORD i;wchar_t name[MAX_PATH];
    for(i=0;i<entry_count;i++)if(slot(name,i,L"new"))DeleteFileW(name);
    RemoveDirectoryW(stage);
}
static BOOL undo(void)
{
    DWORD i;BYTE hash[32];wchar_t live[MAX_PATH],backup[MAX_PATH],candidate[MAX_PATH],name[MAX_PATH];
    if(!journal(FALSE))return FALSE;
    /* Validate every current file and backup before the first restoration. */
    for(i=0;i<entry_count;i++){
        if(!path(live,root,entries[i].relative)||!slot(backup,i,L"old"))return FALSE;
        if(GetFileAttributesW(backup)!=INVALID_FILE_ATTRIBUTES){
            if(!ordinary_file(backup)||!digest(backup,hash)||memcmp(hash,entries[i].before,32))return FALSE;
            if(GetFileAttributesW(live)!=INVALID_FILE_ATTRIBUTES && (!ordinary_file(live)||!digest(live,hash)||memcmp(hash,entries[i].after,32)))return FALSE;
        }else if(!ordinary_file(live)||!digest(live,hash)||memcmp(hash,entries[i].before,32))return FALSE;
    }
    for(i=0;i<entry_count;i++){
        path(live,root,entries[i].relative);slot(backup,i,L"old");slot(candidate,i,L"new");
        if(GetFileAttributesW(backup)!=INVALID_FILE_ATTRIBUTES){
            if(GetFileAttributesW(live)!=INVALID_FILE_ATTRIBUTES){SetFileAttributesW(live,FILE_ATTRIBUTE_NORMAL);if(!DeleteFileW(live))return FALSE;}
            if(!MoveFileExW(backup,live,MOVEFILE_WRITE_THROUGH)||!SetFileAttributesW(live,entries[i].attributes))return FALSE;
        }
        if(GetFileAttributesW(candidate)!=INVALID_FILE_ATTRIBUTES){SetFileAttributesW(candidate,FILE_ATTRIBUTE_NORMAL);if(!DeleteFileW(candidate))return FALSE;}
    }
    if(!path(name,stage,L"JOURNAL")||!DeleteFileW(name)||!RemoveDirectoryW(stage))return FALSE;
    return TRUE;
}
static BOOL apply(void)
{
    wchar_t file[MAX_PATH];DWORD i;BYTE hash[32];
    if(GetFileAttributesW(stage)!=INVALID_FILE_ATTRIBUTES){fwprintf(stderr,L"WINPATH: existing journal; use undo before applying again\n");return FALSE;}
    if(version!=95){
        char old[MAX_PATH];if(!discover_old_root(root,old,cp)||!MultiByteToWideChar(cp,MB_ERR_INVALID_CHARS,old,-1,old_root,MAX_PATH))return FALSE;
    }else{
        if(!path(file,root,L"SYSTEM.DAT")||!registry_root(file,old_root))return FALSE;
    }
    if(CompareStringOrdinal(old_root,-1,root,-1,TRUE)==CSTR_EQUAL){wprintf(L"UNCHANGED: %ls\n",root);return TRUE;}
    if(!CreateDirectoryW(stage,NULL))return FALSE;
    if(!enumerate(L"")){discard_prepared();return FALSE;}
    if(!entry_count){discard_prepared();return TRUE;}
    if(!journal(TRUE)){discard_prepared();return FALSE;}
    for(i=0;i<entry_count;i++){
        wchar_t backup[MAX_PATH],candidate[MAX_PATH];path(file,root,entries[i].relative);slot(backup,i,L"old");slot(candidate,i,L"new");
        if(!digest(file,hash)||memcmp(hash,entries[i].before,32))break;
        if(!MoveFileExW(file,backup,MOVEFILE_WRITE_THROUGH))break;
        if(!MoveFileExW(candidate,file,MOVEFILE_WRITE_THROUGH)||!SetFileAttributesW(file,entries[i].attributes))break;
    }
    if(i!=entry_count){if(!undo())fwprintf(stderr,L"WINPATH: interrupted journal retained; originals remain in %ls\n",stage);return FALSE;}
    wprintf(L"Migrated %lu files: %ls -> %ls\n",(unsigned long)entry_count,old_root,root);return TRUE;
}
int wmain(int argc,wchar_t **argv)
{
    wchar_t *last;DWORD n,attributes;BOOL ok;int i;
    cp=GetACP();
    n=GetModuleFileNameW(NULL,siblings,MAX_PATH);if(!n||n>=MAX_PATH||!(last=wcsrchr(siblings,L'\\')))return 2;*last=0;

    if((argc==4||argc==6) && !wcscmp(argv[1],L"discover") && (!wcscmp(argv[2],L"30") || !wcscmp(argv[2],L"31") || !wcscmp(argv[2],L"32") || !wcscmp(argv[2],L"95"))){
        char old[MAX_PATH];wchar_t installed[MAX_PATH];DWORD length=GetFullPathNameW(argv[3],MAX_PATH,installed,NULL);
        if(argc==6){wchar_t *end;unsigned long value=wcstoul(argv[5],&end,10);if(wcscmp(argv[4],L"--codepage")||!*argv[5]||*end||value>65535||!IsValidCodePage((UINT)value))return 64;cp=(UINT)value;}
        if(!length||length>=MAX_PATH)return 2;
        if(!wcscmp(argv[2],L"95")){
            wchar_t hive[MAX_PATH],registered[MAX_PATH];
            if(!path(hive,installed,L"SYSTEM.DAT")||!registry_root(hive,registered)||
               !path_encode(cp,registered,old,sizeof(old)))return 2;
        }else if(!discover_old_root(installed,old,cp))return 2;
        printf("OLD_ROOT=%s\n",old);return 0;
    }
    if(argc==5 && !wcscmp(argv[1],L"relocate-file")){
        wchar_t full[MAX_PATH];const wchar_t *ext;DWORD length=GetFullPathNameW(argv[2],MAX_PATH,full,NULL);
        if(!length||length>=MAX_PATH)return 64;ext=wcsrchr(full,L'.');
        if(!ext || !*argv[3] || !*argv[4] || wcscpy_s(old_root,MAX_PATH,argv[3]) || wcscpy_s(root,MAX_PATH,argv[4]))return 64;
        if(!_wcsicmp(ext,L".PIF"))return rewrite_fields(full,FALSE)?0:1;
        if(!_wcsicmp(ext,L".LNK"))return rewrite_fields(full,TRUE)?0:1;
        if(!_wcsicmp(ext,L".GRP"))return rewrite_group(full)?0:1;
        return 64;
    }
    if(argc==6 && (!wcscmp(argv[1],L"replace-text")||!wcscmp(argv[1],L"replace-equal"))){
        if(!wcscmp(argv[1],L"replace-equal")){
            char before[1024],after[1024];
            if(wcscpy_s(old_root,MAX_PATH,argv[4])||wcscpy_s(root,MAX_PATH,argv[5])||
               !path_encode(cp,old_root,before,sizeof(before))||!path_encode(cp,root,after,sizeof(after))||
               strlen(before)!=strlen(after))return 64;
            return rewrite_registry(argv[2],argv[3])?0:1;
        }
        return replace_text_file(argv[2],argv[3],argv[4],argv[5],TRUE)?0:1;
    }
    if(argc!=4 && argc!=6){fwprintf(stderr,L"WINPATH.EXE apply|undo 30|31|32|95 INSTALLED_ROOT [--codepage N]\n");return 64;}
    version=!wcscmp(argv[2],L"30")?30:!wcscmp(argv[2],L"31")?31:!wcscmp(argv[2],L"32")?32:!wcscmp(argv[2],L"95")?95:0;
    if(!version || (wcscmp(argv[1],L"apply")&&wcscmp(argv[1],L"undo")))return 64;
    if(argc==6){wchar_t *end;unsigned long value=wcstoul(argv[5],&end,10);if(wcscmp(argv[4],L"--codepage")||!*argv[5]||*end||value>65535||!IsValidCodePage((UINT)value))return 64;cp=(UINT)value;}
    n=GetFullPathNameW(argv[3],MAX_PATH,root,NULL);if(!n||n>=MAX_PATH||n<4)return 64;
    while(n>3&&root[n-1]==L'\\')root[--n]=0;
    attributes=GetFileAttributesW(root);if(attributes==INVALID_FILE_ATTRIBUTES||!(attributes&FILE_ATTRIBUTE_DIRECTORY)||(attributes&FILE_ATTRIBUTE_REPARSE_POINT))return 2;
    if(!path(stage,root,L".WINPATH"))return 2;
    if(!wcscmp(argv[1],L"apply")){
        static const wchar_t *tools[]={L"INI.EXE",L"PIF.EXE",L"GRP.EXE",L"LNK.EXE",L"REG.EXE"};
        for(i=0;i<5;i++){wchar_t tool[MAX_PATH];if(!path(tool,siblings,tools[i])||!ordinary_file(tool))return 2;}
        ok=apply();
    }else ok=undo();
    if(!ok)fwprintf(stderr,L"WINPATH: operation failed; inspect the reported file or retained journal\n");
    return ok?0:1;
}
static BOOL quote(wchar_t *command,size_t capacity,const wchar_t *arg)
{
    size_t n=wcslen(command),slashes=0;
    if(n+3>=capacity)return FALSE;command[n++]=L'"';
    while(*arg){
        if(*arg==L'\\'){++slashes;++arg;continue;}
        while(slashes){if(n+2>=capacity)return FALSE;command[n++]=L'\\';if(*arg==L'"')command[n++]=L'\\';--slashes;}
        if(*arg==L'"'){if(n+2>=capacity)return FALSE;command[n++]=L'\\';}
        if(n+2>=capacity)return FALSE;command[n++]=*arg++;
    }
    while(slashes--){if(n+3>=capacity)return FALSE;command[n++]=L'\\';command[n++]=L'\\';}
    if(n+3>=capacity)return FALSE;command[n++]=L'"';command[n++]=L' ';command[n]=0;return TRUE;
}
static BOOL run(const wchar_t *tool,const wchar_t **args,DWORD count,char *capture,DWORD capacity)
{
    wchar_t exe[MAX_PATH],command[32768]=L"",temporary[MAX_PATH];
    SECURITY_ATTRIBUTES sa={sizeof(sa),NULL,TRUE};STARTUPINFOW si={sizeof(si)};
    PROCESS_INFORMATION pi={0};HANDLE output=INVALID_HANDLE_VALUE;DWORD i,code=1,n=0;BOOL ok=FALSE;
    if(!path(exe,siblings,tool)||!ordinary_file(exe)||!quote(command,32768,exe))return FALSE;
    for(i=0;i<count;i++)if(!quote(command,32768,args[i]))return FALSE;
    if(capture){
        wchar_t tempdir[MAX_PATH];if(!GetTempPathW(MAX_PATH,tempdir)||!GetTempFileNameW(tempdir,L"wpt",0,temporary))return FALSE;
        output=CreateFileW(temporary,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ,&sa,CREATE_ALWAYS,FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,NULL);
        if(output==INVALID_HANDLE_VALUE){DeleteFileW(temporary);return FALSE;}
        si.dwFlags=STARTF_USESTDHANDLES;si.hStdOutput=output;si.hStdError=GetStdHandle(STD_ERROR_HANDLE);si.hStdInput=GetStdHandle(STD_INPUT_HANDLE);
    }
    if(!CreateProcessW(exe,command,NULL,NULL,capture!=NULL,CREATE_NO_WINDOW,NULL,siblings,&si,&pi))goto done;
    WaitForSingleObject(pi.hProcess,INFINITE);GetExitCodeProcess(pi.hProcess,&code);
    if(code)goto done;
    if(capture){LARGE_INTEGER length;
        if(!GetFileSizeEx(output,&length)||length.QuadPart<0||length.QuadPart>=capacity)goto done;
        if(SetFilePointer(output,0,NULL,FILE_BEGIN)==INVALID_SET_FILE_POINTER||
           !ReadFile(output,capture,(DWORD)length.QuadPart,&n,NULL)||n!=(DWORD)length.QuadPart)goto done;
        capture[n]=0;}
    ok=TRUE;
done:if(pi.hThread)CloseHandle(pi.hThread);if(pi.hProcess)CloseHandle(pi.hProcess);if(output!=INVALID_HANDLE_VALUE)CloseHandle(output);return ok;
}
static BOOL slot(wchar_t *out,DWORD i,const wchar_t *suffix)
{
    wchar_t leaf[40];return swprintf_s(leaf,40,L"%lu.%ls",(unsigned long)i,suffix)>0 && path(out,stage,leaf);
}
/* Interpret format-tool output in the migration coordinator; the format
   executables receive explicit field values and never infer a new root. */
static BOOL rewrite_fields(const wchar_t *file,BOOL link)
{
    static const char *pif_names[]={"PROGRAM=","DIRECTORY=","CONFIG=","AUTOEXEC="};
    static const wchar_t *pif_options[]={L"--program",L"--directory",L"--config",L"--autoexec"};
    static const char *lnk_names[]={"TARGET=","DIRECTORY=","ICON="};
    static const wchar_t *lnk_options[]={L"--target",L"--directory",L"--icon"};
    const char **names=link?lnk_names:pif_names;const wchar_t **options=link?lnk_options:pif_options;
    const wchar_t *args[14],*tool=link?L"LNK.EXE":L"PIF.EXE";wchar_t codepage[16];
    wchar_t *values[4]={0};char listing[16384],*line,*next;DWORD i,n=link?3:4,argc=0;
    BOOL found[4]={0},ok=FALSE;size_t prefix=wcslen(old_root);
    swprintf_s(codepage,16,L"%u",cp);args[0]=L"show";args[1]=file;
    args[2]=L"--codepage";args[3]=codepage;
    if(!run(tool,args,4,listing,sizeof(listing)))goto done;
    for(line=listing;*line;line=next){
        next=strchr(line,'\n');if(next)*next++=0;else next=line+strlen(line);
        {size_t len=strlen(line);if(len&&line[len-1]=='\r')line[len-1]=0;}
        for(i=0;i<n;i++)if(!strncmp(line,names[i],strlen(names[i]))){
            wchar_t *old;size_t length;
            if(found[i])goto done;found[i]=TRUE;old=ini_wide(line+strlen(names[i]));if(!old)goto done;
            length=wcslen(old);
            if(length>=prefix&&CompareStringOrdinal(old,(int)prefix,old_root,(int)prefix,TRUE)==CSTR_EQUAL&&
               (length==prefix||old[prefix]==L'\\'||old[prefix]==L'/')){
                size_t size=wcslen(root)+length-prefix+1;values[i]=calloc(size,sizeof(wchar_t));
                if(!values[i]){free(old);goto done;}
                wcscpy_s(values[i],size,root);wcscat_s(values[i],size,old+prefix);
            }
            free(old);
        }
    }
    /* Missing NT extension fields are valid for a PIF without that record. */
    if(!found[0]||!found[1]||(link&&!found[2]))goto done;
    args[argc++]=L"update";args[argc++]=file;
    for(i=0;i<n;i++)if(values[i]){args[argc++]=options[i];args[argc++]=values[i];}
    if(argc==2){ok=TRUE;goto done;}
    args[argc++]=L"--codepage";args[argc++]=codepage;
    ok=run(tool,args,argc,NULL,0);
done:for(i=0;i<n;i++)free(values[i]);return ok;
}
static BOOL rewrite_group(const wchar_t *file)
{
    static const wchar_t *fields[]={L"program",L"directory",L"icon"};
    const wchar_t *args[8];wchar_t codepage[16],index[16];char text[65536],*end;
    unsigned long count,i;unsigned j;char from[1024],to[1024];
    if(!path_encode(CP_UTF8,old_root,from,sizeof(from))||!path_encode(CP_UTF8,root,to,sizeof(to)))return FALSE;
    swprintf_s(codepage,16,L"%u",cp);args[0]=L"count";args[1]=file;
    if(!run(L"GRP.EXE",args,2,text,sizeof(text)))return FALSE;
    count=strtoul(text,&end,10);while(*end=='\r'||*end=='\n')end++;if(*end||count>255)return FALSE;
    for(i=1;i<=count;i++)for(j=0;j<3;j++){
        wchar_t *updated;BYTE *changed=NULL;DWORD size,changes;size_t len;
        swprintf_s(index,16,L"%lu",i);args[0]=L"get";args[1]=file;args[2]=index;args[3]=fields[j];args[4]=L"--codepage";args[5]=codepage;
        if(!run(L"GRP.EXE",args,6,text,sizeof(text)))return FALSE;
        len=strlen(text);while(len&&(text[len-1]=='\r'||text[len-1]=='\n'))text[--len]=0;
        if(!path_replace((const BYTE*)text,(DWORD)len,from,to,CP_UTF8,FALSE,&changed,&size,&changes))return FALSE;
        if(!changes){HeapFree(GetProcessHeap(),0,changed);continue;}
        updated=ini_wide((const char*)changed);HeapFree(GetProcessHeap(),0,changed);if(!updated)return FALSE;
        args[0]=L"set";args[4]=updated;args[5]=L"--codepage";args[6]=codepage;
        if(!run(L"GRP.EXE",args,7,NULL,0)){free(updated);return FALSE;}free(updated);
    }
    return TRUE;
}
static BOOL rewrite(const wchar_t *input,const wchar_t *output,const wchar_t *extension)
{
    if(!_wcsicmp(extension,L".INI"))return replace_ini_values(input,output);
    if(!_wcsicmp(extension,L".CMD")||!_wcsicmp(extension,L".NT"))return replace_text_file(input,output,old_root,root,FALSE);
    if(!_wcsicmp(extension,L".DAT")){
        return rewrite_registry(input,output);
    }
    if(!CopyFileW(input,output,TRUE)||!SetFileAttributesW(output,FILE_ATTRIBUTE_NORMAL))return FALSE;
    if(!_wcsicmp(extension,L".PIF"))return rewrite_fields(output,FALSE);
    if(!_wcsicmp(extension,L".LNK"))return rewrite_fields(output,TRUE);
    return rewrite_group(output);
}
static BOOL enumerate(const wchar_t *relative)
{
    wchar_t directory[MAX_PATH],pattern[MAX_PATH];WIN32_FIND_DATAW data;HANDLE find;BOOL ok=TRUE;
    if(!path(directory,root,relative)||!path(pattern,directory,L"*"))return FALSE;
    find=FindFirstFileW(pattern,&data);if(find==INVALID_HANDLE_VALUE)return FALSE;
    do{
        wchar_t child[MAX_PATH],input[MAX_PATH],candidate[MAX_PATH];const wchar_t *ext;BOOL selected;
        if(!wcscmp(data.cFileName,L".")||!wcscmp(data.cFileName,L".."))continue;
        if(!*relative&&!_wcsicmp(data.cFileName,L".WINPATH"))continue;
        if(data.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT){ok=FALSE;break;}
        if(!path(child,relative,data.cFileName)||!path(input,root,child)){ok=FALSE;break;}
        /* join_path treats an empty base specially only at this boundary. */
        if(!*relative)wcscpy_s(child,MAX_PATH,data.cFileName);
        if(!path(input,root,child)){ok=FALSE;break;}
        if(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY){if(!enumerate(child)){ok=FALSE;break;}continue;}
        ext=wcsrchr(data.cFileName,L'.');if(!ext)continue;
        selected=!_wcsicmp(ext,L".INI")||!_wcsicmp(ext,L".PIF")||!_wcsicmp(ext,L".GRP")||!_wcsicmp(ext,L".CMD")||!_wcsicmp(ext,L".NT")||
            (version==95&&!_wcsicmp(ext,L".LNK"))||
            (version!=95&&!_wcsicmp(data.cFileName,L"REG.DAT"))||
            (version==95&&(!_wcsicmp(data.cFileName,L"SYSTEM.DAT")||!_wcsicmp(data.cFileName,L"USER.DAT")));
        if(!selected)continue;
        if(entry_count==MAX_FILES||!slot(candidate,entry_count,L"new")){ok=FALSE;break;}
        if(!digest(input,entries[entry_count].before)||!rewrite(input,candidate,ext)||!digest(candidate,entries[entry_count].after)){
            fwprintf(stderr,L"WINPATH: cannot prepare %ls\n",input);DeleteFileW(candidate);ok=FALSE;break;
        }
        if(!memcmp(entries[entry_count].before,entries[entry_count].after,32)){DeleteFileW(candidate);continue;}
        wcscpy_s(entries[entry_count].relative,MAX_PATH,child);entries[entry_count].attributes=data.dwFileAttributes;++entry_count;
    }while(FindNextFileW(find,&data));
    if(ok && GetLastError()!=ERROR_NO_MORE_FILES)ok=FALSE;
    FindClose(find);return ok;
}
