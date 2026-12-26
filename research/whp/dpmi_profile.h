#include <vdm.h>
#include <nt_vdd.h>
#define _X86_
#include <softpc.h>
#undef DECLARE_LocalVdmContext
#define DECLARE_LocalVdmContext VDM_TIB *_LocalVdmTib=NtCurrentTeb()->Vdm; WOW64_CONTEXT *_LocalVdmContext=&_LocalVdmTib->VdmContext
typedef struct {ULONG Start,Length; LDT_ENTRY LdtEntries[1];} PROCESS_LDT_INFORMATION,*PPROCESS_LDT_INFORMATION;
typedef struct {ULONG Selector0,Entry0Low,Entry0Hi,Selector1,Entry1Low,Entry1Hi;} VDMSET_LDT_ENTRIES_DATA;
typedef struct {PVOID LdtInformation; ULONG LdtInformationLength;} VDMSET_PROCESS_LDT_INFO_DATA;
#define VdmSetInt21Handler ((VDMSERVICECLASS)5)
#define VdmSetLdtEntries ((VDMSERVICECLASS)10)
#define VdmSetProcessLdtInfo ((VDMSERVICECLASS)11)
#ifndef VDprint
extern ULONG VdmDebugLevel;
#define VDP_LEVEL_ERROR 2
#define VDprint(level, args) do {if((level)<=(VdmDebugLevel&15)) DbgPrint args;} while(0)
#endif
