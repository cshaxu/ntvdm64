#include "include/physical_mapping_host.h"

#include <stdlib.h>

#include "include/host_context.h"

typedef struct physical_mapping_record {
    uintptr_t normal_base;
    uint32_t page_count;
    uint32_t remapped_count;
    uint32_t *pages;
} physical_mapping_record;

typedef struct physical_alias_record {
    compat_host_context *owner;
    uint32_t destination_base;
    uint32_t source_base;
    uint32_t byte_count;
    struct physical_alias_record *next;
} physical_alias_record;

static physical_alias_record *aliases;

static physical_mapping_record *owner_mapping(compat_host_context *owner)
{
    return owner ? owner->physical_mapping : NULL;
}

static void remove_alias(physical_alias_record **cursor)
{
    physical_alias_record *target = *cursor;
    *cursor = target->next;
    free(target);
}

static int page_span(uint32_t page, uint32_t count, uint32_t *base_out,
    uint32_t *size_out)
{
    uint32_t base;
    uint32_t size;
    if (page > UINT32_MAX / UINT32_C(4096) || count == 0u ||
        count > UINT32_MAX / UINT32_C(4096)) return 0;
    base = page * UINT32_C(4096);
    size = count * UINT32_C(4096);
    if (base > UINT32_MAX - size) return 0;
    if (base_out != NULL) *base_out = base;
    if (size_out != NULL) *size_out = size;
    return 1;
}

static void release_owner(void *context)
{
    compat_host_context *owner = (compat_host_context *)context;
    physical_mapping_record *record = owner->physical_mapping;
    owner->physical_mapping = NULL;
    if (record != NULL) {
        free(record->pages);
        free(record);
    }
    {
        physical_alias_record **cursor = &aliases;
        while (*cursor != NULL) {
            physical_alias_record *alias = *cursor;
            if (alias->owner == owner) {
                remove_alias(cursor);
            } else {
                cursor = &alias->next;
            }
        }
    }
}

/* The original void setter cannot report allocation failure. Allocate all
 * translation slots before InitIntelMemory publishes success. This is the
 * bounded substitute for the unavailable PhysicalPageREC implementation,
 * not an extra protocol imposed on VdmAddVirtualMemory callers. */
int mvdm_softpc_physical_mapping_initialize(void *normal_base, uint32_t size)
{
    compat_host_context *owner = compat_host_context_current();
    physical_mapping_record *record;
    if (!compat_host_context_valid(owner) || normal_base == NULL ||
        size == 0 || (size & 4095u) != 0 || owner_mapping(owner) != NULL)
        return 0;
    record = (physical_mapping_record *)calloc(1, sizeof(*record));
    if (record == NULL) return 0;
    record->pages = (uint32_t *)calloc(size >> 12, sizeof(*record->pages));
    if (record->pages == NULL) { free(record); return 0; }
    record->normal_base = (uintptr_t)normal_base;
    record->page_count = size >> 12;
    if (!compat_host_context_register(owner, release_owner, owner)) {
        free(record->pages);
        free(record);
        return 0;
    }
    owner->physical_mapping = record;

    return 1;
}

void mvdm_softpc_physical_mapping_release(void)
{
    compat_host_context *owner = compat_host_context_current();
    if (owner != NULL) release_owner(owner);
}

int32_t VdmMapDosMemory(uint32_t dos_intel_page, uint32_t vdm_intel_page,
    uint32_t page_count)
{
    compat_host_context *owner = compat_host_context_current();
    physical_alias_record *record;
    uint32_t destination_base;
    uint32_t source_base;
    uint32_t byte_count;
    int teardown_registered = 0;


    if (!compat_host_context_valid(owner) ||
        !page_span(dos_intel_page, page_count, &destination_base, &byte_count) ||
        !page_span(vdm_intel_page, page_count, &source_base, NULL))
        return (int32_t)0xc000000du; /* STATUS_INVALID_PARAMETER */
    for (record = aliases; record != NULL; record = record->next) {
        if (record->owner != owner) continue;
        if (record->destination_base == destination_base && record->byte_count == byte_count) {
            record->source_base = source_base;
            return 0;
        }
        teardown_registered = 1;
    }
    teardown_registered = teardown_registered || owner->physical_mapping != NULL;
    record = (physical_alias_record *)calloc(1u, sizeof(*record));
    if (record == NULL) return (int32_t)0xc0000017u; /* STATUS_NO_MEMORY */
    record->owner = owner;
    record->destination_base = destination_base;
    record->source_base = source_base;
    record->byte_count = byte_count;
    record->next = aliases;
    aliases = record;
    if (!teardown_registered &&
        !compat_host_context_register(owner, release_owner, owner)) {
        remove_alias(&aliases);
        return (int32_t)0xc0000001u; /* STATUS_UNSUCCESSFUL */
    }

    return 0;
}

int32_t VdmUnmapDosMemory(uint32_t dos_intel_page, uint32_t page_count)
{
    compat_host_context *owner = compat_host_context_current();
    physical_alias_record **cursor;
    uint32_t destination_base;
    uint32_t byte_count;

    if (!compat_host_context_valid(owner) ||
        !page_span(dos_intel_page, page_count, &destination_base, &byte_count))
        return (int32_t)0xc000000du; /* STATUS_INVALID_PARAMETER */
    for (cursor = &aliases; *cursor != NULL; cursor = &(*cursor)->next) {
        physical_alias_record *record = *cursor;
        if (record->owner == owner && record->destination_base == destination_base &&
            record->byte_count == byte_count) {
            remove_alias(cursor);

            return 0;
        }
    }

    return (int32_t)0xc0000225u; /* STATUS_NOT_FOUND */
}

static int translate_for_owner(compat_host_context *owner, uint32_t intel_address,
    uint32_t *translated_address_out)
{
    physical_alias_record *record;

    if (translated_address_out != NULL) *translated_address_out = intel_address;
    /* ADAPTER-WOW-083: no alias can match an empty list. Preserve the
     * negative output without a per-access session fence; active alias
     * lookup still uses every original owner/session/range check below. */
    if (aliases == NULL || translated_address_out == NULL)
        return 0;
    if (!compat_host_context_valid(owner))
        return 0;
    for (record = aliases; record != NULL; record = record->next) {
        uint32_t offset;
        if (record->owner != owner || intel_address < record->destination_base)
            continue;
        offset = intel_address - record->destination_base;
        if (offset >= record->byte_count) continue;
        *translated_address_out = record->source_base + offset;

        return 1;
    }
    return 0;
}

static int resolve_for_owner(compat_host_context *owner, uint32_t intel_address,
    uint8_t **host_byte_out)
{
    physical_mapping_record *record = owner_mapping(owner);
    uint32_t host;
    if (host_byte_out != NULL) *host_byte_out = NULL;
    if (record == NULL || host_byte_out == NULL || record->remapped_count == 0 ||
        (intel_address >> 12) >= record->page_count) return 0;
    host = record->pages[intel_address >> 12];
    if (host == 0) return 0;
    *host_byte_out = (uint8_t *)((uintptr_t)host + (intel_address & 4095u));

    return 1;
}

int mvdm_softpc_physical_mapping_translate(uint32_t intel_address,
    uint32_t *translated_address_out)
{
    if (translated_address_out != NULL) *translated_address_out = intel_address;
    if (aliases == NULL || translated_address_out == NULL) return 0;
    return translate_for_owner(compat_host_context_current(), intel_address,
        translated_address_out);
}

int mvdm_softpc_physical_mapping_resolve(uint32_t intel_address,
    uint8_t **host_byte_out)
{
    return resolve_for_owner(compat_host_context_current(), intel_address,
        host_byte_out);
}

int mvdm_softpc_physical_mapping_query(uint32_t intel_address,
    uint32_t *translated_address_out, uint8_t **host_byte_out)
{
    compat_host_context *owner = compat_host_context_current();
    uint32_t translated;
    translate_for_owner(owner, intel_address, &translated);
    if (translated_address_out != NULL) *translated_address_out = translated;
    return resolve_for_owner(owner, translated, host_byte_out);
}

int mvdm_softpc_physical_mapping_span_is_aliased(uint32_t intel_address,
    uint32_t byte_count)
{
    compat_host_context *owner = compat_host_context_current();
    physical_alias_record *record;
    uint32_t end;

    if (!compat_host_context_valid(owner) || byte_count == 0u ||
        byte_count > UINT32_MAX - intel_address) return 0;
    end = intel_address + byte_count;
    for (record = aliases; record != NULL; record = record->next) {
        uint32_t alias_end;

        if (record->owner != owner ||
            record->byte_count > UINT32_MAX - record->destination_base)
            continue;
        alias_end = record->destination_base + record->byte_count;
        if (intel_address < alias_end && record->destination_base < end)
            return 1;
    }
    return 0;
}

/* Original nt_mem passes a DWORD-aligned host start and a page-rounded span.
 * Removal supplies the ordinary backing address, not a magic zero identity.
 * All slots already exist: this operation cannot fail from heap exhaustion. */
void VdmSetPhysRecStructs(uint32_t host_address, uint32_t intel_address,
    uint32_t byte_count)
{
    physical_mapping_record *record = owner_mapping(compat_host_context_current());
    uint32_t first = intel_address >> 12, count = byte_count >> 12, i;
    int normal;
    uint32_t remapped;

    if (record == NULL || host_address == 0 || (intel_address & 4095u) ||
        (byte_count & 4095u) || count == 0 || first >= record->page_count ||
        count > record->page_count - first ||
        byte_count - 1u > UINT32_MAX - host_address) return;
    normal = (uintptr_t)host_address == record->normal_base + intel_address;
    remapped = record->remapped_count;
    for (i = 0; i < count; ++i) {
        uint32_t replacement = normal ? 0 : host_address + (i << 12);
        remapped -= record->pages[first + i] != 0;
        remapped += replacement != 0;
        record->pages[first + i] = replacement;
    }
    record->remapped_count = remapped;
}
