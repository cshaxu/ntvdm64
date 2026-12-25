/* One layout for C consumers and the MIDL-generated declarations. */
#ifdef __midl
cpp_quote("#ifndef RUN16_WIRE_TYPES")
cpp_quote("#define RUN16_WIRE_TYPES")
#define COMMON_PROTOCOL_SIGNED64 hyper
#define COMMON_PROTOCOL_UNSIGNED64 unsigned hyper
#define COMMON_PROTOCOL_COUNTED [unique,size_is(size)]
#define COMMON_PROTOCOL_TEXT_LIMIT [range(0,524288)]
#else
#pragma once
#include <stddef.h>
#include <stdint.h>
#define COMMON_PROTOCOL_SIGNED64 int64_t
#define COMMON_PROTOCOL_UNSIGNED64 uint64_t
#define COMMON_PROTOCOL_COUNTED
#define COMMON_PROTOCOL_TEXT_LIMIT
#endif

#ifndef RUN16_WIRE_TYPES
#define RUN16_WIRE_TYPES
typedef struct common_frontend_key {
    COMMON_PROTOCOL_UNSIGNED64 instance;
    unsigned long generation;
} common_frontend_key;
typedef struct _DTASKMGR_KEY {
    COMMON_PROTOCOL_UNSIGNED64 instance;
    unsigned long category, generation;
    COMMON_PROTOCOL_UNSIGNED64 object;
} DTASKMGR_KEY;
typedef struct _DTASKMGR_WORKER {
    DTASKMGR_KEY key, parent;
    unsigned long depth, display_state, actions, process_id, kind, state;
    COMMON_PROTOCOL_UNSIGNED64 started_filetime;
    unsigned long task, stack_depth;
    wchar_t image[260];
    COMMON_PROTOCOL_UNSIGNED64 frontend_vm;
} DTASKMGR_WORKER;
typedef struct _WORKER_TRACE_NODE {
    COMMON_PROTOCOL_UNSIGNED64 node, parent;
    unsigned long relation, source, kind, state, process_id, task, flags, reserved, dos_psp, reserved2;
    COMMON_PROTOCOL_UNSIGNED64 entered_order, created_filetime;
    wchar_t image[260];
} WORKER_TRACE_NODE;
typedef struct common_dos_observation {
    COMMON_PROTOCOL_UNSIGNED64 event_filetime, occurrence, parent, direct;
    unsigned long event, psp, parent_psp, flags;
    wchar_t image[260];
} common_dos_observation;

typedef struct VDM_TEXT {
    COMMON_PROTOCOL_TEXT_LIMIT unsigned long size;
    COMMON_PROTOCOL_COUNTED wchar_t *data;
} VDM_TEXT;
typedef struct VDM_NATIVE {
    unsigned long console_mask;
    COMMON_PROTOCOL_SIGNED64 standard[3];
    VDM_TEXT fields[4];
} VDM_NATIVE;
typedef struct broker_vdm_startup {
    unsigned long present, x, y, x_size, y_size, x_chars, y_chars, fill, flags, show;
} broker_vdm_startup;
typedef struct VDM_BUFFER {
    unsigned long size;
    COMMON_PROTOCOL_COUNTED unsigned char *data;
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
    COMMON_PROTOCOL_SIGNED64 direct;
    broker_vdm_startup startup;
    VDM_BUFFER fields[8];
} VDM_GET_RESULT;
#endif
#undef COMMON_PROTOCOL_SIGNED64
#undef COMMON_PROTOCOL_UNSIGNED64
#undef COMMON_PROTOCOL_COUNTED
#undef COMMON_PROTOCOL_TEXT_LIMIT
#ifdef __midl
cpp_quote("#endif")
#else
enum { COMMON_PROTOCOL_DOS_OBSERVATION_ENTER=1, COMMON_PROTOCOL_DOS_OBSERVATION_EXIT, COMMON_PROTOCOL_DOS_OBSERVATION_GAP };
enum common_protocol_broker_vdm_payload_field {
    COMMON_PROTOCOL_BROKER_VDM_COMMAND, COMMON_PROTOCOL_BROKER_VDM_APPLICATION, COMMON_PROTOCOL_BROKER_VDM_PIF, COMMON_PROTOCOL_BROKER_VDM_DIRECTORY,
    COMMON_PROTOCOL_BROKER_VDM_ENVIRONMENT, COMMON_PROTOCOL_BROKER_VDM_DESKTOP, COMMON_PROTOCOL_BROKER_VDM_TITLE, COMMON_PROTOCOL_BROKER_VDM_RESERVED,
    COMMON_PROTOCOL_BROKER_VDM_PAYLOAD_FIELDS
};
#ifdef __cplusplus
extern "C"
#endif
void common_base_srv_release_get_command(VDM_GET_RESULT *);
#endif
