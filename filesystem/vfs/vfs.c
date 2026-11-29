#include "vfs.h"
#include "../../kernel/lib/kstring.h"
#include "../../drivers/rtc/rtc.h"

static VfsNode g_nodes[VFS_MAX_NODES];

static void split_path(const char* full_path, char* parent_out, char* name_out) {
    size_t len = k_strlen(full_path);
    int last_slash = -1;
    for (int i = 0; i < (int)len; i++) {
        if (full_path[i] == '/') last_slash = i;
    }
    if (last_slash <= 0) {
        k_strcpy(parent_out, "/", VFS_PATH_LEN);
        k_strcpy(name_out, (last_slash == 0) ? full_path + 1 : full_path, VFS_NAME_LEN);
    } else {
        size_t plen = (size_t)last_slash;
        if (plen >= VFS_PATH_LEN) plen = VFS_PATH_LEN - 1;
        k_memcpy(parent_out, full_path, plen);
        parent_out[plen] = 0;
        k_strcpy(name_out, full_path + last_slash + 1, VFS_NAME_LEN);
    }
}

const VfsNode* vfs_find(const char* path) {
    for (int i = 0; i < VFS_MAX_NODES; i++) {
        if (g_nodes[i].in_use && k_strcmp(g_nodes[i].path, path) == 0) {
            return &g_nodes[i];
        }
    }
    return 0;
}

int vfs_mkdir(const char* path) {
    if (!path || path[0] != '/') return -1;
    if (vfs_find(path) != 0) return 0;

    for (int i = 0; i < VFS_MAX_NODES; i++) {
        if (!g_nodes[i].in_use) {
            g_nodes[i].in_use = 1;
            g_nodes[i].type   = VFS_TYPE_DIR;
            g_nodes[i].size   = 0;
            k_strcpy(g_nodes[i].path, path, VFS_PATH_LEN);
            split_path(path, g_nodes[i].parent, g_nodes[i].name);
            rtc_format_datetime(g_nodes[i].modified);
            return 0;
        }
    }
    return -1;
}

int vfs_write_file(const char* path, const char* content, size_t len) {
    if (!path || path[0] != '/') return -1;
    if (len >= VFS_MAX_DATA) len = VFS_MAX_DATA - 1;

    int target = -1;
    for (int i = 0; i < VFS_MAX_NODES; i++) {
        if (g_nodes[i].in_use && k_strcmp(g_nodes[i].path, path) == 0) {
            target = i;
            break;
        }
    }
    if (target == -1) {
        for (int i = 0; i < VFS_MAX_NODES; i++) {
            if (!g_nodes[i].in_use) { target = i; break; }
        }
    }
    if (target == -1) return -1;

    VfsNode* n = &g_nodes[target];
    n->in_use = 1;
    n->type   = VFS_TYPE_FILE;
    k_strcpy(n->path, path, VFS_PATH_LEN);
    split_path(path, n->parent, n->name);
    if (content && len > 0) k_memcpy(n->data, content, len);
    n->data[len] = 0;
    n->size = len;
    rtc_format_datetime(n->modified);
    return 0;
}

int vfs_read_file(const char* path, char* out_buf, size_t max_len, size_t* out_size) {
    const VfsNode* n = vfs_find(path);
    if (!n || n->type != VFS_TYPE_FILE) return -1;
    size_t copy = n->size < max_len ? n->size : max_len - 1;
    if (out_buf && max_len > 0) {
        k_memcpy(out_buf, n->data, copy);
        out_buf[copy] = 0;
    }
    if (out_size) *out_size = n->size;
    return 0;
}

int vfs_delete_node(const char* path) {
    for (int i = 0; i < VFS_MAX_NODES; i++) {
        if (g_nodes[i].in_use && k_strcmp(g_nodes[i].path, path) == 0) {
            g_nodes[i].in_use = 0;
            return 0;
        }
    }
    return -1;
}

int vfs_list_dir(const char* dir_path, const VfsNode** out_list, int max_items) {
    int count = 0;
    for (int i = 0; i < VFS_MAX_NODES && count < max_items; i++) {
        if (g_nodes[i].in_use && k_strcmp(g_nodes[i].parent, dir_path) == 0 &&
            k_strcmp(g_nodes[i].path, "/") != 0) {
            out_list[count++] = &g_nodes[i];
        }
    }
    return count;
}

int vfs_search(const char* query, const VfsNode** out_list, int max_items) {
    if (!query || !query[0]) return 0;
    int count = 0;
    for (int i = 0; i < VFS_MAX_NODES && count < max_items; i++) {
        if (g_nodes[i].in_use && k_strcasestr(g_nodes[i].name, query) != 0) {
            out_list[count++] = &g_nodes[i];
        }
    }
    return count;
}

void vfs_get_usage(uint64_t* used_bytes, uint64_t* total_bytes, int* file_count) {
    uint64_t used = 0;
    int files = 0;
    for (int i = 0; i < VFS_MAX_NODES; i++) {
        if (g_nodes[i].in_use && g_nodes[i].type == VFS_TYPE_FILE) {
            used += g_nodes[i].size;
            files++;
        }
    }
    if (used_bytes)  *used_bytes  = used;
    if (total_bytes) *total_bytes = (uint64_t)VFS_MAX_NODES * VFS_MAX_DATA;
    if (file_count)  *file_count  = files;
}

void vfs_init(void) {
    for (int i = 0; i < VFS_MAX_NODES; i++) g_nodes[i].in_use = 0;

    vfs_mkdir("/system");
    vfs_mkdir("/system/fonts");
    vfs_mkdir("/etc");
    vfs_mkdir("/users");
    vfs_mkdir("/documents");
    vfs_mkdir("/downloads");
    vfs_mkdir("/pictures");
    vfs_mkdir("/trash");

    const char* readme =
        "Welcome to Zeno~OS!\n\n"
        "This file lives inside the ZenoFS Virtual File System.\n"
        "You can edit it in Notepad, browse it in File Explorer,\n"
        "move files to Recycle Bin, restore them, or type 'cat /documents/welcome.txt' in Terminal.\n";
    vfs_write_file("/documents/welcome.txt", readme, k_strlen(readme));

    const char* arch =
        "Zeno~OS Sovereign Architecture\n"
        "------------------------------\n"
        "- Custom UEFI PE32+ Bootloader (BOOTX64.EFI)\n"
        "- x86-64 Long Mode Kernel (GDT, IDT, PIC, PIT, RTC, PMM, Heap)\n"
        "- PCI, ACPI Power/Reboot, ATA Storage, e1000/Wi-Fi Scanner, HDA/PC-Speaker\n"
        "- TrueType Font Engine (Inter, Space Grotesk, JetBrains Mono, Noto Sans Tamil)\n";
    vfs_write_file("/documents/architecture.txt", arch, k_strlen(arch));

    const char* notes = "Build checklist:\n[x] Bootloader & Long Mode\n[x] Typography & Styling\n[x] Real Hardware Discovery\n";
    vfs_write_file("/documents/notes.txt", notes, k_strlen(notes));
}
