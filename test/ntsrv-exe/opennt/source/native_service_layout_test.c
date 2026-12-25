#include <base_server.h>
#include "basesrv.h"
#include "common/protocol/vdm_protocol_interface.h"
#include <stdio.h>
#include <stdint.h>

/* Local CSR and NDR pointer slots follow the consumer ABI. Numeric
 * identities in HANDLE-shaped fields are not actual kernel HANDLEs.
 * These structures hold only the fields used locally. No LPC header is
 * serialized or stored. */
int main(void)
{
    static const uint32_t ids[]={2u,0x80000002u,0xfffffffeu};
    unsigned i;
    size_t native_bits=sizeof(void *)*8;
    if(sizeof(ULONG)!=4 || sizeof(DWORD)!=4 ||
       sizeof(VDM_CHECK)!=(native_bits==64?200u:136u) || sizeof(VDM_CHECK_RESULT)!=12 ||
       sizeof(VDM_GET)!=44 || sizeof(VDM_GET_RESULT)!=(native_bits==64?240u:176u))return 1;
    if(sizeof(CLIENT_ID)!=2*sizeof(void *) ||
       sizeof(CSR_THREAD)!=(native_bits==64?24u:12u) ||
       sizeof(CSR_PROCESS)!=(native_bits==64?48u:28u) ||
       sizeof(BASE_API_MSG)!=(native_bits==64?184u:116u) ||
       sizeof(DOSRECORD)!=(native_bits==64?40u:24u) ||
       sizeof(CONSOLERECORD)!=(native_bits==64?80u:52u) ||
       sizeof(WOWRECORD)!=(native_bits==64?40u:24u)){
        fprintf(stderr,"CSR layout mismatch: bits=%zu client=%zu thread=%zu process=%zu message=%zu dos=%zu console=%zu wow=%zu\n",
            native_bits,sizeof(CLIENT_ID),sizeof(CSR_THREAD),
            sizeof(CSR_PROCESS),sizeof(BASE_API_MSG),sizeof(DOSRECORD),
            sizeof(CONSOLERECORD),sizeof(WOWRECORD));
        return 2;
    }
    for(i=0;i<sizeof(ids)/sizeof(ids[0]);++i){
        HANDLE receipt=(HANDLE)(ULONG_PTR)ids[i];
        HANDLE tagged=(HANDLE)((ULONG_PTR)receipt|1u);
        HANDLE restored=(HANDLE)((ULONG_PTR)tagged&~(ULONG_PTR)1u);
        CLIENT_ID client={(HANDLE)(ULONG_PTR)ids[i],(HANDLE)(ULONG_PTR)ids[i]};
        if(restored!=receipt || (DWORD)(ULONG_PTR)restored!=ids[i] ||
           (DWORD)(ULONG_PTR)client.UniqueProcess!=ids[i] ||
           (DWORD)(ULONG_PTR)client.UniqueThread!=ids[i])return 3;
    }
    printf("PASS %zu-bit native CSR layouts; typed Check/Get; high numeric PID/TID/receipt and parent tag identities\n",native_bits);
    return 0;
}
