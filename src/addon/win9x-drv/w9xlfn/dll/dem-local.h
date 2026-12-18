/* Local XP DEM contracts. No worker DLL exports. */
typedef struct { WORD uDosDate, uDosTime, uMilliseconds; } DOS_TIME_INFO;
NTSTATUS demLFNGenerateShortFileName(LPSTR, LPSTR, USHORT, USHORT);
DWORD dempLFNConvertFileTime(FILETIME *, FILETIME *, UINT);
DWORD demLFNFileTimeControl(UINT, FILETIME *, DOS_TIME_INFO *);
BOOL dempUseUTCTimeByHandle(HANDLE);
BOOL dempLFNMatchFile(PWIN32_FIND_DATAW, USHORT, USHORT);
DWORD dempLFNFindNextFile(HANDLE, PWIN32_FIND_DATAW, USHORT, USHORT);
