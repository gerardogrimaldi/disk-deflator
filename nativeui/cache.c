#define UNICODE
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <io.h>
#include <wchar.h>

static FILE *snapshot;
static wchar_t destination[MAX_PATH], staging[MAX_PATH];
static const uint32_t format = 0x32494444; /* DDI2 */

uint32_t dd_cache_end(uint32_t commit) {
    if (!snapshot) return 0;
    int ok = fclose(snapshot) == 0;
    snapshot = NULL;
    if (!staging[0]) return ok;
    if (commit && ok)
        ok = MoveFileExW(staging, destination, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    DeleteFileW(staging);
    staging[0] = 0;
    return ok;
}

uint32_t dd_cache_open(const char *root, size_t length, uint32_t writing) {
    dd_cache_end(0);
    wchar_t directory[MAX_PATH], path[MAX_PATH], volume[MAX_PATH];
    if (!length || length >= MAX_PATH || memchr(root, 0, length)) return 0;
    int units = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, root, (int)length, path, MAX_PATH-1);
    if (!units) return 0;
    path[units] = 0;

    DWORD serial = 0;
    if (!GetVolumePathNameW(path, volume, MAX_PATH) ||
        !GetVolumeInformationW(volume, NULL, 0, &serial, NULL, NULL, NULL, 0)) return 0;

    DWORD n = GetEnvironmentVariableW(L"LOCALAPPDATA", directory, MAX_PATH);
    if (!n || n >= MAX_PATH-48) return 0;
    wcscat_s(directory, MAX_PATH, L"\\Disk Deflator");
    if (!CreateDirectoryW(directory, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return 0;

    uint64_t key = 14695981039346656037ULL;
    for (size_t i = 0; i < length; ++i) key = (key ^ (unsigned char)root[i]) * 1099511628211ULL;
    swprintf_s(destination, MAX_PATH, L"%ls\\%08lx-%016llx.index", directory, serial, (unsigned long long)key);
    if (writing) {
        if (!GetTempFileNameW(directory, L"ddi", 0, staging)) { staging[0] = 0; return 0; }
        snapshot = _wfopen(staging, L"wb");
        uint32_t header[] = {format, (uint32_t)length};
        if (snapshot && fwrite(header, sizeof header, 1, snapshot) == 1 &&
            fwrite(root, 1, length, snapshot) == length) return 1;
        if (!snapshot) { DeleteFileW(staging); staging[0] = 0; }
    } else {
        snapshot = _wfopen(destination, L"rb");
        uint32_t header[2];
        char saved[MAX_PATH];
        if (snapshot && fread(header, sizeof header, 1, snapshot) == 1 &&
            header[0] == format && header[1] == length &&
            fread(saved, 1, length, snapshot) == length && !memcmp(saved, root, length)) return 1;
    }
    dd_cache_end(0);
    return 0;
}

uint32_t dd_cache_put(const char *name, size_t length, const uint64_t *fields, size_t count) {
    if (!snapshot || count != 6 || length > 1020) return 0;
    uint32_t size = (uint32_t)length;
    return fwrite(&size, sizeof size, 1, snapshot) == 1 &&
        fwrite(fields, sizeof *fields, count, snapshot) == count &&
        fwrite(name, 1, length, snapshot) == length;
}

uint32_t dd_cache_finish(void) {
    uint32_t end = UINT32_MAX;
    if (!snapshot || fwrite(&end, sizeof end, 1, snapshot) != 1 ||
        fflush(snapshot) || !FlushFileBuffers((HANDLE)_get_osfhandle(_fileno(snapshot)))) {
        dd_cache_end(0);
        return 0;
    }
    return dd_cache_end(1);
}

// Zero is the end record, one through cap encode the name length plus one.
uint64_t dd_cache_get(char *name, size_t cap, uint64_t *fields, size_t count) {
    uint32_t size;
    if (!snapshot || count != 6 || fread(&size, sizeof size, 1, snapshot) != 1) return cap+1;
    if (size == UINT32_MAX) return fgetc(snapshot) == EOF && !ferror(snapshot) ? 0 : cap+1;
    if (size >= cap || fread(fields, sizeof *fields, count, snapshot) != count ||
        fread(name, 1, size, snapshot) != size) return cap+1;
    return size+1;
}
