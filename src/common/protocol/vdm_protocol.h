/* Shared Check/Get and native launch wire declarations. C-only clients do not need service.h. */
#ifdef __midl
cpp_quote("#ifndef COMMON_VDM_TYPES_H")
cpp_quote("#define COMMON_VDM_TYPES_H")
#define VDM_BYTES [unique, size_is(size)] byte
#define VDM_ID hyper
#define VDM_TIME unsigned hyper
#else
#include <stdint.h>
#include <stddef.h>
#define VDM_BYTES unsigned char
#define VDM_ID int64_t
#define VDM_TIME uint64_t
#endif
#ifndef COMMON_VDM_TYPES_H
#define COMMON_VDM_TYPES_H
/* A copied identity selects the object. PIDs and VM numbers are display data. */
typedef struct _DTASKMGR_KEY {
    VDM_TIME instance;
    unsigned long category,generation;
    VDM_TIME object;
} DTASKMGR_KEY;
typedef struct _DTASKMGR_WORKER {
    DTASKMGR_KEY key,parent;
    unsigned long depth,display_state,actions,process_id,kind,state;
    VDM_TIME started_filetime;
    unsigned long task,stack_depth;
    wchar_t image[260];
    VDM_TIME frontend_vm;
} DTASKMGR_WORKER;
typedef struct _WORKER_TRACE_NODE {
    VDM_TIME node,parent;
    unsigned long relation,source,kind,state;
    unsigned long process_id,task,flags,reserved;
    unsigned long dos_psp,reserved2;
    VDM_TIME entered_order,created_filetime;
    wchar_t image[260];
} WORKER_TRACE_NODE;
typedef struct common_dos_observation {
    VDM_TIME event_filetime,occurrence,parent,direct;
    unsigned long event,psp,parent_psp,flags;
    wchar_t image[260];
} common_dos_observation;
typedef struct broker_vdm_startup {
    unsigned long present,x,y,x_size,y_size,x_chars,y_chars,fill,flags,show;
} broker_vdm_startup;
typedef struct VDM_BUFFER {
    unsigned long size;
    VDM_BYTES *data;
} VDM_BUFFER;
/* Application, command, directory and environment, counted in UTF-16 units. */
typedef struct VDM_TEXT {
#ifdef __midl
    [range(0,524288)] unsigned long size;
    [unique, size_is(size)] wchar_t *data;
#else
    unsigned long size;
    wchar_t *data;
#endif
} VDM_TEXT;
typedef struct VDM_NATIVE {
    unsigned long console_mask;
    VDM_ID standard[3];
    VDM_TEXT fields[4];
} VDM_NATIVE;
typedef struct VDM_CHECK {
    unsigned long binary_type,code_page,creation_flags,console_mode,streams[3];
    unsigned short drive;
    broker_vdm_startup startup;
    VDM_BUFFER fields[8];
} VDM_CHECK;
typedef struct VDM_CHECK_RESULT {
    long status;
    unsigned long task;
    unsigned short state;
} VDM_CHECK_RESULT;
typedef struct VDM_GET {
    unsigned long task,exit_code,capacity[8];
    unsigned short state;
    unsigned char present;
} VDM_GET;
typedef struct VDM_GET_RESULT {
    long status;
    unsigned long task,code_page,creation_flags,exit_code,required[8];
    unsigned short drive,state;
    unsigned char from_bat,standard_mask;
    VDM_ID direct;
    broker_vdm_startup startup;
    VDM_BUFFER fields[8];
} VDM_GET_RESULT;
#endif
#undef VDM_ID
#undef VDM_TIME
#undef VDM_BYTES
#ifdef __midl
cpp_quote("#endif")
#elif !defined(INTERFACE_VDM_PROTOCOL_H)
#define INTERFACE_VDM_PROTOCOL_H
enum { DOS_OBSERVATION_ENTER=1, DOS_OBSERVATION_EXIT, DOS_OBSERVATION_GAP };
enum broker_vdm_operation {
    BROKER_VDM_CHECK=1, BROKER_VDM_UPDATE, BROKER_VDM_GET_NEXT,
    BROKER_VDM_EXIT, BROKER_VDM_IS_FIRST, BROKER_VDM_EXIT_CODE,
    BROKER_VDM_REENTER, BROKER_VDM_SET_DIRECTORIES, BROKER_VDM_GET_DIRECTORIES,
    BROKER_VDM_BAT, BROKER_VDM_WOWEXEC
};
enum broker_vdm_payload_field {
    BROKER_VDM_COMMAND, BROKER_VDM_APPLICATION, BROKER_VDM_PIF,
    BROKER_VDM_DIRECTORY, BROKER_VDM_ENVIRONMENT, BROKER_VDM_DESKTOP,
    BROKER_VDM_TITLE, BROKER_VDM_RESERVED, BROKER_VDM_PAYLOAD_FIELDS
};
#ifdef __cplusplus
extern "C"
#endif
void OpenNtBaseReleaseGetCommand(VDM_GET_RESULT *);
#endif
