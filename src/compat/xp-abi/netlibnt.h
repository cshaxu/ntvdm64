#pragma once
DWORD NetpNtStatusToApiStatus(NTSTATUS);
void NetpCopyWStrToStr(char *,const WCHAR *);
#define IS_PATH_SEPARATOR(ch) ((ch)==47 || (ch)==92)
