#include "filesystem.h"

/* ================================================================
 *  In-Memory File System — Core Implementation
 *
 *  Layout:
 *    Block 0:       Superblock
 *    Block 1-2:     Bitmap (1024 bits = 128 bytes per block, use 2 blocks)
 *    Block 3-34:    Inode table (128 inodes × 128 bytes = 16384 bytes → 32 blocks)
 *    Block 35-1023: Data blocks
 * ================================================================ */

#define FS_MAGIC         0x4F5324  /* "OS$" */
#define INODE_SIZE       128
#define INODES_PER_BLOCK (FS_BLOCK_SIZE / INODE_SIZE)
#define DIR_ENTRY_SIZE   36   /* 32 name + 4 inode_num */

/* Derived constants */
#define BITMAP_BLOCKS    2
#define INODE_TABLE_BLOCKS ((FS_INODE_COUNT * INODE_SIZE + FS_BLOCK_SIZE - 1) / FS_BLOCK_SIZE)
#define DATA_START       (1 + BITMAP_BLOCKS + INODE_TABLE_BLOCKS)

/* File system state */
static unsigned char *disk;          /* Simulated disk (FS_BLOCK_SIZE * FS_TOTAL_BLOCKS bytes) */
static Superblock *sb;
static unsigned char *bitmap;
static Inode *inode_table;
static int current_dir_inode;        /* CWD inode number */
static int is_mounted = 0;

/* Forward declarations */
static int find_free_block(void);
static int find_free_inode(void);
static int find_dir_entry(int dir_inode, const char *name);
static int path_to_inode(const char *path);
static int alloc_block(void);
static void free_block(int block_num);
static int alloc_inode(int type);
static void free_inode(int inode_num);

/* ================================================================
 *  Init / Shutdown
 * ================================================================ */

void fs_init(void) {
    if (is_mounted) return;

    disk = calloc(FS_BLOCK_SIZE, FS_TOTAL_BLOCKS);
    if (!disk) {
        printf("  [!] 文件系统内存分配失败\n");
        return;
    }

    sb = (Superblock *)disk;
    bitmap = disk + FS_BLOCK_SIZE;
    inode_table = (Inode *)(disk + FS_BLOCK_SIZE * (1 + BITMAP_BLOCKS));

    /* Initialize superblock */
    sb->magic = FS_MAGIC;
    sb->total_blocks = FS_TOTAL_BLOCKS;
    sb->block_size = FS_BLOCK_SIZE;
    sb->inode_count = FS_INODE_COUNT;

    /* Mark system blocks as used in bitmap */
    for (int i = 0; i < DATA_START; i++) {
        int byte_idx = i / 8;
        int bit_idx = i % 8;
        bitmap[byte_idx] |= (1 << bit_idx);
    }
    sb->free_blocks = FS_TOTAL_BLOCKS - DATA_START;
    sb->bitmap_blocks = BITMAP_BLOCKS;
    sb->inode_table_start = 1 + BITMAP_BLOCKS;
    sb->data_start = DATA_START;

    /* Initialize root inode */
    int root = alloc_inode(2); /* 2 = directory */
    if (root != 0) {
        printf("  [!] Root inode should be 0, got %d\n", root);
    }
    sb->root_inode = 0;
    current_dir_inode = 0;

    /* Root directory: . and .. entries */
    Inode *root_inode = &inode_table[0];
    root_inode->link_count = 2;

    /* Allocate first data block for root directory */
    int root_block = alloc_block();
    root_inode->blocks[0] = root_block;

    /* Write . and .. entries */
    DirEntry entries[2];
    memset(entries, 0, sizeof(entries));
    strcpy(entries[0].name, ".");
    entries[0].inode_num = 0;
    strcpy(entries[1].name, "..");
    entries[1].inode_num = 0;

    memcpy(disk + root_block * FS_BLOCK_SIZE, entries, sizeof(entries));

    is_mounted = 1;
}

void fs_shutdown(void) {
    if (is_mounted && disk) {
        free(disk);
        disk = NULL;
        is_mounted = 0;
    }
}

/* ================================================================
 *  Block & Inode Management
 * ================================================================ */

static int find_free_block(void) {
    for (int i = DATA_START; i < FS_TOTAL_BLOCKS; i++) {
        int byte_idx = i / 8;
        int bit_idx = i % 8;
        if (!(bitmap[byte_idx] & (1 << bit_idx))) {
            return i;
        }
    }
    return -1;
}

static int find_free_inode(void) {
    for (int i = 0; i < FS_INODE_COUNT; i++) {
        if (inode_table[i].type == 0) {
            return i;
        }
    }
    return -1;
}

static int alloc_block(void) {
    int blk = find_free_block();
    if (blk < 0) return -1;
    int byte_idx = blk / 8;
    int bit_idx = blk % 8;
    bitmap[byte_idx] |= (1 << bit_idx);
    sb->free_blocks--;
    /* Clear the block */
    memset(disk + blk * FS_BLOCK_SIZE, 0, FS_BLOCK_SIZE);
    return blk;
}

static void free_block(int block_num) {
    if (block_num < DATA_START || block_num >= FS_TOTAL_BLOCKS) return;
    int byte_idx = block_num / 8;
    int bit_idx = block_num % 8;
    bitmap[byte_idx] &= ~(1 << bit_idx);
    sb->free_blocks++;
}

static int alloc_inode(int type) {
    int ino = find_free_inode();
    if (ino < 0) return -1;
    memset(&inode_table[ino], 0, sizeof(Inode));
    inode_table[ino].type = type;
    inode_table[ino].size = 0;
    inode_table[ino].link_count = 1;
    inode_table[ino].created = time(NULL);
    inode_table[ino].modified = time(NULL);
    for (int i = 0; i < FS_DIRECT_BLOCKS; i++) {
        inode_table[ino].blocks[i] = -1;
    }
    return ino;
}

static void free_inode(int inode_num) {
    if (inode_num < 0 || inode_num >= FS_INODE_COUNT) return;
    Inode *inode = &inode_table[inode_num];
    /* Free all data blocks */
    for (int i = 0; i < FS_DIRECT_BLOCKS; i++) {
        if (inode->blocks[i] >= 0) {
            free_block(inode->blocks[i]);
        }
    }
    memset(inode, 0, sizeof(Inode));
}

/* ================================================================
 *  Directory Operations
 * ================================================================ */

static int find_dir_entry(int dir_inode, const char *name) {
    Inode *dir = &inode_table[dir_inode];
    if (dir->type != 2) return -1;

    int entries_per_block = FS_BLOCK_SIZE / DIR_ENTRY_SIZE;

    for (int i = 0; i < FS_DIRECT_BLOCKS; i++) {
        if (dir->blocks[i] < 0) break;
        DirEntry *entries = (DirEntry *)(disk + dir->blocks[i] * FS_BLOCK_SIZE);
        for (int j = 0; j < entries_per_block; j++) {
            if (entries[j].inode_num > 0 && strcmp(entries[j].name, name) == 0) {
                return entries[j].inode_num;
            }
        }
    }
    return -1;
}

static int add_dir_entry(int dir_inode, const char *name, int new_inode) {
    Inode *dir = &inode_table[dir_inode];
    if (dir->type != 2) return -1;

    int entries_per_block = FS_BLOCK_SIZE / DIR_ENTRY_SIZE;

    for (int i = 0; i < FS_DIRECT_BLOCKS; i++) {
        if (dir->blocks[i] < 0) {
            /* Allocate new block */
            dir->blocks[i] = alloc_block();
            if (dir->blocks[i] < 0) return -1;
        }

        DirEntry *entries = (DirEntry *)(disk + dir->blocks[i] * FS_BLOCK_SIZE);
        for (int j = 0; j < entries_per_block; j++) {
            /* Empty slot: inode_num == 0 AND empty name.
             * Do NOT overwrite ".." entries that point to root (inode 0). */
            if (entries[j].inode_num == 0 && entries[j].name[0] == '\0') {
                strncpy(entries[j].name, name, FS_MAX_FILENAME - 1);
                entries[j].name[FS_MAX_FILENAME - 1] = '\0';
                entries[j].inode_num = new_inode;
                dir->size += DIR_ENTRY_SIZE;
                dir->modified = time(NULL);
                return 0;
            }
        }
    }
    return -1; /* Directory full */
}

static int remove_dir_entry(int dir_inode, const char *name) {
    Inode *dir = &inode_table[dir_inode];
    if (dir->type != 2) return -1;

    int entries_per_block = FS_BLOCK_SIZE / DIR_ENTRY_SIZE;

    for (int i = 0; i < FS_DIRECT_BLOCKS; i++) {
        if (dir->blocks[i] < 0) break;
        DirEntry *entries = (DirEntry *)(disk + dir->blocks[i] * FS_BLOCK_SIZE);
        for (int j = 0; j < entries_per_block; j++) {
            if (entries[j].inode_num > 0 && strcmp(entries[j].name, name) == 0) {
                entries[j].inode_num = 0;
                memset(entries[j].name, 0, FS_MAX_FILENAME);
                dir->modified = time(NULL);
                return 0;
            }
        }
    }
    return -1;
}

/* ================================================================
 *  Path Resolution
 * ================================================================ */

static int path_to_inode(const char *path) {
    if (!path || path[0] == '\0') return current_dir_inode;

    int start_inode;
    const char *p = path;

    if (path[0] == '/') {
        start_inode = sb->root_inode;
        p++;
    } else {
        start_inode = current_dir_inode;
    }

    if (*p == '\0') return start_inode;

    /* Tokenize and walk */
    char component[FS_MAX_FILENAME];
    int current = start_inode;

    while (*p) {
        /* Skip leading slashes */
        while (*p == '/') p++;
        if (*p == '\0') break;

        /* Extract component */
        int k = 0;
        while (*p && *p != '/' && k < FS_MAX_FILENAME - 1) {
            component[k++] = *p++;
        }
        component[k] = '\0';

        if (strcmp(component, ".") == 0) continue;
        if (strcmp(component, "..") == 0) {
            /* Find parent */
            Inode *dir = &inode_table[current];
            if (dir->blocks[0] >= 0) {
                DirEntry *entries = (DirEntry *)(disk + dir->blocks[0] * FS_BLOCK_SIZE);
                current = entries[1].inode_num; /* ".." entry */
            }
            continue;
        }

        int next = find_dir_entry(current, component);
        if (next < 0) return -1;
        current = next;
    }

    return current;
}

/* ================================================================
 *  File System Operations (called from shell)
 * ================================================================ */

int fs_touch(const char *path) {
    /* Extract parent path and filename */
    char parent_path[FS_MAX_PATH];
    char filename[FS_MAX_FILENAME];
    const char *last_slash = strrchr(path, '/');

    if (last_slash) {
        int parent_len = last_slash - path;
        if (parent_len == 0) {
            strcpy(parent_path, "/");
        } else {
            strncpy(parent_path, path, parent_len);
            parent_path[parent_len] = '\0';
        }
        strncpy(filename, last_slash + 1, FS_MAX_FILENAME - 1);
        filename[FS_MAX_FILENAME - 1] = '\0';
    } else {
        strcpy(parent_path, ".");
        strncpy(filename, path, FS_MAX_FILENAME - 1);
        filename[FS_MAX_FILENAME - 1] = '\0';
    }

    int parent_inode = path_to_inode(parent_path);
    if (parent_inode < 0) {
        printf("  [!] 路径不存在: %s\n", parent_path);
        return -1;
    }

    if (find_dir_entry(parent_inode, filename) > 0) {
        printf("  [!] 文件已存在: %s\n", filename);
        return -1;
    }

    int new_inode = alloc_inode(1); /* 1 = regular file */
    if (new_inode < 0) {
        printf("  [!] 没有空闲 inode\n");
        return -1;
    }

    if (add_dir_entry(parent_inode, filename, new_inode) < 0) {
        printf("  [!] 目录已满\n");
        free_inode(new_inode);
        return -1;
    }

    printf("  [✓] 创建文件: %s (inode %d)\n", filename, new_inode);
    return 0;
}

int fs_mkdir(const char *path) {
    char parent_path[FS_MAX_PATH];
    char dirname[FS_MAX_FILENAME];
    const char *last_slash = strrchr(path, '/');

    if (last_slash) {
        int parent_len = last_slash - path;
        if (parent_len == 0) {
            strcpy(parent_path, "/");
        } else {
            strncpy(parent_path, path, parent_len);
            parent_path[parent_len] = '\0';
        }
        strncpy(dirname, last_slash + 1, FS_MAX_FILENAME - 1);
        dirname[FS_MAX_FILENAME - 1] = '\0';
    } else {
        strcpy(parent_path, ".");
        strncpy(dirname, path, FS_MAX_FILENAME - 1);
        dirname[FS_MAX_FILENAME - 1] = '\0';
    }

    int parent_inode = path_to_inode(parent_path);
    if (parent_inode < 0) {
        printf("  [!] 路径不存在: %s\n", parent_path);
        return -1;
    }

    if (find_dir_entry(parent_inode, dirname) > 0) {
        printf("  [!] 已存在: %s\n", dirname);
        return -1;
    }

    int new_inode = alloc_inode(2); /* 2 = directory */
    if (new_inode < 0) {
        printf("  [!] 没有空闲 inode\n");
        return -1;
    }

    /* Create . and .. entries */
    Inode *dir = &inode_table[new_inode];
    dir->blocks[0] = alloc_block();
    if (dir->blocks[0] < 0) {
        free_inode(new_inode);
        return -1;
    }

    DirEntry entries[2];
    memset(entries, 0, sizeof(entries));
    strcpy(entries[0].name, ".");
    entries[0].inode_num = new_inode;
    strcpy(entries[1].name, "..");
    entries[1].inode_num = parent_inode;

    memcpy(disk + dir->blocks[0] * FS_BLOCK_SIZE, entries, sizeof(entries));

    if (add_dir_entry(parent_inode, dirname, new_inode) < 0) {
        free_inode(new_inode);
        return -1;
    }

    printf("  [✓] 创建目录: %s (inode %d)\n", dirname, new_inode);
    return 0;
}

int fs_ls(const char *path) {
    int inode_num = (path && path[0] != '\0') ? path_to_inode(path) : current_dir_inode;
    if (inode_num < 0) {
        printf("  [!] 路径不存在: %s\n", path);
        return -1;
    }

    Inode *dir = &inode_table[inode_num];
    if (dir->type != 2) {
        printf("  [!] 不是目录\n");
        return -1;
    }

    printf("\n  %-32s %-6s %-10s %s\n", "名称", "类型", "大小", "inode");
    printf("  ────────────────────────────────────────────────────\n");

    int entries_per_block = FS_BLOCK_SIZE / DIR_ENTRY_SIZE;
    int count = 0;

    for (int i = 0; i < FS_DIRECT_BLOCKS; i++) {
        if (dir->blocks[i] < 0) break;
        DirEntry *entries = (DirEntry *)(disk + dir->blocks[i] * FS_BLOCK_SIZE);
        for (int j = 0; j < entries_per_block; j++) {
            /* Show all valid entries (non-empty name); inode may be 0 (root ..) */
            if (entries[j].name[0] != '\0') {
                Inode *e_inode = &inode_table[entries[j].inode_num];
                const char *type_str = (e_inode->type == 2) ? "DIR" : "FILE";
                printf("  %-32s %-6s %-10d %d\n",
                       entries[j].name, type_str, e_inode->size, entries[j].inode_num);
                count++;
            }
        }
    }

    printf("  ────────────────────────────────────────────────────\n");
    printf("  共 %d 项\n\n", count);
    return 0;
}

int fs_cd(const char *path) {
    int inode_num = path_to_inode(path);
    if (inode_num < 0) {
        printf("  [!] 路径不存在: %s\n", path);
        return -1;
    }
    if (inode_table[inode_num].type != 2) {
        printf("  [!] 不是目录\n");
        return -1;
    }
    current_dir_inode = inode_num;
    return 0;
}

int fs_write(const char *path, const char *data) {
    int inode_num = path_to_inode(path);
    if (inode_num < 0) {
        printf("  [!] 文件不存在: %s\n", path);
        return -1;
    }

    Inode *file = &inode_table[inode_num];
    if (file->type != 1) {
        printf("  [!] 不是普通文件\n");
        return -1;
    }

    int data_len = strlen(data);
    int max_size = FS_DIRECT_BLOCKS * FS_BLOCK_SIZE;

    if (data_len > max_size) {
        printf("  [!] 数据过大 (最大 %d 字节)\n", max_size);
        return -1;
    }

    /* Free old blocks */
    for (int i = 0; i < FS_DIRECT_BLOCKS; i++) {
        if (file->blocks[i] >= 0) {
            free_block(file->blocks[i]);
            file->blocks[i] = -1;
        }
    }

    /* Write data */
    int remaining = data_len;
    int blk_idx = 0;
    const char *src = data;

    while (remaining > 0 && blk_idx < FS_DIRECT_BLOCKS) {
        int blk = alloc_block();
        if (blk < 0) {
            printf("  [!] 磁盘空间不足\n");
            file->size = data_len - remaining;
            return -1;
        }
        file->blocks[blk_idx] = blk;

        int to_write = (remaining < FS_BLOCK_SIZE) ? remaining : FS_BLOCK_SIZE;
        memcpy(disk + blk * FS_BLOCK_SIZE, src, to_write);
        remaining -= to_write;
        src += to_write;
        blk_idx++;
    }

    file->size = data_len;
    file->modified = time(NULL);
    printf("  [✓] 写入 %d 字节到 %s\n", data_len, path);
    return 0;
}

int fs_cat(const char *path) {
    int inode_num = path_to_inode(path);
    if (inode_num < 0) {
        printf("  [!] 文件不存在: %s\n", path);
        return -1;
    }

    Inode *file = &inode_table[inode_num];
    if (file->type != 1) {
        printf("  [!] 不是普通文件\n");
        return -1;
    }

    printf("\n  ── %s (%d bytes) ──\n", path, file->size);

    int remaining = file->size;
    for (int i = 0; i < FS_DIRECT_BLOCKS && remaining > 0; i++) {
        if (file->blocks[i] < 0) break;
        int to_read = (remaining < FS_BLOCK_SIZE) ? remaining : FS_BLOCK_SIZE;
        char *data = (char *)(disk + file->blocks[i] * FS_BLOCK_SIZE);
        printf("%.*s", to_read, data);
        remaining -= to_read;
    }
    printf("\n");
    return 0;
}

int fs_rm(const char *path) {
    char parent_path[FS_MAX_PATH];
    char filename[FS_MAX_FILENAME];
    const char *last_slash = strrchr(path, '/');

    if (last_slash) {
        int parent_len = last_slash - path;
        if (parent_len == 0) {
            strcpy(parent_path, "/");
        } else {
            strncpy(parent_path, path, parent_len);
            parent_path[parent_len] = '\0';
        }
        strncpy(filename, last_slash + 1, FS_MAX_FILENAME - 1);
        filename[FS_MAX_FILENAME - 1] = '\0';
    } else {
        strcpy(parent_path, ".");
        strncpy(filename, path, FS_MAX_FILENAME - 1);
        filename[FS_MAX_FILENAME - 1] = '\0';
    }

    int parent_inode = path_to_inode(parent_path);
    if (parent_inode < 0) {
        printf("  [!] 路径不存在\n");
        return -1;
    }

    int target = find_dir_entry(parent_inode, filename);
    if (target < 0) {
        printf("  [!] 文件不存在: %s\n", filename);
        return -1;
    }

    Inode *target_inode = &inode_table[target];
    if (target_inode->type == 2) {
        /* Check directory is empty (only . and ..) */
        int entries_per_block = FS_BLOCK_SIZE / DIR_ENTRY_SIZE;
        int entry_count = 0;
        for (int i = 0; i < FS_DIRECT_BLOCKS; i++) {
            if (target_inode->blocks[i] < 0) break;
            DirEntry *entries = (DirEntry *)(disk + target_inode->blocks[i] * FS_BLOCK_SIZE);
            for (int j = 0; j < entries_per_block; j++) {
                /* Count valid entries (non-empty name); ".." may have inode 0 (root) */
                if (entries[j].name[0] != '\0') entry_count++;
            }
        }
        if (entry_count > 2) {
            printf("  [!] 目录非空，无法删除\n");
            return -1;
        }
    }

    remove_dir_entry(parent_inode, filename);
    free_inode(target);
    printf("  [✓] 已删除: %s\n", filename);
    return 0;
}

int fs_stat(const char *path) {
    int inode_num = path_to_inode(path);
    if (inode_num < 0) {
        printf("  [!] 路径不存在: %s\n", path);
        return -1;
    }

    Inode *inode = &inode_table[inode_num];
    struct tm *ct = localtime(&inode->created);
    struct tm *mt = localtime(&inode->modified);
    char ct_buf[32], mt_buf[32];
    strftime(ct_buf, sizeof(ct_buf), "%Y-%m-%d %H:%M:%S", ct);
    strftime(mt_buf, sizeof(mt_buf), "%Y-%m-%d %H:%M:%S", mt);

    printf("\n  ── %s 元信息 ──\n", path);
    printf("  Inode:     %d\n", inode_num);
    printf("  类型:      %s\n", inode->type == 1 ? "普通文件" : (inode->type == 2 ? "目录" : "未知"));
    printf("  大小:      %d 字节\n", inode->size);
    printf("  链接数:    %d\n", inode->link_count);
    printf("  创建时间:  %s\n", ct_buf);
    printf("  修改时间:  %s\n", mt_buf);
    printf("  数据块:\n");
    for (int i = 0; i < FS_DIRECT_BLOCKS; i++) {
        if (inode->blocks[i] >= 0) {
            printf("    [%d] 块号 %d\n", i, inode->blocks[i]);
        }
    }
    printf("\n");
    return 0;
}

int fs_pwd(void) {
    /* Reconstruct path from root to CWD */
    if (current_dir_inode == sb->root_inode) {
        printf("  /\n");
        return 0;
    }

    /* Build path backwards using .. entries */
    char path_parts[64][FS_MAX_FILENAME];
    int depth = 0;
    int current = current_dir_inode;
    int root = sb->root_inode;

    while (current != root) {
        /* Find the parent */
        Inode *dir = &inode_table[current];
        if (dir->blocks[0] < 0) break;

        DirEntry *entries = (DirEntry *)(disk + dir->blocks[0] * FS_BLOCK_SIZE);
        int parent = entries[1].inode_num;

        /* Find our name in parent directory */
        Inode *pdir = &inode_table[parent];
        int found = 0;
        int entries_per_block = FS_BLOCK_SIZE / DIR_ENTRY_SIZE;
        for (int i = 0; i < FS_DIRECT_BLOCKS; i++) {
            if (pdir->blocks[i] < 0) break;
            DirEntry *p_entries = (DirEntry *)(disk + pdir->blocks[i] * FS_BLOCK_SIZE);
            for (int j = 0; j < entries_per_block; j++) {
                if (p_entries[j].inode_num == current) {
                    snprintf(path_parts[depth], FS_MAX_FILENAME, "%s", p_entries[j].name);
                    depth++;
                    found = 1;
                    break;
                }
            }
            if (found) break;
        }

        current = parent;
    }

    printf("  /");
    for (int i = depth - 1; i >= 0; i--) {
        printf("%s", path_parts[i]);
        if (i > 0) printf("/");
    }
    printf("\n");
    return 0;
}

/* Expose current directory for shell prompt */
int fs_get_cwd_inode(void) {
    return current_dir_inode;
}

int fs_get_root_inode(void) {
    return sb->root_inode;
}
