/* ============================================================================
 * MagixOS - VFS (Virtual File System)
 * ============================================================================ */

#ifndef _KERNEL_VFS_H
#define _KERNEL_VFS_H

#include <kernel/types.h>

#define VFS_NAME_MAX 256
#define VFS_OPEN_MAX 256
#define VFS_PATH_MAX 1024

typedef struct vfs_node;

typedef uint32_t (*vfs_read_t)(struct vfs_node*, uint32_t, uint32_t, uint8_t*);
typedef uint32_t (*vfs_write_t)(struct vfs_node*, uint32_t, uint32_t, uint8_t*);
typedef void     (*vfs_open_t)(struct vfs_node*);
typedef void     (*vfs_close_t)(struct vfs_node*);
typedef struct vfs_node* (*vfs_readdir_t)(struct vfs_node*, uint32_t);
typedef struct vfs_node* (*vfs_finddir_t)(struct vfs_node*, const char*);

typedef struct vfs_node {
    char name[VFS_NAME_MAX];
    uint32_t mask;
    uint32_t uid;
    uint32_t gid;
    uint32_t flags;
    uint32_t inode;
    uint32_t length;
    uint32_t impl;

    vfs_read_t   read;
    vfs_write_t  write;
    vfs_open_t   open;
    vfs_close_t  close;
    vfs_readdir_t readdir;
    vfs_finddir_t finddir;
} vfs_node_t;

typedef struct {
    vfs_node_t* node;
    uint32_t offset;
    int flags;
} file_descriptor_t;

void vfs_init(void);
vfs_node_t* vfs_root(void);
uint32_t vfs_read(vfs_node_t* node, uint32_t offset, uint32_t size, uint8_t* buf);
uint32_t vfs_write(vfs_node_t* node, uint32_t offset, uint32_t size, uint8_t* buf);
void vfs_open(vfs_node_t* node, uint32_t flags);
void vfs_close(vfs_node_t* node);
vfs_node_t* vfs_finddir(vfs_node_t* node, const char* name);
vfs_node_t* vfs_path_lookup(const char* path);
int sys_open(const char* path, int flags);
int sys_close(int fd);
int sys_read(int fd, void* buf, size_t count);
int sys_write(int fd, const void* buf, size_t count);

#endif
