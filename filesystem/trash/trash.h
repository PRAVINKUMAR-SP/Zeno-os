#ifndef ZENO_TRASH_H
#define ZENO_TRASH_H

#include <stddef.h>

#define TRASH_MAX_ITEMS 16

typedef struct {
    int    in_use;
    char   original_path[96];
    char   name[48];
    char   deleted_date[20];
    size_t size;
    char   data[4096];
} TrashItem;

void trash_init(void);
int  trash_move_file(const char* vfs_path);
int  trash_restore_item(int idx);
int  trash_delete_permanent(int idx);
void trash_empty_all(void);
int  trash_get_count(void);
const TrashItem* trash_get_item(int idx);

#endif
