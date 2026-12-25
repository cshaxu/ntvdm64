/* Test-only extraction of the actual DEM owner and its packed output type. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#define DOS_VOLUME_NAME_SIZE 11
#define NT_VOLUME_NAME_SIZE 255
#define FILESYS_NAME_SIZE 8
#include "dem-media-type.inc"
#define STOREDWORD(target, value) ((target) = (value))
static const char *mvdm_host_dem_test_label, *mvdm_host_dem_test_filesystem;
static int mvdm_host_dem_test_fail_query, mvdm_host_dem_test_calls, mvdm_host_dem_test_bad;
static BOOL mvdm_host_dem_test_query_volume(const char *root, char *outLabel, DWORD labelSize,
    DWORD *serial, DWORD *maxComponent, DWORD *flags, char *outFs, DWORD fsSize)
{
    ++mvdm_host_dem_test_calls;
    if (strcmp(root, "O:\\") || maxComponent || flags ||
        labelSize != NT_VOLUME_NAME_SIZE || fsSize != MAX_PATH) mvdm_host_dem_test_bad = 1;
    if (mvdm_host_dem_test_fail_query) { SetLastError(ERROR_NOT_READY); return FALSE; }
    strcpy(outLabel, mvdm_host_dem_test_label);
    strcpy(outFs, mvdm_host_dem_test_filesystem);
    *serial = 0x12345678;
    return TRUE;
}
#define GetVolumeInformationOem mvdm_host_dem_test_query_volume
#include "dem-media-body.inc"
#define MVDM_HOST_DEM_TEST_CHECK(x) do { if (!(x)) { printf("S37_MEDIA_FAIL line=%d\n", __LINE__); return 1; } } while (0)
int main(void)
{
    struct { DWORD before; VOLINFO info; DWORD after; } guarded, saved;
    const char *labels[] = { "ABCDEFGHIJK", "A", "", "LONGERTHAN11CHARS" };
    const char *types[] = { "NTFS", "FAT", "", "12345678" };
    unsigned int row, i;
    MVDM_HOST_DEM_TEST_CHECK(sizeof(VOLINFO) == 25);
    for (row = 0; row < 4; ++row) {
        memset(&guarded, 0xA5, sizeof(guarded));
        mvdm_host_dem_test_label = labels[row]; mvdm_host_dem_test_filesystem = types[row]; mvdm_host_dem_test_calls = mvdm_host_dem_test_bad = 0;
        MVDM_HOST_DEM_TEST_CHECK(GetMediaId(14, &guarded.info) && mvdm_host_dem_test_calls == 1 && !mvdm_host_dem_test_bad);
        MVDM_HOST_DEM_TEST_CHECK(guarded.before == 0xA5A5A5A5 && guarded.after == 0xA5A5A5A5);
        MVDM_HOST_DEM_TEST_CHECK(guarded.info.usInfoLevel == 0xA5A5);
        MVDM_HOST_DEM_TEST_CHECK(guarded.info.ulSerialNumber == 0x12345678);
        for (i = 0; i < 11; ++i)
            MVDM_HOST_DEM_TEST_CHECK(guarded.info.VolumeID[i] == (i < strlen(mvdm_host_dem_test_label) ? mvdm_host_dem_test_label[i] : ' '));
        for (i = 0; i < 8; ++i)
            MVDM_HOST_DEM_TEST_CHECK(guarded.info.FileSystemType[i] == (i < strlen(mvdm_host_dem_test_filesystem) ? mvdm_host_dem_test_filesystem[i] : ' '));
    }
    memset(&guarded, 0xA5, sizeof(guarded)); saved = guarded;
    mvdm_host_dem_test_calls = mvdm_host_dem_test_bad = 0; mvdm_host_dem_test_fail_query = 1;
    MVDM_HOST_DEM_TEST_CHECK(!GetMediaId(14, &guarded.info) && mvdm_host_dem_test_calls == 1 && !mvdm_host_dem_test_bad);
    MVDM_HOST_DEM_TEST_CHECK(GetLastError() == ERROR_NOT_READY && !memcmp(&guarded, &saved, sizeof(guarded)));
    puts("S37_DEM_MEDIA_PADDING_LABEL_CANARY_FAILURE_OK");
    return 0;
}
