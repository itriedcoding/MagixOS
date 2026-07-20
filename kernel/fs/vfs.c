/* ============================================================================
 * MagixOS - Virtual File System
 * ============================================================================ */

#include <kernel/vfs.h>
#include <kernel/mm.h>
#include <kernel/sched.h>
#include <libc/string.h>

/* Root filesystem node */
static vfs_node_t* root_node = NULL;

/* File descriptor table */
static file_descriptor_t fd_table[VFS_OPEN_MAX];

/* Simple in-memory filesystem node */
typedef struct {
    char name[VFS_NAME_MAX];
    uint32_t size;
    uint8_t* data;
    uint32_t is_dir;
    uint32_t children_count;
    struct memfs_node** children;
} memfs_node_t;

static memfs_node_t* memfs_root = NULL;

static memfs_node_t* memfs_create_node(const char* name, int is_dir)
{
    memfs_node_t* node = (memfs_node_t*)kmalloc(sizeof(memfs_node_t));
    if (!node) return NULL;
    memset(node, 0, sizeof(memfs_node_t));
    strncpy(node->name, name, VFS_NAME_MAX - 1);
    node->is_dir = is_dir;
    return node;
}

static uint32_t memfs_read(vfs_node_t* node, uint32_t offset, uint32_t size, uint8_t* buf)
{
    memfs_node_t* mnode = (memfs_node_t*)node->impl;
    if (!mnode || !mnode->data) return 0;

    if (offset >= mnode->size) return 0;
    if (offset + size > mnode->size) size = mnode->size - offset;

    memcpy(buf, mnode->data + offset, size);
    return size;
}

static uint32_t memfs_write(vfs_node_t* node, uint32_t offset, uint32_t size, uint8_t* buf)
{
    memfs_node_t* mnode = (memfs_node_t*)node->impl;
    if (!mnode) return 0;

    /* Extend data buffer if needed */
    if (offset + size > mnode->size) {
        uint8_t* new_data = (uint8_t*)kmalloc(offset + size);
        if (!new_data) return 0;
        if (mnode->data) {
            memcpy(new_data, mnode->data, mnode->size);
            kfree(mnode->data);
        }
        mnode->data = new_data;
        mnode->size = offset + size;
    }

    memcpy(mnode->data + offset, buf, size);
    return size;
}

static void memfs_open(vfs_node_t* node)
{
    (void)node;
}

static void memfs_close(vfs_node_t* node)
{
    (void)node;
}

void vfs_init(void)
{
    memset(fd_table, 0, sizeof(fd_table));

    /* Create root memory filesystem */
    memfs_root = memfs_create_node("/", 1);

    /* Create VFS root node */
    root_node = (vfs_node_t*)kmalloc(sizeof(vfs_node_t));
    memset(root_node, 0, sizeof(vfs_node_t));
    strcpy(root_node->name, "/");
    root_node->flags = VFS_DIRECTORY;
    root_node->impl = (uint32_t)memfs_root;
    root_node->read = memfs_read;
    root_node->write = memfs_write;
    root_node->open = memfs_open;
    root_node->close = memfs_close;

    /* Create essential directories and files */
    /* /dev, /proc, /tmp, etc. would be mounted here */
}

vfs_node_t* vfs_root(void)
{
    return root_node;
}

uint32_t vfs_read(vfs_node_t* node, uint32_t offset, uint32_t size, uint8_t* buf)
{
    if (node && node->read) {
        return node->read(node, offset, size, buf);
    }
    return 0;
}

uint32_t vfs_write(vfs_node_t* node, uint32_t offset, uint32_t size, uint8_t* buf)
{
    if (node && node->write) {
        return node->write(node, offset, size, buf);
    }
    return 0;
}

void vfs_open(vfs_node_t* node, uint32_t flags)
{
    if (node && node->open) {
        node->open(node);
    }
}

void vfs_close(vfs_node_t* node)
{
    if (node && node->close) {
        node->close(node);
    }
}

vfs_node_t* vfs_finddir(vfs_node_t* node, const char* name)
{
    if (node && node->finddir) {
        return node->finddir(node, name);
    }
    return NULL;
}

/* System call implementations */
int sys_open(const char* path, int flags)
{
    process_t* proc = process_get_current();
    if (!proc) return -1;

    /* Find free fd */
    int fd = -1;
    for (int i = 0; i < VFS_OPEN_MAX; i++) {
        if (fd_table[i].node == NULL) {
            fd = i;
            break;
        }
    }
    if (fd == -1) return -1;

    /* Look up path */
    vfs_node_t* node = vfs_path_lookup(path);
    if (!node) return -1;

    fd_table[fd].node = node;
    fd_table[fd].offset = 0;
    fd_table[fd].flags = flags;
    vfs_open(node, flags);

    return fd;
}

int sys_close(int fd)
{
    if (fd < 0 || fd >= VFS_OPEN_MAX) return -1;
    if (!fd_table[fd].node) return -1;

    vfs_close(fd_table[fd].node);
    fd_table[fd].node = NULL;
    return 0;
}

int sys_read(int fd, void* buf, size_t count)
{
    if (fd < 0 || fd >= VFS_OPEN_MAX) return -1;
    if (!fd_table[fd].node) return -1;

    uint32_t bytes = vfs_read(fd_table[fd].node, fd_table[fd].offset, count, (uint8_t*)buf);
    fd_table[fd].offset += bytes;
    return bytes;
}

int sys_write(int fd, const void* buf, size_t count)
{
    if (fd < 0 || fd >= VFS_OPEN_MAX) return -1;
    if (!fd_table[fd].node) return -1;

    uint32_t bytes = vfs_write(fd_table[fd].node, fd_table[fd].offset, count, (uint8_t*)buf);
    fd_table[fd].offset += bytes;
    return bytes;
}

vfs_node_t* vfs_path_lookup(const char* path)
{
    if (!path || !root_node) return NULL;

    /* Simple lookup - just return root for now */
    return root_node;
}
