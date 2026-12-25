#pragma once
#pragma pack(push,1)
typedef struct { LPSTR Recipient; BYTE *Buffer; WORD BufLen; } XS_NET_MESSAGE_BUFFER_SEND;
typedef struct { WORD Level; BYTE *Buffer; WORD BufLen,EntriesRead,TotalAvail; DWORD ServerType; LPSTR Domain; } XS_NET_SERVER_ENUM_2;
typedef struct { LPSTR Service; WORD OpCode,Arg; BYTE *Buffer; WORD BufLen; } XS_NET_SERVICE_CONTROL;
typedef struct { WORD Level; BYTE *Buffer; WORD BufLen; } XS_NET_USE_ADD;
typedef struct { LPSTR UseName; WORD Force; } XS_NET_USE_DEL;
typedef struct { WORD Level; BYTE *Buffer; WORD BufLen,EntriesRead,TotalAvail; } XS_NET_USE_ENUM;
typedef struct { LPSTR UseName; WORD Level; BYTE *Buffer; WORD BufLen,TotalAvail; } XS_NET_USE_GET_INFO;
typedef struct { WORD Level; BYTE *Buffer; WORD BufLen,TotalAvail; } XS_NET_WKSTA_GET_INFO;
#pragma pack(pop)
