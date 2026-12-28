// Windows verified file access, SHA-256 (BCrypt), and atomic create-only append.
// Supports any fixed local drive (A:-Z:). Scope, policy and history stay in BLOOD.
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0a00
#include <windows.h>
#include <bcrypt.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    HANDLE dirs[512];
    int count;
    BY_HANDLE_FILE_INFORMATION stamp;
} MrwDirectory;

static int32_t access_path(const uint8_t *path, size_t n, uint8_t *bytes, size_t room,
                           uint8_t *hex, size_t width, uint64_t *meta, size_t fields, HANDLE *notice, MrwDirectory *pin) {
    if (!n || n > 32760 || memchr(path, 0, n) || width != 64 || (fields != 2 && fields != 5)) return -1;
    WCHAR w[32768];
    HANDLE held[512];
    int len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)path, (int)n, w, 32760);
    if (len < 4 || w[1] != ':' || (w[2] != '/' && w[2] != '\\') ||
        !((w[0] >= 'A' && w[0] <= 'Z') || (w[0] >= 'a' && w[0] <= 'z'))) return -1;
    w[2] = '\\';
    w[len] = 0;
    WCHAR root[] = { w[0], ':', '\\', 0 };
    if (GetDriveTypeW(root) != DRIVE_FIXED) return -1;
    int used = 0, start = 3, result = -1;
    BCRYPT_HASH_HANDLE h = NULL;
    for (int i = 3; i <= len; i++) {
        if (i < len && w[i] != '/' && w[i] != '\\') {
            if (w[i] < 32 || w[i] == ':' || w[i] == '?' || w[i] == '*') goto done;
            continue;
        }
        if (i == start || used == 512 || w[i - 1] == '.' || w[i - 1] == ' ') goto done;
        w[i] = 0;
        BOOL dir = i < len || pin != NULL;
        if (!dir && notice) {
            if (!used) goto done;
            w[start - 1] = 0;
            *notice = FindFirstChangeNotificationW(w, FALSE, FILE_NOTIFY_CHANGE_FILE_NAME |
                FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_SECURITY |
                FILE_NOTIFY_CHANGE_ATTRIBUTES);
            if (*notice != INVALID_HANDLE_VALUE) result = 0;
            goto done;
        }
        HANDLE f = CreateFileW(w, dir ? FILE_READ_ATTRIBUTES : GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
            FILE_FLAG_OPEN_REPARSE_POINT | (dir ? FILE_FLAG_BACKUP_SEMANTICS : FILE_FLAG_SEQUENTIAL_SCAN), NULL);
        if (f == INVALID_HANDLE_VALUE) goto done;
        held[used++] = f;
        BY_HANDLE_FILE_INFORMATION info;
        if (GetFileType(f) != FILE_TYPE_DISK || !GetFileInformationByHandle(f, &info) ||
            (info.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_OFFLINE)) ||
            !!(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != dir) goto done;
        if (pin && i == len) {
            pin->count = used;
            pin->stamp = info;
            memcpy(pin->dirs, held, sizeof(HANDLE) * used);
            return 0;
        }
        if (dir) { w[i] = '\\'; start = i + 1; continue; }
        uint64_t length = ((uint64_t)info.nFileSizeHigh << 32) | info.nFileSizeLow;
        if (info.nNumberOfLinks != 1 || length > meta[0] || (room && length > room)) goto done;
        if (fields == 5) {
            meta[2] = info.dwVolumeSerialNumber;
            meta[3] = ((uint64_t)info.nFileIndexHigh << 32) | info.nFileIndexLow;
            if (meta[4] == 0) { meta[0] = length; result = 0; goto done; }
        }
        if (BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &h, NULL, 0, NULL, 0, 0) < 0) goto done;
        BYTE chunk[32768], digest[32];
        uint64_t total = 0;
        uint64_t lines = 0;
        while (total < length) {
            DWORD take = (DWORD)min(length - total, sizeof chunk), got = 0;
            if (!ReadFile(f, chunk, take, &got, NULL) || !got ||
                BCryptHashData(h, chunk, got, 0) < 0) goto done;
            if (room) memcpy(bytes + total, chunk, got);
            for (DWORD j = 0; j < got; j++) if (chunk[j] == '\n') lines++;
            total += got;
            if (total == length && chunk[got - 1] != '\n') lines++;
        }
        if (BCryptFinishHash(h, digest, sizeof digest, 0) < 0) goto done;
        const char *table = "0123456789abcdef";
        for (int j = 0; j < 32; j++) { hex[2 * j] = table[digest[j] >> 4]; hex[2 * j + 1] = table[digest[j] & 15]; }
        meta[0] = total; meta[1] = lines; result = 0;
    }
done:
    if (h) BCryptDestroyHash(h);
    while (used) CloseHandle(held[--used]);
    return result;
}

uint64_t mrw_cwd(uint8_t *out, size_t cap) {
    WCHAR w[32768];
    DWORD n = GetCurrentDirectoryW(32767, w);
    if (!n || n >= 32767) return 0;
    int got = WideCharToMultiByte(CP_UTF8, 0, w, (int)n, (char *)out, (int)cap, NULL, NULL);
    return got > 0 ? (uint64_t)got : 0;
}

int32_t mrw_verified_read(const uint8_t *path, size_t n, uint8_t *bytes, size_t room,
                          uint8_t *hex, size_t width, uint64_t *meta, size_t fields) {
    return access_path(path, n, bytes, room, hex, width, meta, fields, NULL, NULL);
}
uint64_t mrw_subscribe(const uint8_t *path, size_t n) {
    HANDLE signal = NULL;
    if (access_path(path, n, NULL, 0, NULL, 64, NULL, 2, &signal, NULL) != 0) return 0;
    return (uint64_t)(uintptr_t)signal;
}
int32_t mrw_changed(uint64_t token) {
    HANDLE signal = (HANDLE)(uintptr_t)token;
    DWORD event = WaitForSingleObject(signal, 0);
    if (event == WAIT_TIMEOUT) return 0;
    if (event != WAIT_OBJECT_0 || !FindNextChangeNotification(signal)) return -1;
    return 1;
}
void mrw_unsubscribe(uint64_t token) {
    FindCloseChangeNotification((HANDLE)(uintptr_t)token);
}

uint64_t mrw_pin_directory(const uint8_t *path, size_t n, uint64_t *identity, size_t fields) {
    if (fields != 2) return 0;
    MrwDirectory *p = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*p));
    if (!p) return 0;
    if (access_path(path, n, NULL, 0, NULL, 64, NULL, 2, NULL, p) != 0) {
        HeapFree(GetProcessHeap(), 0, p);
        return 0;
    }
    identity[0] = p->stamp.dwVolumeSerialNumber;
    identity[1] = ((uint64_t)p->stamp.nFileIndexHigh << 32) | p->stamp.nFileIndexLow;
    return (uint64_t)(uintptr_t)p;
}
int32_t mrw_release_directory(uint64_t token) {
    MrwDirectory *p = (MrwDirectory *)(uintptr_t)token;
    BY_HANDLE_FILE_INFORMATION after;
    int ok = GetFileInformationByHandle(p->dirs[p->count - 1], &after) &&
        CompareFileTime(&p->stamp.ftLastWriteTime, &after.ftLastWriteTime) == 0;
    while (p->count) CloseHandle(p->dirs[--p->count]);
    HeapFree(GetProcessHeap(), 0, p);
    return ok;
}

uint64_t mrw_clock_ms(void) {
    FILETIME t;
    GetSystemTimeAsFileTime(&t);
    return ((((uint64_t)t.dwHighDateTime << 32) | t.dwLowDateTime) - 116444736000000000ULL) / 10000;
}

static int marrow_state_name(uint64_t pin, WCHAR *path, size_t room) {
    MrwDirectory *p = (MrwDirectory *)(uintptr_t)pin;
    if (!p || !p->count) return 0;
    DWORD n = GetFinalPathNameByHandleW(p->dirs[p->count - 1], path, (DWORD)room, FILE_NAME_NORMALIZED);
    if (n <= 7 || n >= room - 128) return 0;
    if (wcsncmp(path, L"\\\\?\\", 4) != 0 || path[5] != L':' || path[6] != L'\\') return 0;
    WCHAR d = path[4];
    if (!((d >= L'A' && d <= L'Z') || (d >= L'a' && d <= L'z'))) return 0;
    WCHAR root[] = { d, L':', L'\\', 0 };
    if (GetDriveTypeW(root) != DRIVE_FIXED) return 0;
    return (int)n;
}

uint64_t mrw_own(uint64_t pin) {
    WCHAR path[32768];
    int n = marrow_state_name(pin, path, 32768);
    if (!n) return 0;
    wcscpy(path + n, L"\\writer.lock");
    HANDLE h = CreateFileW(path, GENERIC_READ, 0, NULL, OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (h == INVALID_HANDLE_VALUE) return 0;
    BY_HANDLE_FILE_INFORMATION info;
    if (!GetFileInformationByHandle(h, &info) || info.nNumberOfLinks != 1 ||
        info.nFileSizeHigh || info.nFileSizeLow || (info.dwFileAttributes &
        (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_OFFLINE))) {
        CloseHandle(h); return 0;
    }
    return (uint64_t)(uintptr_t)h;
}
void mrw_yield_owner(uint64_t owner) { CloseHandle((HANDLE)(uintptr_t)owner); }

int32_t mrw_sum(const uint8_t *bytes, size_t len, uint8_t *hex, size_t width) {
    if (width != 64 || len > UINT32_MAX) return 0;
    uint8_t digest[32];
    if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, NULL, 0, (PUCHAR)bytes, (ULONG)len, digest, 32) < 0) return 0;
    for (int i = 0; i < 64; i++) hex[i] = "0123456789abcdef"[(digest[i / 2] >> ((i % 2) ? 0 : 4)) & 15];
    return 1;
}

int32_t mrw_append(uint64_t pin, uint64_t owner, uint64_t sequence,
        const uint8_t *raw, size_t count, const uint8_t *hex, size_t width,
        uint64_t cap, uint64_t reserve, int32_t stage_only) {
    WCHAR path[32768], final[32768];
    int n = marrow_state_name(pin, path, 32768);
    uint8_t check[64];
    if (!n || !owner || !count || count > UINT32_MAX || width != 64 ||
        !mrw_sum(raw, count, check, 64) || memcmp(check, hex, 64)) return -1;
    WCHAR drive_root[] = { path[4], L':', L'\\', 0 };
    DWORD sectors, bytes, unused, total;
    ULARGE_INTEGER available;
    if (!GetDiskFreeSpaceW(drive_root, &sectors, &bytes, &unused, &total) ||
        !GetDiskFreeSpaceExW(drive_root, &available, NULL, NULL)) return -2;
    uint64_t block = (uint64_t)sectors * bytes;
    if (!block || block > cap) return -2;
    uint64_t need = ((count + block - 1) / block + 2) * block;
    if (available.QuadPart < reserve || available.QuadPart - reserve < need || need > cap) return -2;
    wcscpy(path + n, L"\\*");
    WIN32_FIND_DATAW info;
    HANDLE entries = FindFirstFileW(path, &info);
    if (entries == INVALID_HANDLE_VALUE) return -2;
    uint64_t left = cap - need;
    do {
        if (!wcscmp(info.cFileName, L".") || !wcscmp(info.cFileName, L"..")) continue;
        uint64_t amount = ((uint64_t)info.nFileSizeHigh << 32) | info.nFileSizeLow;
        if ((info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) ||
           amount > left || (amount + block - 1) / block > left / block) { FindClose(entries); return -2; }
        left -= (amount + block - 1) / block * block;
    } while (FindNextFileW(entries, &info));
    DWORD last = GetLastError();
    FindClose(entries);
    if (last != ERROR_NO_MORE_FILES) return -2;
    swprintf(path + n, 126, L"\\pending-%llu-%lu-%llu.part",
        (unsigned long long)sequence, GetCurrentProcessId(), (unsigned long long)GetTickCount64());
    HANDLE f = CreateFileW(path, GENERIC_WRITE | DELETE, 0, NULL, CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_WRITE_THROUGH, NULL);
    if (f == INVALID_HANDLE_VALUE) return -3;
    DWORD done;
    int result = -4;
    if (WriteFile(f, raw, (DWORD)count, &done, NULL) && done == count && FlushFileBuffers(f)) {
        if (stage_only) { CloseHandle(f); return 2; }
        memcpy(final, path, n * sizeof(WCHAR));
        int k = n + swprintf(final + n, 30, L"\\%llu-", (unsigned long long)sequence);
        for (int j = 0; j < 64; j++) final[k++] = check[j];
        wcscpy(final + k, L".marrow");
        DWORD sz = (DWORD)(wcslen(final) * sizeof(WCHAR));
        FILE_RENAME_INFO *to = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*to) + sz);
        if (to) {
            to->FileNameLength = sz;
            memcpy(to->FileName, final, sz);
            if (SetFileInformationByHandle(f, FileRenameInfo, to, sizeof(*to) + sz)) result = 1;
            HeapFree(GetProcessHeap(), 0, to);
        }
    }
    CloseHandle(f);
    return result;
}
