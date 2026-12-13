// The POSIX pieces ESP-IDF lacks, for MMB4L on the WHY2025 badge. See why_compat.h.
//
// SPDX-License-Identifier: MIT
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "esp_vfs_fat.h"

// Not the macros: this file calls the real functions.
#define WHY_COMPAT_IMPL
#include "why_compat.h"

static char cwd[PATH_MAX] = "/sd";

// Makes 'path' absolute against the current directory and removes "." and "..".
static const char *resolve(const char *path, char *out) {
    char tmp[PATH_MAX * 2];
    if (!path) return NULL;
    if (path[0] == '/') {
        snprintf(tmp, sizeof(tmp), "%s", path);
    } else {
        snprintf(tmp, sizeof(tmp), "%s/%s", cwd, path);
    }
    // Normalise into out, one component at a time.
    char *o = out;
    *o      = '\0';
    char *save, *part = strtok_r(tmp, "/", &save);
    while (part) {
        if (strcmp(part, ".") == 0 || part[0] == '\0') {
        } else if (strcmp(part, "..") == 0) {
            char *slash = strrchr(out, '/');
            if (slash) *slash = '\0';
            o = out + strlen(out);
        } else {
            size_t room = PATH_MAX - (size_t)(o - out);
            int    n    = snprintf(o, room, "/%s", part);
            if (n < 0 || (size_t)n >= room) {
                errno = ENAMETOOLONG;
                return NULL;
            }
            o += n;
        }
        part = strtok_r(NULL, "/", &save);
    }
    if (out[0] == '\0') strcpy(out, "/");
    return out;
}

char *why_getcwd(char *buf, size_t size) {
    if (!buf) {
        errno = EINVAL;
        return NULL;
    }
    if (strlen(cwd) + 1 > size) {
        errno = ERANGE;
        return NULL;
    }
    strcpy(buf, cwd);
    return buf;
}

int why_chdir(const char *path) {
    char        p[PATH_MAX];
    struct stat st;
    if (!resolve(path, p)) return -1;
    if (strcmp(p, "/") != 0) {
        if (stat(p, &st) != 0) return -1;
        if (!S_ISDIR(st.st_mode)) {
            errno = ENOTDIR;
            return -1;
        }
    }
    strcpy(cwd, p);
    return 0;
}

FILE *why_fopen(const char *path, const char *mode) {
    char p[PATH_MAX];
    return resolve(path, p) ? fopen(p, mode) : NULL;
}

int why_open(const char *path, int flags, ...) {
    char p[PATH_MAX];
    int  mode = 0;
    if (flags & O_CREAT) {
        va_list ap;
        va_start(ap, flags);
        mode = va_arg(ap, int);
        va_end(ap);
    }
    return resolve(path, p) ? open(p, flags, mode) : -1;
}

int why_stat(const char *path, struct stat *st) {
    char p[PATH_MAX];
    if (!resolve(path, p)) return -1;
    if (strcmp(p, "/") == 0) {  // the VFS root: a directory holding the mount points
        memset(st, 0, sizeof(*st));
        st->st_mode = S_IFDIR | 0755;
        return 0;
    }
    return stat(p, st);
}

DIR *why_opendir(const char *path) {
    char p[PATH_MAX];
    return resolve(path, p) ? opendir(p) : NULL;
}

int why_mkdir(const char *path, mode_t mode) {
    char p[PATH_MAX];
    return resolve(path, p) ? mkdir(p, mode) : -1;
}

int why_rmdir(const char *path) {
    char p[PATH_MAX];
    return resolve(path, p) ? rmdir(p) : -1;
}

int why_remove(const char *path) {
    char p[PATH_MAX];
    return resolve(path, p) ? remove(p) : -1;
}

int why_rename(const char *from, const char *to) {
    char a[PATH_MAX], b[PATH_MAX];
    return resolve(from, a) && resolve(to, b) ? rename(a, b) : -1;
}

int why_symlink(const char *target, const char *link) {
    errno = ENOTSUP;
    return -1;
}

ssize_t why_readlink(const char *path, char *buf, size_t size) {
    errno = EINVAL;
    return -1;
}

FILE *why_popen(const char *cmd, const char *mode) {
    errno = ENOTSUP;
    return NULL;
}

int why_pclose(FILE *f) { return -1; }

int statvfs(const char *path, struct statvfs *buf) {
    char p[PATH_MAX];
    if (!resolve(path, p)) return -1;
    // The mount point: the first component
    char mount[32] = "/sd";
    const char *slash = strchr(p + 1, '/');
    size_t len = slash ? (size_t)(slash - p) : strlen(p);
    if (len < sizeof(mount)) {
        memcpy(mount, p, len);
        mount[len] = '\0';
    }
    uint64_t total = 0, free_bytes = 0;
    if (esp_vfs_fat_info(mount, &total, &free_bytes) != ESP_OK) {
        errno = ENOSYS;
        return -1;
    }
    memset(buf, 0, sizeof(*buf));
    buf->f_bsize = buf->f_frsize = 512;
    buf->f_blocks = total / 512;
    buf->f_bfree = buf->f_bavail = free_bytes / 512;
    return 0;
}

// exit(): MMBasic's QUIT and fatal errors. The badge goes back to the launcher.
extern void why_platform_exit(int code) __attribute__((noreturn));

void why_exit(int code) { why_platform_exit(code); }
