/* Byte-preserving path replacement shared by offline configuration owners.
 * Never match within a DBCS character or a longer path component. */
#ifndef ADDON_PATH_REPLACE_H
#define ADDON_PATH_REPLACE_H
static __inline BOOL path_delimiter(unsigned char c)
{
    return !c || c==' ' || c=='\t' || c=='\r' || c=='\n' ||
           c=='"' || c=='\'' || c=='=' || c==',' || c==';' || c=='(' || c==')';
}
static __inline BOOL path_encode(UINT cp,const wchar_t *s,char *out,int capacity)
{
    BOOL used=FALSE;
    return WideCharToMultiByte(cp,cp==CP_UTF8?WC_ERR_INVALID_CHARS:WC_NO_BEST_FIT_CHARS,s,-1,out,capacity,NULL,cp==CP_UTF8?NULL:&used)>1 && !used;
}
static __inline BOOL path_replace(const BYTE *input,DWORD length,const char *from,
                         const char *to,UINT cp,BOOL literal,BYTE **output,
                         DWORD *output_length,DWORD *changes)
{
    size_t f=strlen(from),t=strlen(to),capacity,at=0,w=0;
    BYTE *result;wchar_t *needle=NULL,*candidate=NULL;int needle_length;
    if(!f || f>32767 || t>32767 || length>16777216)return FALSE;
    needle=HeapAlloc(GetProcessHeap(),0,(f+1)*sizeof(wchar_t));
    candidate=HeapAlloc(GetProcessHeap(),0,(f+1)*sizeof(wchar_t));
    if(!needle||!candidate)goto fail;
    needle_length=MultiByteToWideChar(cp,MB_ERR_INVALID_CHARS,from,(int)f,needle,(int)f);
    if(!needle_length)goto fail;
    capacity=(size_t)length+(t>f?(size_t)length/f*(t-f):0)+1;
    if(capacity>16777217)goto fail;
    result=HeapAlloc(GetProcessHeap(),0,capacity);
    if(!result)goto fail;
    *changes=0;
    while(at<length){
        BOOL match=length-at>=f;
        if(!literal)match=match && (!at || path_delimiter(input[at-1])) &&
            (at+f==length || input[at+f]=='\\' || input[at+f]=='/' || path_delimiter(input[at+f]));
        if(match && (unsigned char)from[0]<128 && input[at]<128 &&
           toupper((unsigned char)from[0])!=toupper(input[at]))match=FALSE;
        if(match){
            int n=MultiByteToWideChar(cp,MB_ERR_INVALID_CHARS,(const char*)input+at,(int)f,candidate,(int)f);
            match=n && CompareStringOrdinal(needle,needle_length,candidate,n,TRUE)==CSTR_EQUAL;
        }
        if(match){memcpy(result+w,to,t);w+=t;at+=f;++*changes;}
        else {
            DWORD n=1;BYTE first=input[at];
            if(cp==CP_UTF8){
                if(first>=0xc2&&first<=0xdf)n=2;
                else if(first>=0xe0&&first<=0xef)n=3;
                else if(first>=0xf0&&first<=0xf4)n=4;
                if(n>length-at || !MultiByteToWideChar(cp,MB_ERR_INVALID_CHARS,(const char*)input+at,n,candidate,(int)f))n=1;
            }else if(IsDBCSLeadByteEx(cp,first) && length-at>1)n=2;
            while(n--)result[w++]=input[at++];
        }
    }
    result[w]=0;*output=result;*output_length=(DWORD)w;
    HeapFree(GetProcessHeap(),0,needle);HeapFree(GetProcessHeap(),0,candidate);return TRUE;
fail:
    if(needle)HeapFree(GetProcessHeap(),0,needle);
    if(candidate)HeapFree(GetProcessHeap(),0,candidate);return FALSE;
}
#endif
