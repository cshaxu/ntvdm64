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
    BYTE *result;
    if(!f || f>32767 || t>32767 || length>16777216)return FALSE;
    capacity=(size_t)length+(t>f?(size_t)length/f*(t-f):0)+1;
    if(capacity>16777217)return FALSE;
    result=HeapAlloc(GetProcessHeap(),0,capacity);
    if(!result)return FALSE;
    *changes=0;
    while(at<length){
        BOOL match=length-at>=f && !_strnicmp((const char*)input+at,from,f);
        if(!literal)match=match && (!at || path_delimiter(input[at-1])) &&
            (at+f==length || input[at+f]=='\\' || input[at+f]=='/' || path_delimiter(input[at+f]));
        if(match){memcpy(result+w,to,t);w+=t;at+=f;++*changes;}
        else {
            result[w++]=input[at++];
            if(IsDBCSLeadByteEx(cp,input[at-1]) && at<length)result[w++]=input[at++];
        }
    }
    result[w]=0;*output=result;*output_length=(DWORD)w;return TRUE;
}
#endif
