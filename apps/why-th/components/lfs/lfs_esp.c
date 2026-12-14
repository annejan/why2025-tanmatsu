// What LuaFileSystem asks of POSIX and FAT on the SD card lacks: links. SPDX-License-Identifier: MIT
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

int lstat(const char *path, struct stat *st) { return stat(path, st); }

ssize_t readlink(const char *path, char *buf, size_t size) {
    (void)path;
    (void)buf;
    (void)size;
    errno = EINVAL;  // not a link
    return -1;
}

int symlink(const char *target, const char *path) {
    (void)target;
    (void)path;
    errno = ENOSYS;
    return -1;
}
