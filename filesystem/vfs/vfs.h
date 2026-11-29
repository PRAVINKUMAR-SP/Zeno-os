#ifndef ZENO_VFS_H
#define ZENO_VFS_H

#include <stdint.h>
#include <stddef.h>

#define VFS_MAX_NODES   64
#define VFS_MAX_DATA    4096
#define VFS_NAME_LEN    48
#define VFS_PATH_LEN    96

#define VFS_TYPE_FILE   1
#define VFS_TYPE_DIR    2

typedef struct {
    int      in_use;
    int      type;
    char     name[VFS_NAME_LEN];
    char     path[VFS_PATH_LEN];
    char     parent[VFS_PATH_LEN];
    char     modified[20];
    size_t   size;
    char     data[VFS_MAX_DATA];
} VfsNode;

void vfs_init(void);
int  vfs_mkdir(const char* path);
int  vfs_write_file(const char* path, const char* content, size_t len);
int  vfs_read_file(const char* path, char* out_buf, size_t max_len, size_t* out_size);
int  vfs_delete_node(const char* path);
int  vfs_list_dir(const char* dir_path, const VfsNode** out_list, int max_items);
const VfsNode* vfs_find(const char* path);
int  vfs_search(const char* query, const VfsNode** out_list, int max_items);
void vfs_get_usage(uint64_t* used_bytes, uint64_t* total_bytes, int* file_count);

#endif
