#define MVDM_REDIRECTOR_WORKER_EXPORTS
#include "include/mvdm_redirector_async.h"

#include <stdlib.h>
#include <string.h>

#include "include/guest_location.h"
#include "include/host_context.h"
#include "include/mvdm_cpu_access.h"

typedef struct mvdm_redirector_async_state {
    compat_host_context *owner;
    uint32_t owner_epoch;
    mvdm_guest_location buffer;
    mvdm_guest_location bytes_transferred;
    mvdm_guest_location error_code;
    WORD length;
    int is_read;
} mvdm_redirector_async_state;

static int location_from_value(mvdm_guest_location *location, uint32_t value)
{
    return value != 0u && mvdm_guest_location_from_far_value(location, value);
}

int mvdm_redirector_async_prepare(void **state_out,
    DWORD *guest_buffer_out, DWORD *anr_out, BOOL *type2_out, DWORD *semaphore_out,
    WORD segment, WORD offset, int is_read, int type2, LPBYTE *buffer_out,
    WORD *length_out)
{
    mvdm_guest_location request_location;
    mvdm_guest_location_lease request_lease;
    mvdm_guest_location_lease buffer_lease;
    mvdm_redirector_async_state *state;
    uint8_t const *bytes;
    WORD length;
    uint32_t buffer_value, count_value, error_value;

    compat_host_context *owner;

    if (buffer_out != NULL) *buffer_out = NULL;
    if (length_out != NULL) *length_out = 0u;
    owner = compat_host_context_current();
    if (state_out == NULL || guest_buffer_out == NULL || anr_out == NULL ||
        type2_out == NULL || semaphore_out == NULL ||
        buffer_out == NULL || length_out == NULL ||
        !compat_host_context_valid(owner) ||
        owner->state != COMPAT_HOST_CONTEXT_ACTIVE ||
        !mvdm_guest_location_set_real_mode(&request_location, segment, offset) ||
        !mvdm_cpu_access_current()->acquire_location(&request_location,
            type2 ? 24u : 18u,
            GUEST_MEMORY_ACCESS_READ, &request_lease)) {
        return 0;
    }

    bytes = request_lease.bytes;
    /* The staging bytes immediately follow their owner for its full lifetime. */
    memcpy(&length, bytes + 4u, sizeof(length));
    state = malloc(sizeof(*state) + length);
    if (state == NULL) {
        (void)mvdm_cpu_access_current()->release_location(&request_lease, 0);
        return 0;
    }
    state->owner = owner;
    state->owner_epoch = owner->epoch;
    state->length = length;
    memcpy(&buffer_value, bytes + 6u, sizeof(buffer_value));
    state->is_read = is_read;
    memcpy(&count_value, bytes, sizeof(count_value));
    *guest_buffer_out = buffer_value;
    memcpy(&error_value, bytes + 10u, sizeof(error_value));
    memcpy(anr_out, bytes + 14u, sizeof(*anr_out));
    *type2_out = type2;
    if (type2) memcpy(semaphore_out, bytes + 20u, sizeof(*semaphore_out));
    else *semaphore_out = 0;
    if (!mvdm_cpu_access_current()->release_location(&request_lease, 0) ||
        (state->length != 0u &&
            !location_from_value(&state->buffer, buffer_value)) ||
        !location_from_value(&state->bytes_transferred, count_value) ||
        !location_from_value(&state->error_code, error_value)) goto failed;
    if (length && !is_read) {
        if (!mvdm_cpu_access_current()->acquire_location(&state->buffer, length,
            GUEST_MEMORY_ACCESS_READ, &buffer_lease)) goto failed;
        memcpy((uint8_t *)(state + 1), buffer_lease.bytes, length);
        if (!mvdm_cpu_access_current()->release_location(&buffer_lease, 0)) goto failed;
    }
    *state_out = state;
    *buffer_out = length ? (uint8_t *)(state + 1) : NULL;
    *length_out = length;
    return 1;
failed:
    free(state);
    return 0;
}

int mvdm_redirector_async_complete(void *opaque_state,
    DWORD byte_count, DWORD error_code)
{
    mvdm_redirector_async_state *state;
    mvdm_guest_location_lease lease;
    uint8_t words[2];

    if (opaque_state == NULL) {
        return 0;
    }
    state = (mvdm_redirector_async_state *)opaque_state;
    if (compat_host_context_current() != state->owner ||
        !compat_host_context_valid(state->owner) ||
        state->owner->state != COMPAT_HOST_CONTEXT_ACTIVE ||
        state->owner->epoch != state->owner_epoch) {
        return 0;
    }
    /* Original ReadFile had already written the guest payload when completion
     * published error/count. Staging must preserve that order: a failed payload
     * commit must not make the request appear completed. This is not an atomic
     * multi-destination transaction; retain original error-before-count order. */
    if (state->is_read && byte_count != 0u) {
        if (byte_count > state->length || !mvdm_cpu_access_current()->acquire_location(
            &state->buffer, byte_count, GUEST_MEMORY_ACCESS_WRITE, &lease)) goto failed;
        memcpy(lease.bytes, (uint8_t *)(state + 1), byte_count);
        if (!mvdm_cpu_access_current()->release_location(&lease, 1)) goto failed;
    }
    words[0] = (uint8_t)error_code;
    words[1] = (uint8_t)(error_code >> 8);
    if (!mvdm_cpu_access_current()->copy_to_guest(&state->error_code, words, 2u))
        goto failed;
    words[0] = (uint8_t)byte_count;
    words[1] = (uint8_t)(byte_count >> 8);
    if (!mvdm_cpu_access_current()->copy_to_guest(&state->bytes_transferred, words, 2u))
        goto failed;
    return 1;

failed:
    return 0;
}

void mvdm_redirector_async_release(void **opaque_state)
{
    if (!opaque_state) return;
    free(*opaque_state);
    *opaque_state = NULL;
}
