#include "compat/include/sb_pcm.h"
#undef NDEBUG
#include <assert.h>

static WAVEHDR compat_worker_test_headers[2];
static unsigned compat_worker_test_submits;

static MMRESULT WINAPI compat_worker_test_submit(HWAVEOUT device, LPWAVEHDR header, UINT size)
{
    assert(!device && size == sizeof *header);
    if (!compat_worker_test_submits++) return MMSYSERR_NOMEM;
    assert(header == &compat_worker_test_headers[compat_worker_test_submits % 2]);
    header->dwFlags = WHDR_INQUEUE;
    return MMSYSERR_NOERROR;
}

int main(void)
{
    sb_pcm_queue queue;
    WAVEHDR *headers = compat_worker_test_headers;
    SHORT data[2][3];
    BYTE samples[] = {0, 128, 255};
    ULONG written = 1;
    headers[0].lpData = (LPSTR)data[0];
    headers[1].lpData = (LPSTR)data[1];
    sb_pcm_reset(&queue, headers, 2);
    assert(sb_pcm_write(&queue, NULL, compat_worker_test_submit, samples, 3, 65535, &written) == MMSYSERR_NOMEM);
    assert(!written && !queue.pending && sb_pcm_ready(&queue, 0));
    assert(!sb_pcm_write(&queue, NULL, compat_worker_test_submit, samples, 3, 65535, &written));
    assert(written == 3 && data[0][0] == -32768 && !data[0][1] && data[0][2] == 32512);
    assert(sb_pcm_ready(&queue, 3) && !sb_pcm_ready(&queue, 3));
    assert(!sb_pcm_write(&queue, NULL, compat_worker_test_submit, samples, 1, 0, &written));
    assert(written == 1 && !data[1][0]);

    /* A later completion must not free the head or allow another submission. */
    headers[1].dwFlags = WHDR_DONE;
    sb_pcm_progress(&queue);
    assert(!sb_pcm_write(&queue, NULL, compat_worker_test_submit, samples, 2, 0, &written));
    assert(!written && compat_worker_test_submits == 3 && !sb_pcm_ready(&queue, 4));
    headers[0].dwFlags = WHDR_DONE;
    sb_pcm_progress(&queue);
    assert(!queue.pending && sb_pcm_ready(&queue, 0));
    assert(!sb_pcm_write(&queue, NULL, compat_worker_test_submit, samples, 2, 0, &written));
    assert(written == 2 && headers[0].dwBufferLength == 4);
    assert(!sb_pcm_ready(&queue, 1) && sb_pcm_ready(&queue, 2));
    sb_pcm_reset(&queue, headers, 2);
    assert(sb_pcm_ready(&queue, 0));
    return 0;
}
