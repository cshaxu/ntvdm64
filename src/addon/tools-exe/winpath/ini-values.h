/* Relocation policy: enumerate INI fields, transform values, then invoke
 * the sibling generic editor by section/key/occurrence. */
static BOOL replace_text_file(const wchar_t *input,const wchar_t *output,
                              const wchar_t *from,const wchar_t *to,BOOL literal)
{
    HANDLE f=INVALID_HANDLE_VALUE,g=INVALID_HANDLE_VALUE;BYTE *bytes=NULL,*changed=NULL;
    DWORD n,got,written,changes,size;LARGE_INTEGER length;char old[1024],fresh[1024];BOOL ok=FALSE;
    if(!path_encode(cp,from,old,sizeof(old))||!path_encode(cp,to,fresh,sizeof(fresh)))return FALSE;
    f=CreateFileW(input,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);if(f==INVALID_HANDLE_VALUE)goto done;
    if(!GetFileSizeEx(f,&length)||length.QuadPart<0||length.QuadPart>16777216)goto done;
    n=(DWORD)length.QuadPart;
    bytes=HeapAlloc(GetProcessHeap(),0,(size_t)n+1);if(!bytes)goto done;
    if(!ReadFile(f,bytes,n,&got,NULL)||got!=n)goto done;
    if(literal && n>=4 && (!memcmp(bytes,"CREG",4)||!memcmp(bytes,"SHCC",4)||!memcmp(bytes,"regf",4)))goto done;
    if(!path_replace(bytes,n,old,fresh,cp,literal,&changed,&size,&changes))goto done;
    g=CreateFileW(output,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);if(g==INVALID_HANDLE_VALUE)goto done;
    ok=WriteFile(g,changed,size,&written,NULL)&&written==size&&FlushFileBuffers(g);
done:
    if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);
    if(g!=INVALID_HANDLE_VALUE){CloseHandle(g);if(!ok)DeleteFileW(output);}
    if(bytes)HeapFree(GetProcessHeap(),0,bytes);if(changed)HeapFree(GetProcessHeap(),0,changed);return ok;
}
static BOOL unescape_ini(char *s)
{
    char *w=s;
    while(*s){if(*s=='\\'){++s;if(*s=='t')*w++='\t';else if(*s=='\\')*w++='\\';else return FALSE;++s;}else *w++=*s++;}
    *w=0;return TRUE;
}
static wchar_t *ini_wide(const char *s)
{
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s,-1,NULL,0);wchar_t *w;
    if(!n)return NULL;w=calloc((size_t)n,sizeof(wchar_t));if(w)MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s,-1,w,n);return w;
}
static BOOL replace_ini_values(const wchar_t *input,const wchar_t *output)
{
    const DWORD capacity=64*1024*1024;char *listing=malloc(capacity),*line,*next;
    wchar_t codepage[16],temporary[MAX_PATH];const wchar_t *args[10];
    char old[1024],fresh[1024];BOOL ok=FALSE,created=FALSE;DWORD modifications=0;
    if(!listing)return FALSE;
    if(swprintf_s(temporary,MAX_PATH,L"%ls.ini-step",output)<0)goto done;
    if(GetFileAttributesW(output)!=INVALID_FILE_ATTRIBUTES||GetFileAttributesW(temporary)!=INVALID_FILE_ATTRIBUTES)goto done;
    swprintf_s(codepage,16,L"%u",cp);
    if(!path_encode(CP_UTF8,old_root,old,sizeof(old))||!path_encode(CP_UTF8,root,fresh,sizeof(fresh)))goto done;
    args[0]=L"list";args[1]=input;args[2]=L"--codepage";args[3]=codepage;
    if(!run(L"INI.EXE",args,4,listing,capacity))goto done;
    for(line=listing;*line;line=next){
        char *fields[5],*tab;unsigned j;BYTE *replacement=NULL;DWORD size,changes;wchar_t *wide[4]={0};BOOL edited;
        next=strchr(line,'\n');if(!next)goto done;*next++=0;
        fields[0]=line;for(j=1;j<5;j++){tab=strchr(fields[j-1],'\t');if(!tab)goto done;*tab=0;fields[j]=tab+1;}
        for(j=2;j<5;j++)if(!unescape_ini(fields[j]))goto done;
        if(!path_replace((BYTE*)fields[4],(DWORD)strlen(fields[4]),old,fresh,CP_UTF8,FALSE,&replacement,&size,&changes))goto done;
        if(!changes){HeapFree(GetProcessHeap(),0,replacement);continue;}
        wide[0]=ini_wide(fields[2]);wide[1]=ini_wide(fields[3]);wide[2]=ini_wide((char*)replacement);wide[3]=ini_wide(fields[0]);
        HeapFree(GetProcessHeap(),0,replacement);
        if(!wide[0]||!wide[1]||!wide[2]||!wide[3]){for(j=0;j<4;j++)free(wide[j]);goto done;}
        args[0]=modifications?output:input;args[1]=temporary;args[2]=L"set";args[3]=wide[0];args[4]=wide[1];args[5]=wide[2];
        args[6]=L"--occurrence";args[7]=wide[3];args[8]=L"--codepage";args[9]=codepage;
        edited=run(L"INI.EXE",args,10,NULL,0);for(j=0;j<4;j++)free(wide[j]);if(!edited)goto done;
        if(!MoveFileExW(temporary,output,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){DeleteFileW(temporary);goto done;}
        created=TRUE;++modifications;
    }
    if(!modifications){if(!CopyFileW(input,output,TRUE))goto done;created=TRUE;}
    ok=TRUE;
done:if(!ok&&created)DeleteFileW(output);free(listing);return ok;
}
