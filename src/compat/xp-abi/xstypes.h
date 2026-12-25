#pragma once
typedef struct { WORD Status,Converter; LPWSTR ClientMachineName,ClientTransportName; BYTE *ServerName,*EncryptionKey; DWORD Flags; } XS_PARAMETER_HEADER;
