/* One layout for C consumers and the MIDL-generated declarations. */
#ifdef __midl
cpp_quote("#ifndef RUN16_WIRE_TYPES")
cpp_quote("#define RUN16_WIRE_TYPES")
#define SIGNED64 hyper
#define UNSIGNED64 unsigned hyper
#define COUNTED [unique,size_is(size)]
#define TEXT_LIMIT [range(0,524288)]
#else
#pragma once
#include <stddef.h>
#include <stdint.h>
#define SIGNED64 int64_t
#define UNSIGNED64 uint64_t
#define COUNTED
#define TEXT_LIMIT
#endif

#ifndef RUN16_WIRE_TYPES
#define RUN16_WIRE_TYPES
typedef struct common_frontend_key {
    UNSIGNED64 instance;
    unsigned long generation;
} common_frontend_key;
typedef struct _DTASKMGR_KEY {
    UNSIGNED64 instance;
    unsigned long category, generation;
    UNSIGNED64 object;
} DTASKMGR_KEY;
typedef struct _DTASKMGR_WORKER {
    DTASKMGR_KEY key, parent;
    unsigned long depth, display_state, actions, process_id, kind, state;
    UNSIGNED64 started_filetime;
    unsigned long task, stack_depth;
    wchar_t image[260];
    UNSIGNED64 frontend_vm;
} DTASKMGR_WORKER;
typedef struct _WORKER_TRACE_NODE {
    UNSIGNED64 node, parent;
    unsigned long relation, source, kind, state, process_id, task, flags, reserved, dos_psp, reserved2;
    UNSIGNED64 entered_order, created_filetime;
    wchar_t image[260];
} WORKER_TRACE_NODE;
typedef struct common_dos_observation {
    UNSIGNED64 event_filetime, occurrence, parent, direct;
    unsigned long event, psp, parent_psp, flags;
    wchar_t image[260];
} common_dos_observation;

typedef struct VDM_TEXT {
    TEXT_LIMIT unsigned long size;
    COUNTED wchar_t *data;
} VDM_TEXT;
typedef struct VDM_NATIVE {
    unsigned long console_mask;
    SIGNED64 standard[3];
    VDM_TEXT fields[4];
} VDM_NATIVE;
typedef struct broker_vdm_startup {
    unsigned long present, x, y, x_size, y_size, x_chars, y_chars, fill, flags, show;
} broker_vdm_startup;
typedef struct VDM_BUFFER {
    unsigned long size;
    COUNTED unsigned char *data;
} VDM_BUFFER;
typedef struct VDM_CHECK {
    unsigned long binary_type, code_page, creation_flags, console_mode, streams[3];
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
    unsigned long task, exit_code, capacity[8];
    unsigned short state;
    unsigned char present;
} VDM_GET;
typedef struct VDM_GET_RESULT {
    long status;
    unsigned long task, code_page, creation_flags, exit_code, required[8];
    unsigned short drive, state;
    unsigned char from_bat;
    SIGNED64 direct;
    broker_vdm_startup startup;
    VDM_BUFFER fields[8];
} VDM_GET_RESULT;
#endif
#undef SIGNED64
#undef UNSIGNED64
#undef COUNTED
#undef TEXT_LIMIT
#ifdef __midl
cpp_quote("#endif")
#else
enum { DOS_OBSERVATION_ENTER=1, DOS_OBSERVATION_EXIT, DOS_OBSERVATION_GAP };
enum broker_vdm_payload_field {
    BROKER_VDM_COMMAND, BROKER_VDM_APPLICATION, BROKER_VDM_PIF, BROKER_VDM_DIRECTORY,
    BROKER_VDM_ENVIRONMENT, BROKER_VDM_DESKTOP, BROKER_VDM_TITLE, BROKER_VDM_RESERVED,
    BROKER_VDM_PAYLOAD_FIELDS
};
#ifdef __cplusplus
extern "C"
#endif
void OpenNtBaseReleaseGetCommand(VDM_GET_RESULT *);
#endif
