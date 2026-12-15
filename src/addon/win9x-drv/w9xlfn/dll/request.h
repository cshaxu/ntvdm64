/* Private, synchronous SYS/VxD/VDD wire contract. All integers little endian. */
#ifndef LFNCMP95_REQUEST_H
#define LFNCMP95_REQUEST_H
#include <stdint.h>
#define LFN_VERSION 2
#define LFN_PATH_CHARS 260
/* INT 21h 7303h, version zero. */
typedef struct {
    uint16_t size, version;
    uint32_t sectors_per_cluster, bytes_per_sector;
    uint32_t free_clusters, total_clusters, free_sectors, total_sectors;
    uint32_t free_units, total_units, reserved[2];
} LFN_SPACE;
#pragma pack(push, 1)
typedef struct lfn_request {
    uint16_t size, version, operation, mode, attributes, action;
    uint32_t pdb; /* Explicit real-mode PSP segment:0000, never a host pointer. */
    uint16_t chars, error, handle, taken;
    uint16_t path[LFN_PATH_CHARS]; /* chars excludes the required terminator. */
    uint16_t second_chars, reserved;
    uint16_t second_path[LFN_PATH_CHARS];
    uint32_t volume_flags, maximum_component, maximum_path;
    char filesystem[32]; /* ASCII filesystem type, not a guest filename. */
    /* Operations13/14: set/get DOS cwd; 15: short-name format; 16: SUBST mode/drive. */
    /* Operation12: action0 single file; nonzero expands wildcard with attributes. */
    /* Search action0: native FILETIME; action1: original DEM DOS date fields. */
    /* Attributes: mode2 size DWORD; modes3..8 date/time/hundredths WORDs. */
    union {
        uint32_t find_metadata[11]; /* WIN32_FIND_DATA prefix, no pointers. */
        LFN_SPACE space; /* Operation 17, same 44-byte result slot. */
    } result;
} LFN_REQUEST;
#pragma pack(pop)
#endif
