#pragma once
#include "../guest-fs/guest_file_nt_interface.h"
#define DOS_DOT L'"'
#define DOS_QM L'>'
typedef struct {ULONG FileSystemAttributes;LONG MaximumComponentNameLength;ULONG FileSystemNameLength;WCHAR FileSystemName[1];} FILE_FS_ATTRIBUTE_INFORMATION;
#define FileFsAttributeInformation 5
#define FileBasicInformation ((FILE_INFORMATION_CLASS)4)
#define FILE_REMOVABLE_MEDIA 1
typedef enum {RtlPathTypeUnknown,RtlPathTypeUncAbsolute,RtlPathTypeDriveAbsolute,RtlPathTypeDriveRelative,
    RtlPathTypeRooted,RtlPathTypeRelative,RtlPathTypeLocalDevice,RtlPathTypeRootLocalDevice} RTL_PATH_TYPE;
typedef struct {UNICODE_STRING RelativeName;HANDLE ContainingDirectory;PVOID CurDirRef;} RTL_RELATIVE_NAME;
typedef struct {USHORT Checksum;BOOLEAN ChecksumInserted;UCHAR NameLength;WCHAR NameBuffer[8];ULONG ExtensionLength;WCHAR ExtensionBuffer[4];ULONG LastIndexValue;} GENERATE_NAME_CONTEXT;
NTSYSAPI NTSTATUS NTAPI RtlAppendUnicodeStringToString(PUNICODE_STRING,PCUNICODE_STRING);
NTSYSAPI WCHAR NTAPI RtlUpcaseUnicodeChar(WCHAR);
NTSYSAPI VOID NTAPI RtlGenerate8dot3Name(PUNICODE_STRING,BOOLEAN,GENERATE_NAME_CONTEXT *,PUNICODE_STRING);
NTSYSAPI RTL_PATH_TYPE NTAPI RtlDetermineDosPathNameType_U(PCWSTR);
NTSYSAPI LONG NTAPI RtlCompareUnicodeString(PCUNICODE_STRING,PCUNICODE_STRING,BOOLEAN);
NTSYSAPI ULONG NTAPI RtlIsDosDeviceName_U(PCWSTR);
NTSYSAPI NTSTATUS NTAPI RtlUpcaseUnicodeStringToCountedOemString(POEM_STRING,PCUNICODE_STRING,BOOLEAN);
