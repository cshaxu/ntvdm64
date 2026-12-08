#include <stdio.h>
#include <string.h>
#include "lib/audio/pcm/stream.h"

/* The fixture supplies only the endpoint. Queueing and synchronization
 * execute the imported stream and its actual worker. */
struct audio_pcm_stream_platform {
    lib_i16 samples[6];
    lib_u32 frames;
    lib_bool attached;
};

static audio_pcm_stream_platform endpoint;
static lib_bool reject_attach;
static unsigned destroys;

lib_status audio_pcm_stream_platform_create(const lib_audio_pcm_stream_options *options,
    audio_pcm_stream_platform **platform)
{
    if (options->channel_count != 2) return LIB_STATUS_UNSUPPORTED;
    memset(&endpoint, 0, sizeof(endpoint));
    *platform = &endpoint;
    return LIB_STATUS_OK;
}

lib_status audio_pcm_stream_platform_worker_attach(audio_pcm_stream_platform *platform)
{
    if (reject_attach) return LIB_STATUS_IO_ERROR;
    platform->attached = LIB_TRUE;
    return LIB_STATUS_OK;
}

void audio_pcm_stream_platform_worker_detach(audio_pcm_stream_platform *platform)
{
    platform->attached = LIB_FALSE;
}

lib_status audio_pcm_stream_platform_enqueue(audio_pcm_stream_platform *platform,
    const lib_i16 *samples, lib_u32 count, lib_u32 *accepted)
{
    if (!platform->attached || count > 3 - platform->frames) return LIB_STATUS_IO_ERROR;
    memcpy(platform->samples + platform->frames * 2, samples, count * 2 * sizeof(*samples));
    platform->frames += count;
    *accepted = count;
    return LIB_STATUS_OK;
}

lib_status audio_pcm_stream_platform_wait_writable(audio_pcm_stream_platform *platform)
{
    return platform->attached ? LIB_STATUS_OK : LIB_STATUS_INVALID_STATE;
}

lib_status audio_pcm_stream_platform_wait_progress(audio_pcm_stream_platform *platform)
{
    return audio_pcm_stream_platform_wait_writable(platform);
}

lib_status audio_pcm_stream_platform_progress(audio_pcm_stream_platform *platform,
    lib_u64 *submitted, lib_u64 *consumed)
{
    *submitted = *consumed = platform->frames;
    return LIB_STATUS_OK;
}

lib_status audio_pcm_stream_platform_set_gain(audio_pcm_stream_platform *platform,
    const lib_u16 *gains, lib_u32 channels)
{
    (void)platform;
    (void)gains;
    (void)channels;
    return LIB_STATUS_UNSUPPORTED;
}

lib_status audio_pcm_stream_platform_cancel_wait(audio_pcm_stream_platform *platform)
{
    (void)platform;
    return LIB_STATUS_OK;
}

lib_status audio_pcm_stream_platform_clear(audio_pcm_stream_platform *platform)
{
    platform->frames = 0;
    return LIB_STATUS_OK;
}

lib_status audio_pcm_stream_platform_destroy(audio_pcm_stream_platform **platform)
{
    if ((*platform)->attached) return LIB_STATUS_INVALID_STATE;
    *platform = NULL;
    ++destroys;
    return LIB_STATUS_OK;
}

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "PCM stream check failed at line %d: %s\n", __LINE__, #condition); \
    return 1; \
} } while (0)

int main(void)
{
    lib_audio_pcm_stream *stream = NULL;
    const lib_i16 frames[] = {1, -4, 9, -2, 42, -73};
    lib_audio_pcm_stream_options options = {44100, 2};
    lib_audio_pcm_progress progress;
    lib_u32 accepted;

    reject_attach = LIB_TRUE;
    CHECK(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_IO_ERROR && !stream);
    CHECK(destroys == 1);
    reject_attach = LIB_FALSE;
    CHECK(lib_audio_pcm_stream_create(&options, &stream) == LIB_STATUS_OK);
    CHECK(lib_audio_pcm_stream_enqueue(stream, frames, 3, &accepted) == LIB_STATUS_OK && accepted == 3);
    CHECK(lib_audio_pcm_stream_flush(stream) == LIB_STATUS_OK);
    CHECK(lib_audio_pcm_stream_progress(stream, &progress) == LIB_STATUS_OK);
    CHECK(progress.epoch == 0 && progress.accepted_frames == 3 &&
        progress.submitted_frames == 3 && progress.consumed_frames == 3);
    CHECK(!memcmp(endpoint.samples, frames, sizeof(frames)));
    CHECK(lib_audio_pcm_stream_clear(stream) == LIB_STATUS_OK);
    CHECK(lib_audio_pcm_stream_progress(stream, &progress) == LIB_STATUS_OK);
    CHECK(progress.epoch == 1 && !progress.accepted_frames &&
        !progress.submitted_frames && !progress.consumed_frames);
    CHECK(lib_audio_pcm_stream_set_active(stream, LIB_FALSE) == LIB_STATUS_OK);
    CHECK(lib_audio_pcm_stream_enqueue(stream, frames, 1, &accepted) == LIB_STATUS_INVALID_STATE);
    CHECK(accepted == 0);
    CHECK(lib_audio_pcm_stream_destroy(&stream) == LIB_STATUS_OK && !stream);
    CHECK(destroys == 2 && !endpoint.attached);
    puts("PCM_STREAM_OWNER_PASS");
    return 0;
}
