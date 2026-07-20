/* ============================================================================
 * MagixOS - Kernel Type Definitions
 * ============================================================================ */

#ifndef _KERNEL_TYPES_H
#define _KERNEL_TYPES_H

typedef unsigned char       uint8_t;
typedef unsigned short      uint16_t;
typedef unsigned int        uint32_t;
typedef unsigned long long  uint64_t;

typedef signed char         int8_t;
typedef signed short        int16_t;
typedef signed int          int32_t;
typedef signed long long    int64_t;

typedef uint32_t            size_t;
typedef int32_t             ssize_t;
typedef int32_t             pid_t;
typedef uint32_t            uid_t;
typedef uint32_t            gid_t;
typedef int32_t             off_t;
typedef int32_t             mode_t;
typedef int32_t             dev_t;
typedef int32_t             ino_t;
typedef int32_t             nlink_t;

#define NULL ((void*)0)
#define true 1
#define false 0
#define bool _Bool

#define STDIN_FILENO  0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2

#define SYS_READ      0
#define SYS_WRITE     1
#define SYS_OPEN      2
#define SYS_CLOSE     3
#define SYS_EXIT      1
#define SYS_FORK      2
#define SYS_EXEC      11
#define SYS_GETPID    20
#define SYS_SBRK      45
#define SYS_CHDIR     12
#define SYS_MKDIR     39
#define SYS_RMDIR     40
#define SYS_UNLINK    10
#define SYS_CHMOD     15
#define SYS_CHOWN     182
#define SYS_GETUID    199
#define SYS_GETGID    200
#define SYS_SETUID    213
#define SYS_SETGID    201
#define SYS_KILL      37
#define SYS_SIGNAL    48
#define SYS_ALARM     27
#define SYS_SLEEP     162
#define SYS_WAIT      114
#define SYS_GETCWD    183
#define SYS_MOUNT     21
#define SYS_UMOUNT    22
#define SYS_REBOOT    88

#define PROT_READ     0x1
#define PROT_WRITE    0x2
#define PROT_EXEC     0x4
#define MAP_PRIVATE   0x02
#define MAP_ANON      0x20

#define O_RDONLY      0x0000
#define O_WRONLY      0x0001
#define O_RDWR        0x0002
#define O_CREAT       0x0040
#define O_TRUNC       0x0200
#define O_APPEND      0x0400

#define SEEK_SET      0
#define SEEK_CUR      1
#define SEEK_END      2

#define S_IFMT        0170000
#define S_IFREG       0100000
#define S_IFBLK       0060000
#define S_IFDIR       0040000
#define S_IFCHR       0020000
#define S_IFIFO       0010000
#define S_ISUID       0004000
#define S_ISGID       0002000
#define S_ISVTX       0001000

#define S_ISDIR(m)   (((m) & S_IFMT) == S_IFDIR)
#define S_ISREG(m)   (((m) & S_IFMT) == S_IFREG)

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define ALIGN(x, a) (((x) + (a) - 1) & ~((a) - 1))

#endif
