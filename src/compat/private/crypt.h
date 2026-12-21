#pragma once
typedef struct { BYTE data[16]; } LM_OWF_PASSWORD,*PLM_OWF_PASSWORD;
typedef struct { BYTE data[16]; } ENCRYPTED_LM_OWF_PASSWORD,*PENCRYPTED_LM_OWF_PASSWORD;
typedef struct { BYTE data[8]; } LM_SESSION_KEY;
#define RtlCalculateLmOwfPassword SystemFunction006
#define RtlEncryptLmOwfPwdWithLmOwfPwd SystemFunction012
#define RtlEncryptLmOwfPwdWithLmSesKey SystemFunction016
NTSTATUS NTAPI RtlCalculateLmOwfPassword(char *,PLM_OWF_PASSWORD);
NTSTATUS NTAPI RtlEncryptLmOwfPwdWithLmOwfPwd(PLM_OWF_PASSWORD,PLM_OWF_PASSWORD,PENCRYPTED_LM_OWF_PASSWORD);
NTSTATUS NTAPI RtlEncryptLmOwfPwdWithLmSesKey(PLM_OWF_PASSWORD,LM_SESSION_KEY *,PENCRYPTED_LM_OWF_PASSWORD);
