/* SHCC3.10 layout independently implemented from the original read-only
 * win31io.h/regdat16.c contracts. No original implementation is compiled. */
static BOOL shcc(const BYTE *data,DWORD size,const char *from,const char *to,
                 Buffer *out,DWORD *changed)
{
    DWORD nt,count,strings,string_size,hashes,i,bucket,at,offset,n,next;
    BYTE *roles=NULL,*values=NULL,*names=NULL;WORD *stack=NULL;
    DWORD depth=0;BOOL ok=FALSE;Buffer replacement={0};
    if(size<32 || memcmp(data,"SHCC3.10",8) || u32(data+8)!=32)return FALSE;
    nt=u32(data+12);count=u32(data+16);strings=u32(data+20);
    string_size=u32(data+24);hashes=u16(data+28);
    if(nt!=32 || !hashes || count<=hashes+1 || count>8191 ||
       strings!=nt+count*8 || strings>size || string_size!=size-strings || string_size>65535)return FALSE;
    roles=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,count);
    values=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,count);
    names=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,count);
    stack=HeapAlloc(GetProcessHeap(),0,count*sizeof(WORD));
    if(!roles || !values || !names || !stack)goto done;
    roles[0]=1;
    for(bucket=1;bucket<=hashes;bucket++){
        roles[bucket]=1;at=u16(data+nt+bucket*8);
        while(at!=bucket){
            DWORD hash=0,j;
            if(at<=hashes || at>=count || roles[at])goto done;
            roles[at]=2;offset=u16(data+nt+at*8+6);n=u16(data+nt+at*8+4);
            if(!n || offset>string_size || n>string_size-offset || data[strings+offset+n-1])goto done;
            /* Strings are NUL terminated; verify the entire stored hash chain. */
            for(j=0;j+1<n;j++){
                BYTE c=data[strings+offset+j];
                if(!c || c>=128)goto done; /* non-ASCII SHCC hashing needs a proved guest locale */
                hash+=(DWORD)toupper(c);
            }
            if(hash%hashes+1!=bucket)goto done;
            at=u16(data+nt+at*8);
        }
    }
    at=u16(data+nt+2);if(at)stack[depth++]=(WORD)at;
    while(depth){
        DWORD key,value;
        at=stack[--depth];if(at<=hashes || at>=count || roles[at])goto done;
        roles[at]=3;key=u16(data+nt+at*8+4);value=u16(data+nt+at*8+6);
        if(key>=count || roles[key]!=2 || (value && (value>=count || roles[value]!=2)))goto done;
        names[key]=1;if(value)values[value]=1;
        next=u16(data+nt+at*8);if(next){if(depth==count)goto done;stack[depth++]=(WORD)next;}
        next=u16(data+nt+at*8+2);if(next){if(depth==count)goto done;stack[depth++]=(WORD)next;}
    }
    if(!append(out,data,size))goto done;
    for(i=hashes+1;i<count;i++)if(values[i]){
        DWORD changes=0,j;
        offset=u16(data+nt+i*8+6);n=u16(data+nt+i*8+4);drop(&replacement);
        if(!substitute(data+strings+offset,n,from,to,&replacement,&changes,TRUE))goto done;
        if(!changes)continue;
        if(names[i] || replacement.n>65535 || out->n-strings>65535-replacement.n)goto done;
        for(j=0;j+1<replacement.n;j++)if(replacement.p[j]>=128)goto done;
        p16(out->p+nt+i*8+4,replacement.n);p16(out->p+nt+i*8+6,out->n-strings);
        if(!append(out,replacement.p,replacement.n))goto done;*changed+=changes;
    }
    if(*changed){
        p32(out->p+24,out->n-strings);
        for(bucket=1;bucket<=hashes;bucket++)p16(out->p+nt+bucket*8,bucket);
        for(i=hashes+1;i<count;i++)if(roles[i]==2){
            DWORD hash=0,j;offset=u16(out->p+nt+i*8+6);n=u16(out->p+nt+i*8+4);
            for(j=0;j+1<n;j++)hash+=(DWORD)toupper(out->p[strings+offset+j]);
            bucket=hash%hashes+1;
            p16(out->p+nt+i*8,u16(out->p+nt+bucket*8));p16(out->p+nt+bucket*8,i);
        }
    }
    ok=TRUE;
done:
    drop(&replacement);
    if(stack)HeapFree(GetProcessHeap(),0,stack);
    if(names)HeapFree(GetProcessHeap(),0,names);
    if(values)HeapFree(GetProcessHeap(),0,values);
    if(roles)HeapFree(GetProcessHeap(),0,roles);
    return ok;
}
