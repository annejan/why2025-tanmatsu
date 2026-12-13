// Forced into every MMB4L source file on the ESP32-P4 (WHY2025 badge).
// ESP-IDF has no current directory, no statvfs, no symlinks and no exit():
// these wrappers supply them, so MMB4L itself barely changes.
//
// SPDX-License-Identifier: MIT
#pragma once

#ifndef __cplusplus
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <math.h>

#ifndef PATH_MAX
#define PATH_MAX 256
#endif

// Current directory, emulated: relative paths are made absolute against it.
char *why_getcwd(char *buf, size_t size);
int   why_chdir(const char *path);
FILE *why_fopen(const char *path, const char *mode);
int   why_open(const char *path, int flags, ...);
int   why_stat(const char *path, struct stat *st);
DIR  *why_opendir(const char *path);
int   why_mkdir(const char *path, mode_t mode);
int   why_rmdir(const char *path);
int   why_remove(const char *path);
int   why_rename(const char *from, const char *to);
int   why_symlink(const char *target, const char *link);
ssize_t why_readlink(const char *path, char *buf, size_t size);
FILE *why_popen(const char *cmd, const char *mode);
int   why_pclose(FILE *f);
void  why_exit(int code) __attribute__((noreturn));

#ifndef WHY_COMPAT_IMPL
#define getcwd(b, s)     why_getcwd(b, s)
#define chdir(p)         why_chdir(p)
#define fopen(p, m)      why_fopen(p, m)
#define open(p, f, ...)  why_open(p, f, ##__VA_ARGS__)
#define stat(p, b)       why_stat(p, b)
#define lstat(p, b)      why_stat(p, b)
#define opendir(p)       why_opendir(p)
#define mkdir(p, m)      why_mkdir(p, m)
#define rmdir(p)         why_rmdir(p)
#define remove(p)        why_remove(p)
#define rename(a, b)     why_rename(a, b)
#define symlink(a, b)    why_symlink(a, b)
#define readlink(p, b, s) why_readlink(p, b, s)
#define popen(c, m)      why_popen(c, m)
#define pclose(f)        why_pclose(f)
#define exit(c)          why_exit(c)
// ESP-IDF has a console_write() of its own
#define console_write    mmb4l_console_write
#endif

// statvfs, for the free space on a card (ESP-IDF's own only says ENOSYS)
#define statvfs why_statvfs
struct statvfs {
    unsigned long f_bsize, f_frsize;
    unsigned long long f_blocks, f_bfree, f_bavail;
};
int statvfs(const char *path, struct statvfs *buf);
#endif
