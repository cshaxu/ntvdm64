/* Generic byte-preserving INI reader/editor. No Windows installation policy. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <fcntl.h>
#include <io.h>
#include "compat/runtime/storage_interface.h"
#include "lib-win32/file/output_interface.h"


typedef struct { size_t begin,end,key,key_end,value,value_end,marker; unsigned section,occurrence; } Entry;
typedef struct { size_t name,end,insert; } Section;
static char *text;
static size_t length;
static Entry *entries;
static Section *sections;
static unsigned entry_count,section_count;
static UINT codepage;
static const wchar_t *comma_section;
static int print_error=1;
static int space(char c){return c==' '||c=='\t';}
static size_t step(size_t i,size_t end){return IsDBCSLeadByteEx(codepage,(BYTE)text[i]) && i+1<end?i+2:i+1;}
static wchar_t *decode(const char *,size_t);
static int equal(size_t a,size_t b,size_t c,size_t d)
{
    wchar_t *left=decode(text+a,b-a),*right=decode(text+c,d-c);
    int same=left&&right&&CompareStringOrdinal(left,-1,right,-1,TRUE)==CSTR_EQUAL;
    free(left);free(right);return same;
}
static wchar_t *decode(const char *s,size_t n)
{
    int count;wchar_t *out;
    if(n>16777216)return NULL;
    if(!n){out=calloc(1,sizeof(wchar_t));return out;}
    count=MultiByteToWideChar(codepage,MB_ERR_INVALID_CHARS,s,(int)n,NULL,0);
    if(!count)return NULL;
    out=calloc((size_t)count+1,sizeof(wchar_t));
    if(out&&!MultiByteToWideChar(codepage,MB_ERR_INVALID_CHARS,s,(int)n,out,count)){free(out);out=NULL;}
    return out;
}
static char *encode(const wchar_t *s)
{
    BOOL used=FALSE;BOOL *check=codepage==CP_UTF8?NULL:&used;
    DWORD flags=codepage==CP_UTF8?WC_ERR_INVALID_CHARS:WC_NO_BEST_FIT_CHARS;
    int count=WideCharToMultiByte(codepage,flags,s,-1,NULL,0,NULL,check);char *out;
    if(!count||used)return NULL;
    out=malloc((size_t)count);
    if(out&&(!WideCharToMultiByte(codepage,flags,s,-1,out,count,NULL,check)||used)){free(out);out=NULL;}
    return out;
}
static int named(size_t a,size_t b,const wchar_t *name)
{
    wchar_t *s=decode(text+a,b-a);int match=s&&CompareStringOrdinal(s,-1,name,-1,TRUE)==CSTR_EQUAL;free(s);return match;
}
static int parse(void)
{
    size_t line=0,lines=1,scan;unsigned current=0;int selected=!comma_section;
    for(scan=0;scan<length;scan++)if(text[scan]=='\r'||text[scan]=='\n')++lines;
    /* At most one entry/section per line; bounded by input size. */
    entries=calloc(lines,sizeof(*entries));sections=calloc(lines+1,sizeof(*sections));
    if(!entries||!sections)return 0;
    section_count=1; /* unnamed preamble */
    if(length>=3&&!memcmp(text,"\xef\xbb\xbf",3)){codepage=CP_UTF8;line=3;}
    sections[0].insert=line;
    while(line<length){
        size_t end=line,next,a,b,mark=(size_t)-1,eq,ve;unsigned j;int quote=0;
        while(end<length&&text[end]!='\r'&&text[end]!='\n')++end;
        next=end;if(next<length&&text[next]=='\r')++next;if(next<length&&text[next]=='\n')++next;
        a=line;b=end;while(a<b&&space(text[a]))++a;while(b>a&&space(text[b-1]))--b;
        if(a<b&&text[a]=='['){
            size_t close=a+1;while(close<b&&text[close]!=']')close=step(close,b);
            if(close==b)return 0;
            for(j=1;j<section_count;j++)if(equal(a+1,close,sections[j].name,sections[j].end))return 0;
            current=section_count++;sections[current].name=a+1;sections[current].end=close;sections[current].insert=next;
            selected=!comma_section||named(a+1,close,comma_section);
        }else if(selected){
            if(a<b&&(text[a]==';'||text[a]=='#')){mark=a++;while(a<b&&space(text[a]))++a;}
            eq=a;while(eq<b&&text[eq]!=(comma_section?',':'='))eq=step(eq,b);
            if(comma_section&&mark==(size_t)-1&&a<b&&(eq==b||eq==a))return 0;
            if(eq<b&&eq>a){
                Entry *e=&entries[entry_count++];size_t k=eq,v=eq+1;
                while(k>a&&space(text[k-1]))--k;if(k==a)return 0;
                while(v<b&&space(text[v]))++v;ve=v;
                while(ve<b){if(text[ve]=='"')quote=!quote;
                    if(!quote&&text[ve]==';'&&ve>eq+1&&space(text[ve-1]))break;ve=step(ve,b);}
                while(ve>v&&space(text[ve-1]))--ve;
                if(ve==v&&v<b&&text[v]==';'){v=eq+1;ve=v;}
                e->begin=line;e->end=next;e->key=a;e->key_end=k;e->value=v;e->value_end=ve;e->marker=mark;e->section=current;e->occurrence=1;
                for(j=0;j+1<entry_count;j++)if(entries[j].section==current&&equal(a,k,entries[j].key,entries[j].key_end))++e->occurrence;
            }
        }
        line=next;
    }
    return 1;
}
static int print_value(size_t a,size_t b,int escape)
{
    wchar_t *wide=decode(text+a,b-a);char *utf8;int n,i;
    if(!wide){print_error=2;return 0;}n=WideCharToMultiByte(CP_UTF8,0,wide,-1,NULL,0,NULL,NULL);utf8=malloc((size_t)n);
    if(!utf8){free(wide);return 0;}WideCharToMultiByte(CP_UTF8,0,wide,-1,utf8,n,NULL,NULL);free(wide);
    for(i=0;i<n-1;i++){if(escape&&utf8[i]=='\\')fputs("\\\\",stdout);else if(escape&&utf8[i]=='\t')fputs("\\t",stdout);else fputc((BYTE)utf8[i],stdout);}
    free(utf8);return !ferror(stdout);
}
/* INF file lists have bare lines rather than key/value pairs. Insert
   after every exact line, preserving the original bytes and line endings. */
static int insert_lines(HANDLE file, const char *anchor, int count, wchar_t **lines)
{
    const char *start=text, *p=text, *end;
    size_t size=strlen(anchor);
    while((end=strchr(p,'\n'))!=NULL){
        const char *nl=end>p && end[-1]=='\r' ? end-1 : end;
        if((size_t)(nl-p)==size && !memcmp(p,anchor,size)){
            if(!lib_win32_file_write_exact(file,start,end+1-start))return 1;
            for(int i=0;i<count;i++){
                char *line=encode(lines[i]);
                if(!line)return 2;
                BOOL ok=lib_win32_file_write_exact(file,line,strlen(line));
                free(line);
                if(!ok||!lib_win32_file_write_exact(file,nl,end+1-nl))return 1;
            }
            start=end+1;
        }
        p=end+1;
    }
    if(start==text)return 2;
    return lib_win32_file_write_exact(file,start,strlen(start)) && FlushFileBuffers(file) ? 0 : 1;
}
int wmain(int argc,wchar_t **argv)
{
    HANDLE file=INVALID_HANDLE_VALUE;int result=2,reading,get,list,base,i,operation=0,created=0;
    unsigned occurrence=0,section=0,matches=0,j;Entry *selected=NULL;char *value=NULL,*key=NULL;
    size_t start=0,finish=0;const wchar_t *source,*output=NULL,*section_name=NULL,*key_name=NULL;
    codepage=GetACP();
    /* Options are shared by all operations and do not select another parser. */
    if(argc<2)goto done;
    int inserting=argc>=6&&!wcscmp(argv[3],L"insert-after");
    if(!wcscmp(argv[1],L"list"))base=3;
    else if(!wcscmp(argv[1],L"get"))base=5;
    else if(inserting)base=argc;
    else if(argc>3&&(!wcscmp(argv[3],L"set")||!wcscmp(argv[3],L"append")))base=7;
    else base=6;
    if(argc<base)goto done;i=base;
    while(i<argc){wchar_t *end;unsigned long n;if(i+1>=argc)goto done;
        if(!wcscmp(argv[i],L"--comma-section")){
            if(comma_section||!*argv[i+1])goto done;
            comma_section=argv[i+1];i+=2;continue;
        }
        n=wcstoul(argv[i+1],&end,10);if(!*argv[i+1]||*end)goto done;
        if(!wcscmp(argv[i],L"--codepage")){if(n>65535||!IsValidCodePage((UINT)n))goto done;codepage=(UINT)n;}
        else if(!wcscmp(argv[i],L"--occurrence")){if(!n||n>1000000)goto done;occurrence=(unsigned)n;}
        else goto done;i+=2;}
    get=base>=2&&!wcscmp(argv[1],L"get");list=base>=2&&!wcscmp(argv[1],L"list");reading=get||list;
    if(comma_section&&!list&&(base!=7||wcscmp(argv[3],L"set")||_wcsicmp(argv[4],comma_section)))goto done;
    if(list){if(base!=3||occurrence)goto done;source=argv[2];}
    else if(get){if(base!=5)goto done;source=argv[2];section_name=argv[3];key_name=argv[4];}
    else if(inserting){
        for(i=4;i<argc;i++)if(!*argv[i]||wcspbrk(argv[i],L"\r\n"))goto done;
        key=encode(argv[4]);
        if(!key)goto done;
        source=argv[1];output=argv[2];
    }
    else{
        if(base<6)goto done;source=argv[1];output=argv[2];section_name=argv[4];key_name=argv[5];
        if(!wcscmp(argv[3],L"set"))operation=1;
        else if(!wcscmp(argv[3],L"append"))operation=2;
        else if(!wcscmp(argv[3],L"delete"))operation=3;
        else if(!wcscmp(argv[3],L"comment"))operation=4;
        else if(!wcscmp(argv[3],L"uncomment"))operation=5;
        else goto done;
        if(base!=((operation<=2)?7:6)|| (operation==2&&occurrence))goto done;
    }
    lib_status status=compat_runtime_win32_read_text(source,16777216u,&text);
    if(status){if(status!=LIB_STATUS_LIMIT_EXCEEDED&&status!=LIB_STATUS_INVALID_ARGUMENT)result=1;goto done;}
    if(inserting)goto create;
    length=strlen(text);if(!parse())goto done;
    if(list){
        _setmode(_fileno(stdout),_O_BINARY);
        for(j=0;j<entry_count;j++){Entry *e=&entries[j];Section *s=&sections[e->section];
            printf("%u\t%s\t",e->occurrence,e->marker==(size_t)-1?"active":"commented");
            if(!print_value(s->name,s->end,1)||putchar('\t')==EOF||!print_value(e->key,e->key_end,1)||putchar('\t')==EOF||!print_value(e->value,e->value_end,1)||putchar('\n')==EOF){result=print_error;goto done;}}
        result=fflush(stdout)?1:0;goto done;
    }
    if(!*key_name||wcspbrk(key_name,L"=\r\n\t")||wcspbrk(section_name,L"[]\r\n"))goto done;
    for(j=0;j<section_count;j++)if(named(sections[j].name,sections[j].end,section_name)){section=j;++matches;}
    if(matches!=1)goto done;matches=0;
    for(j=0;j<entry_count;j++){Entry *e=&entries[j];
        if(!occurrence&&(get||operation==1||operation==3)&&e->marker!=(size_t)-1)continue;
        if(e->section==section&&named(e->key,e->key_end,key_name)&&(!occurrence||e->occurrence==occurrence)){selected=e;++matches;}}
    if(operation!=2&&matches!=1)goto done;
    if(get){_setmode(_fileno(stdout),_O_BINARY);result=print_value(selected->value,selected->value_end,0)?(fflush(stdout)?1:0):print_error;goto done;}
    if(!reading&&operation<=2){if(wcspbrk(argv[6],L"\r\n"))goto done;value=encode(argv[6]);key=encode(key_name);if(!value||!key)goto done;}
    if(operation==1){start=selected->value;finish=selected->value_end;}
    else if(operation==2){start=finish=sections[section].insert;}
    else if(operation==3){start=selected->begin;finish=selected->end;}
    else if(operation==4){start=finish=selected->key;}
    else {start=selected->marker;finish=start+1;}
    if((operation==4&&selected->marker!=(size_t)-1)||(operation==5&&selected->marker==(size_t)-1))start=finish=0;
create:
    file=CreateFileW(output,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file==INVALID_HANDLE_VALUE){result=1;goto done;}created=1;result=1;
    if(inserting){result=insert_lines(file,key,argc-5,argv+5);goto done;}
    if(!lib_win32_file_write_exact(file,text,start))goto done;
    if(operation==1&&!lib_win32_file_write_exact(file,value,strlen(value)))goto done;
    if(operation==2){const char *nl="\r\n";size_t nn=2;
        if(start&&text[start-1]=='\n'&&(start<2||text[start-2]!='\r')){nl="\n";nn=1;}
        else if(start&&text[start-1]=='\r'){nl="\r";nn=1;}
        if(section&&start&&text[start-1]!='\n'&&text[start-1]!='\r'&&!lib_win32_file_write_exact(file,nl,nn))goto done;
        if(!lib_win32_file_write_exact(file,key,strlen(key))||!lib_win32_file_write_exact(file,"=",1)||!lib_win32_file_write_exact(file,value,strlen(value))||!lib_win32_file_write_exact(file,nl,nn))goto done;
    }
    if(operation==4&&selected->marker==(size_t)-1&&!lib_win32_file_write_exact(file,";",1))goto done;
    if(!lib_win32_file_write_exact(file,text+finish,length-finish)||!FlushFileBuffers(file))goto done;result=0;
done:
    if(file!=INVALID_HANDLE_VALUE){CloseHandle(file);if(created&&result)DeleteFileW(output);}
    free(value);free(key);lib_release(text);free(entries);free(sections);
    if(result)fprintf(stderr,"INI: %s (exit %d)\n",result==2?"invalid or ambiguous input/arguments":"I/O failure",result);
    return result;
}
