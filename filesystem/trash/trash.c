#include "trash.h"
#include "../vfs/vfs.h"
#include "../../kernel/lib/kstring.h"
#include "../../drivers/rtc/rtc.h"

static TrashItem g_trash[TRASH_MAX_ITEMS];

void trash_init(void) {
    for (int i = 0; i < TRASH_MAX_ITEMS; i++) g_trash[i].in_use = 0;

    /* Seed one realistic old setup artifact that user can restore or empty */
    g_trash[0].in_use = 1;
    k_strcpy(g_trash[0].original_path, "/documents/old_boot.log", 96);
    k_strcpy(g_trash[0].name, "old_boot.log", 48);
    rtc_format_datetime(g_trash[0].deleted_date);
    const char* sample = "Zeno~OS early boot probe log (archived).\n";
    k_strcpy(g_trash[0].data, sample, 4096);
    g_trash[0].size = k_strlen(sample);
}

int trash_move_file(const char* vfs_path) {
    const VfsNode* n = vfs_find(vfs_path);
    if (!n || n->type != VFS_TYPE_FILE) return -1;

    for (int i = 0; i < TRASH_MAX_ITEMS; i++) {
        if (!g_trash[i].in_use) {
            g_trash[i].in_use = 1;
            k_strcpy(g_trash[i].original_path, n->path, 96);
            k_strcpy(g_trash[i].name, n->name, 48);
            rtc_format_datetime(g_trash[i].deleted_date);
            g_trash[i].size = n->size;
            k_memcpy(g_trash[i].data, n->data, n->size < 4096 ? n->size : 4095);
            g_trash[i].data[n->size < 4096 ? n->size : 4095] = 0;
            vfs_delete_node(vfs_path);
            return 0;
        }
    }
    return -1;
}

int trash_restore_item(int idx) {
    if (idx < 0 || idx >= TRASH_MAX_ITEMS || !g_trash[idx].in_use) return -1;
    if (vfs_write_file(g_trash[idx].original_path, g_trash[idx].data, g_trash[idx].size) == 0) {
        g_trash[idx].in_use = 0;
        return 0;
    }
    return -1;
}

int trash_delete_permanent(int idx) {
    if (idx < 0 || idx >= TRASH_MAX_ITEMS || !g_trash[idx].in_use) return -1;
    g_trash[idx].in_use = 0;
    return 0;
}

void trash_empty_all(void) {
    for (int i = 0; i < TRASH_MAX_ITEMS; i++) {
        g_trash[i].in_use = 0;
    }
}

int trash_get_count(void) {
    int c = 0;
    for (int i = 0; i < TRASH_MAX_ITEMS; i++) {
        if (g_trash[i].in_use) c++;
    }
    return c;
}

const TrashItem* trash_get_item(int idx) {
    int seen = 0;
    for (int i = 0; i < TRASH_MAX_ITEMS; i++) {
        if (g_trash[i].in_use) {
            if (seen == idx) return &g_trash[i];
            seen++;
        }
    }
    return 0;
}
