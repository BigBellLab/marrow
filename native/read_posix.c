// POSIX (macOS & Linux) verified file access, OS SHA-256, and atomic append-only storage for Marrow.
// Uses openat(O_NOFOLLOW) step-by-step to prevent symlink traversal, flock for single-writer locks,
// statvfs for bounded storage, and audited system SHA-256 (CommonCrypto on macOS, OpenSSL EVP on Linux).
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE
#define _DARWIN_C_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#ifdef __APPLE__
#include <CommonCrypto/CommonDigest.h>
#include <sys/event.h>
#else
#include <openssl/evp.h>
#ifdef __linux__
#include <sys/inotify.h>
#endif
#endif

typedef struct {
    int fd;
    char path[PATH_MAX];
    struct stat stamp;
} MrwPosixDir;

static void hex_encode(const uint8_t digest[32], uint8_t hex[64]) {
    const char *tbl = "0123456789abcdef";
    for (int i = 0; i < 32; i++) {
        hex[2 * i] = (uint8_t)tbl[digest[i] >> 4];
        hex[2 * i + 1] = (uint8_t)tbl[digest[i] & 15];
    }
}

int32_t mrw_sum(const uint8_t *bytes, size_t len, uint8_t *hex, size_t width) {
    if (width != 64) return 0;
    uint8_t digest[32];
#ifdef __APPLE__
    CC_SHA256_CTX ctx;
    CC_SHA256_Init(&ctx);
    size_t off = 0;
    while (off < len) {
        CC_LONG chunk = (len - off > 0x40000000u) ? 0x40000000u : (CC_LONG)(len - off);
        CC_SHA256_Update(&ctx, bytes + off, chunk);
        off += chunk;
    }
    CC_SHA256_Final(digest, &ctx);
#else
    unsigned int out_len = 0;
    if (EVP_Digest(bytes, len, digest, &out_len, EVP_sha256(), NULL) != 1 || out_len != 32) return 0;
#endif
    hex_encode(digest, hex);
    return 1;
}

uint64_t mrw_cwd(uint8_t *out, size_t cap) {
    char buf[PATH_MAX];
    if (!getcwd(buf, sizeof(buf))) return 0;
    size_t n = strlen(buf);
    if (n > cap) return 0;
    memcpy(out, buf, n);
    return (uint64_t)n;
}

static int open_nofollow_walk(const uint8_t *path, size_t n, int want_dir, char *out_clean) {
    if (!n || n >= PATH_MAX || path[0] != '/' || memchr(path, 0, n)) return -1;
    char copy[PATH_MAX];
    size_t copy_len = n;
#ifdef __APPLE__
    // macOS maps /var -> /private/var and /tmp -> /private/tmp via root system symlinks.
    // Canonicalize only those two OS-owned root aliases before enforcing strict O_NOFOLLOW!
    if ((n == 4 && memcmp(path, "/var", 4) == 0) || (n > 4 && memcmp(path, "/var/", 5) == 0) ||
        (n == 4 && memcmp(path, "/tmp", 4) == 0) || (n > 4 && memcmp(path, "/tmp/", 5) == 0)) {
        if (n + 8 >= PATH_MAX) return -1;
        memcpy(copy, "/private", 8);
        memcpy(copy + 8, path, n);
        copy_len = n + 8;
        copy[copy_len] = 0;
    } else {
        memcpy(copy, path, n);
        copy[n] = 0;
    }
#else
    memcpy(copy, path, n);
    copy[n] = 0;
#endif
    int cur = open("/", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (cur < 0) return -1;
    size_t i = 1;
    while (i < copy_len) {
        while (i < copy_len && copy[i] == '/') i++;
        if (i >= copy_len) break;
        size_t start = i;
        while (i < copy_len && copy[i] != '/') i++;
        size_t seg_len = i - start;
        if (!seg_len || (seg_len == 1 && copy[start] == '.') ||
            (seg_len == 2 && copy[start] == '.' && copy[start + 1] == '.')) {
            close(cur);
            return -1;
        }
        char seg[NAME_MAX + 1];
        if (seg_len > NAME_MAX) { close(cur); return -1; }
        memcpy(seg, copy + start, seg_len);
        seg[seg_len] = 0;
        int is_last = (i >= copy_len);
        int flags = O_RDONLY | O_NOFOLLOW | O_CLOEXEC;
        if (!is_last || want_dir) flags |= O_DIRECTORY;
        int next = openat(cur, seg, flags);
        close(cur);
        if (next < 0) return -1;
        cur = next;
    }
    if (out_clean) memcpy(out_clean, copy, copy_len + 1);
    return cur;
}

int32_t mrw_verified_read(const uint8_t *path, size_t n, uint8_t *bytes, size_t room,
                          uint8_t *hex, size_t width, uint64_t *meta, size_t fields) {
    if (width != 64 || (fields != 2 && fields != 5)) return -1;
    int fd = open_nofollow_walk(path, n, 0, NULL);
    if (fd < 0) return -1;
    struct stat st;
    int32_t res = -1;
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_nlink != 1) goto done;
    uint64_t length = (uint64_t)st.st_size;
    if (length > meta[0] || (room && length > room)) goto done;
    if (fields == 5) {
        meta[2] = (uint64_t)st.st_dev;
        meta[3] = (uint64_t)st.st_ino;
        if (meta[4] == 0) { meta[0] = length; res = 0; goto done; }
    }
#ifdef __APPLE__
    CC_SHA256_CTX ctx;
    CC_SHA256_Init(&ctx);
#else
    EVP_MD_CTX *ctx = EVP_MD_CTX_new();
    if (!ctx || EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) != 1) {
        if (ctx) EVP_MD_CTX_free(ctx);
        goto done;
    }
#endif
    uint8_t chunk[32768];
    uint64_t total = 0, lines = 0;
    while (total < length) {
        size_t want = (length - total < sizeof(chunk)) ? (size_t)(length - total) : sizeof(chunk);
        ssize_t got = read(fd, chunk, want);
        if (got <= 0) {
#ifndef __APPLE__
            EVP_MD_CTX_free(ctx);
#endif
            goto done;
        }
#ifdef __APPLE__
        CC_SHA256_Update(&ctx, chunk, (CC_LONG)got);
#else
        EVP_DigestUpdate(ctx, chunk, (size_t)got);
#endif
        if (room) memcpy(bytes + total, chunk, (size_t)got);
        for (ssize_t j = 0; j < got; j++) if (chunk[j] == '\n') lines++;
        total += (uint64_t)got;
        if (total == length && chunk[got - 1] != '\n') lines++;
    }
    uint8_t digest[32];
#ifdef __APPLE__
    CC_SHA256_Final(digest, &ctx);
#else
    unsigned int dlen = 0;
    int ok = (EVP_DigestFinal_ex(ctx, digest, &dlen) == 1 && dlen == 32);
    EVP_MD_CTX_free(ctx);
    if (!ok) goto done;
#endif
    hex_encode(digest, hex);
    meta[0] = total; meta[1] = lines; res = 0;
done:
    close(fd);
    return res;
}

// Native folder watching (parity with the Windows FindFirstChangeNotification backend):
// `mrw_subscribe(path)` watches the PARENT folder of `path` so any file created, edited, renamed
// or deleted in that folder flips `mrw_changed` to 1. A directory that disappears returns -1 so
// the monitor schedules a full recovery sweep and re-attaches.
#if defined(__APPLE__) || defined(__linux__)
static int mrw_parent_len(const uint8_t *path, size_t n, size_t *out) {
    size_t k = n;
    while (k > 1 && path[k - 1] == '/') k--;
    while (k > 0 && path[k - 1] != '/') k--;
    if (k == 0) return -1;
    *out = (k == 1) ? 1 : k - 1;
    return 0;
}
#endif

#ifdef __APPLE__
#define MRW_MAX_WATCH_FILES 64

typedef struct {
    int kq;
    int dir_fd;
    int nfiles;
    int files[MRW_MAX_WATCH_FILES];
} MrwPosixWatch;

static void mrw_watch_free(MrwPosixWatch *w) {
    if (!w) return;
    for (int i = 0; i < w->nfiles; i++) close(w->files[i]);
    if (w->kq >= 0) close(w->kq);
    if (w->dir_fd >= 0) close(w->dir_fd);
    free(w);
}

uint64_t mrw_subscribe(const uint8_t *path, size_t n) {
    size_t dl = 0;
    if (mrw_parent_len(path, n, &dl) != 0) return 0;
    int dfd = open_nofollow_walk(path, dl, 1, NULL);
    if (dfd < 0) return 0;
    int kq = kqueue();
    if (kq < 0) { close(dfd); return 0; }
    MrwPosixWatch *w = calloc(1, sizeof(*w));
    if (!w) { close(kq); close(dfd); return 0; }
    w->kq = kq;
    w->dir_fd = dfd;
    struct kevent ev;
    EV_SET(&ev, dfd, EVFILT_VNODE, EV_ADD | EV_CLEAR,
        NOTE_WRITE | NOTE_EXTEND | NOTE_ATTRIB | NOTE_LINK | NOTE_RENAME | NOTE_DELETE | NOTE_REVOKE, 0, NULL);
    if (kevent(kq, &ev, 1, NULL, 0, NULL) != 0) { mrw_watch_free(w); return 0; }
    // A directory vnode only reports entries being added or removed. Watch each regular child
    // too (bounded) so in-place edits are seen; the periodic recovery sweep covers the rest.
    int dupfd = dup(dfd);
    DIR *dir = dupfd >= 0 ? fdopendir(dupfd) : NULL;
    if (dir) {
        rewinddir(dir);
        struct dirent *ent;
        while (w->nfiles < MRW_MAX_WATCH_FILES && (ent = readdir(dir)) != NULL) {
            const char *nm = ent->d_name;
            if (nm[0] == '.' && (nm[1] == 0 || (nm[1] == '.' && nm[2] == 0))) continue;
            int ffd = openat(dfd, nm, O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK);
            if (ffd < 0) continue;
            struct stat st;
            if (fstat(ffd, &st) != 0 || !S_ISREG(st.st_mode)) { close(ffd); continue; }
            EV_SET(&ev, ffd, EVFILT_VNODE, EV_ADD | EV_CLEAR,
                NOTE_WRITE | NOTE_EXTEND | NOTE_ATTRIB | NOTE_RENAME | NOTE_DELETE | NOTE_REVOKE, 0, NULL);
            if (kevent(kq, &ev, 1, NULL, 0, NULL) != 0) { close(ffd); continue; }
            w->files[w->nfiles++] = ffd;
        }
        closedir(dir);
    } else if (dupfd >= 0) {
        close(dupfd);
    }
    return (uint64_t)(uintptr_t)w;
}

int32_t mrw_changed(uint64_t token) {
    MrwPosixWatch *w = (MrwPosixWatch *)(uintptr_t)token;
    if (!w || w->kq < 0) return -1;
    struct timespec zero = { 0, 0 };
    int changed = 0;
    for (;;) {
        struct kevent evs[16];
        int got = kevent(w->kq, NULL, 0, evs, 16, &zero);
        if (got < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (got == 0) break;
        for (int i = 0; i < got; i++) {
            if (evs[i].flags & EV_ERROR) return -1;
            if (evs[i].ident == (uintptr_t)w->dir_fd &&
                (evs[i].fflags & (NOTE_DELETE | NOTE_REVOKE | NOTE_RENAME))) return -1;
            changed = 1;
        }
    }
    return changed;
}

void mrw_unsubscribe(uint64_t token) {
    mrw_watch_free((MrwPosixWatch *)(uintptr_t)token);
}
#elif defined(__linux__)
typedef struct {
    int ifd;
    int wd;
} MrwPosixWatch;

uint64_t mrw_subscribe(const uint8_t *path, size_t n) {
    size_t dl = 0;
    if (mrw_parent_len(path, n, &dl) != 0) return 0;
    char clean[PATH_MAX];
    int fd = open_nofollow_walk(path, dl, 1, clean);
    if (fd < 0) return 0;
    close(fd);
    int ifd = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
    if (ifd < 0) return 0;
    int wd = inotify_add_watch(ifd, clean,
        IN_MODIFY | IN_CLOSE_WRITE | IN_ATTRIB | IN_MOVED_FROM | IN_MOVED_TO | IN_CREATE | IN_DELETE |
        IN_DELETE_SELF | IN_MOVE_SELF | IN_ONLYDIR);
    if (wd < 0) { close(ifd); return 0; }
    MrwPosixWatch *w = calloc(1, sizeof(*w));
    if (!w) { close(ifd); return 0; }
    w->ifd = ifd;
    w->wd = wd;
    return (uint64_t)(uintptr_t)w;
}

int32_t mrw_changed(uint64_t token) {
    MrwPosixWatch *w = (MrwPosixWatch *)(uintptr_t)token;
    if (!w || w->ifd < 0) return -1;
    uint8_t buf[4096] __attribute__((aligned(__alignof__(struct inotify_event))));
    int changed = 0;
    for (;;) {
        ssize_t got = read(w->ifd, buf, sizeof(buf));
        if (got < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
            if (errno == EINTR) continue;
            return -1;
        }
        if (got == 0) break;
        size_t off = 0;
        while (off + sizeof(struct inotify_event) <= (size_t)got) {
            const struct inotify_event *ev = (const struct inotify_event *)(buf + off);
            if (ev->mask & (IN_DELETE_SELF | IN_MOVE_SELF | IN_IGNORED | IN_Q_OVERFLOW)) return -1;
            changed = 1;
            off += sizeof(struct inotify_event) + ev->len;
        }
    }
    return changed;
}

void mrw_unsubscribe(uint64_t token) {
    MrwPosixWatch *w = (MrwPosixWatch *)(uintptr_t)token;
    if (!w) return;
    if (w->ifd >= 0) {
        if (w->wd >= 0) inotify_rm_watch(w->ifd, w->wd);
        close(w->ifd);
    }
    free(w);
}
#else
uint64_t mrw_subscribe(const uint8_t *path, size_t n) { (void)path; (void)n; return 0; }
int32_t mrw_changed(uint64_t token) { (void)token; return 0; }
void mrw_unsubscribe(uint64_t token) { (void)token; }
#endif

uint64_t mrw_pin_directory(const uint8_t *path, size_t n, uint64_t *identity, size_t fields) {
    if (fields != 2) return 0;
    MrwPosixDir *d = calloc(1, sizeof(*d));
    if (!d) return 0;
    d->fd = open_nofollow_walk(path, n, 1, d->path);
    if (d->fd < 0 || fstat(d->fd, &d->stamp) != 0 || !S_ISDIR(d->stamp.st_mode)) {
        if (d->fd >= 0) close(d->fd);
        free(d);
        return 0;
    }
    identity[0] = (uint64_t)d->stamp.st_dev;
    identity[1] = (uint64_t)d->stamp.st_ino;
    return (uint64_t)(uintptr_t)d;
}

int32_t mrw_release_directory(uint64_t token) {
    MrwPosixDir *d = (MrwPosixDir *)(uintptr_t)token;
    if (!d) return 0;
    struct stat after;
    int ok = (fstat(d->fd, &after) == 0 && after.st_mtime == d->stamp.st_mtime);
    close(d->fd);
    free(d);
    return ok;
}

uint64_t mrw_clock_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000ULL + (uint64_t)(tv.tv_usec / 1000);
}

uint64_t mrw_own(uint64_t pin) {
    MrwPosixDir *d = (MrwPosixDir *)(uintptr_t)pin;
    if (!d || d->fd < 0) return 0;
    int fd = openat(d->fd, "writer.lock", O_CREAT | O_RDONLY | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd < 0) return 0;
    if (flock(fd, LOCK_EX | LOCK_NB) != 0) { close(fd); return 0; }
    return (uint64_t)(fd + 1);
}

void mrw_yield_owner(uint64_t owner) {
    if (!owner) return;
    int fd = (int)(owner - 1);
    flock(fd, LOCK_UN);
    close(fd);
}

int32_t mrw_append(uint64_t pin, uint64_t owner, uint64_t sequence,
        const uint8_t *raw, size_t count, const uint8_t *hex, size_t width,
        uint64_t cap, uint64_t reserve, int32_t stage_only) {
    MrwPosixDir *d = (MrwPosixDir *)(uintptr_t)pin;
    uint8_t check[64];
    if (!d || d->fd < 0 || !owner || !count || width != 64 ||
        !mrw_sum(raw, count, check, 64) || memcmp(check, hex, 64) != 0) return -1;
    struct statvfs vfs;
    if (fstatvfs(d->fd, &vfs) != 0) return -2;
    uint64_t blk = vfs.f_frsize ? (uint64_t)vfs.f_frsize : 4096ULL;
    uint64_t avail = (uint64_t)vfs.f_bavail * blk;
    uint64_t need = ((count + blk - 1) / blk + 2) * blk;
    if (avail < reserve || avail - reserve < need || need > cap) return -2;

    int dupfd = dup(d->fd);
    if (dupfd < 0) return -2;
    DIR *dir = fdopendir(dupfd);
    if (!dir) { close(dupfd); return -2; }
    rewinddir(dir);
    uint64_t left = cap - need;
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL) {
        if (!strcmp(ent->d_name, ".") || !strcmp(ent->d_name, "..")) continue;
        struct stat st;
        if (fstatat(d->fd, ent->d_name, &st, AT_SYMLINK_NOFOLLOW) != 0 || !S_ISREG(st.st_mode)) {
            closedir(dir); return -2;
        }
        uint64_t used = (((uint64_t)st.st_size + blk - 1) / blk) * blk;
        if (used > left) { closedir(dir); return -2; }
        left -= used;
    }
    closedir(dir);

    char tmp[128], dst[128];
    snprintf(tmp, sizeof(tmp), "pending-%llu-%ld-%llu.part",
        (unsigned long long)sequence, (long)getpid(), (unsigned long long)mrw_clock_ms());
    int f = openat(d->fd, tmp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (f < 0) return -3;
    size_t off = 0;
    while (off < count) {
        ssize_t w = write(f, raw + off, count - off);
        if (w <= 0) { close(f); return -4; }
        off += (size_t)w;
    }
    if (fsync(f) != 0) { close(f); return -4; }
    close(f);
    if (stage_only) return 2;

    snprintf(dst, sizeof(dst), "%llu-%.64s.marrow", (unsigned long long)sequence, (const char *)check);
    if (linkat(d->fd, tmp, d->fd, dst, 0) != 0) return -4;
    unlinkat(d->fd, tmp, 0);
    fsync(d->fd);
    return 1;
}
