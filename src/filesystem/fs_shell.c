#include "filesystem.h"

/* Functions from fs_core.c */
extern int fs_touch(const char *path);
extern int fs_mkdir(const char *path);
extern int fs_ls(const char *path);
extern int fs_cd(const char *path);
extern int fs_write(const char *path, const char *data);
extern int fs_cat(const char *path);
extern int fs_rm(const char *path);
extern int fs_stat(const char *path);
extern int fs_pwd(void);
extern int fs_get_cwd_inode(void);
extern int fs_get_root_inode(void);

static void print_help(void) {
    printf("\n");
    printf("  ┌────────────────────────────────────────────┐\n");
    printf("  │  可用命令:                                  │\n");
    printf("  │    ls    [path]   列出目录内容              │\n");
    printf("  │    cd    <path>   切换目录                  │\n");
    printf("  │    pwd            显示当前路径              │\n");
    printf("  │    touch <name>   创建空文件                │\n");
    printf("  │    mkdir <name>   创建目录                  │\n");
    printf("  │    write  <path> <data>  写入文件           │\n");
    printf("  │    cat   <path>   查看文件                  │\n");
    printf("  │    rm    <path>   删除文件/空目录           │\n");
    printf("  │    stat  <path>   查看文件元信息             │\n");
    printf("  │    help           显示此帮助                │\n");
    printf("  │    exit           退出文件系统               │\n");
    printf("  └────────────────────────────────────────────┘\n\n");
}

void filesystem_menu(void) {
    clear_screen();
    print_header("文件系统");

    printf("  磁盘: %d 块 × %d 字节 = %d KB\n",
           FS_TOTAL_BLOCKS, FS_BLOCK_SIZE, FS_TOTAL_BLOCKS * FS_BLOCK_SIZE / 1024);
    printf("  Inode: %d 个, 直接块指针: %d 个\n",
           FS_INODE_COUNT, FS_DIRECT_BLOCKS);
    printf("  空闲块: %d / %d\n",
           FS_TOTAL_BLOCKS - (FS_BLOCK_SIZE * 1) /* rough estimate */,
           FS_TOTAL_BLOCKS);
    printf("\n  输入 'help' 查看命令列表\n\n");

    char cmd_line[512];

    while (1) {
        /* Simple prompt */
        if (fs_get_cwd_inode() == fs_get_root_inode()) {
            printf("  fs:/$ ");
        } else {
            printf("  fs:$ ");
        }
        fflush(stdout);

        if (fgets(cmd_line, sizeof(cmd_line), stdin) == NULL) break;

        /* Strip newline */
        size_t len = strlen(cmd_line);
        if (len > 0 && cmd_line[len - 1] == '\n') cmd_line[len - 1] = '\0';
        if (len == 0) continue;

        /* Parse command */
        char cmd[64] = {0};
        char arg1[256] = {0};
        char arg2[256] = {0};

        /* Simple parse: cmd arg1 arg2 */
        char *p = cmd_line;

        /* Skip leading spaces */
        while (*p == ' ') p++;

        /* Extract command */
        int i = 0;
        while (*p && *p != ' ' && i < 63) cmd[i++] = *p++;
        cmd[i] = '\0';

        /* Skip spaces */
        while (*p == ' ') p++;

        /* Extract arg1 */
        i = 0;
        while (*p && *p != ' ' && i < 255) arg1[i++] = *p++;
        arg1[i] = '\0';

        /* Skip spaces */
        while (*p == ' ') p++;

        /* Extract arg2 (rest of line) */
        i = 0;
        while (*p && i < 255) arg2[i++] = *p++;
        arg2[i] = '\0';

        /* Dispatch */
        if (strlen(cmd) == 0) {
            continue;
        } else if (strcmp(cmd, "exit") == 0) {
            break;
        } else if (strcmp(cmd, "help") == 0) {
            print_help();
        } else if (strcmp(cmd, "ls") == 0) {
            fs_ls(arg1[0] ? arg1 : NULL);
        } else if (strcmp(cmd, "cd") == 0) {
            if (!arg1[0]) {
                printf("  [!] 用法: cd <path>\n");
            } else {
                fs_cd(arg1);
            }
        } else if (strcmp(cmd, "pwd") == 0) {
            fs_pwd();
        } else if (strcmp(cmd, "touch") == 0) {
            if (!arg1[0]) {
                printf("  [!] 用法: touch <name>\n");
            } else {
                fs_touch(arg1);
            }
        } else if (strcmp(cmd, "mkdir") == 0) {
            if (!arg1[0]) {
                printf("  [!] 用法: mkdir <name>\n");
            } else {
                fs_mkdir(arg1);
            }
        } else if (strcmp(cmd, "write") == 0) {
            if (!arg1[0] || !arg2[0]) {
                printf("  [!] 用法: write <path> <data>\n");
            } else {
                fs_write(arg1, arg2);
            }
        } else if (strcmp(cmd, "cat") == 0) {
            if (!arg1[0]) {
                printf("  [!] 用法: cat <path>\n");
            } else {
                fs_cat(arg1);
            }
        } else if (strcmp(cmd, "rm") == 0) {
            if (!arg1[0]) {
                printf("  [!] 用法: rm <path>\n");
            } else {
                fs_rm(arg1);
            }
        } else if (strcmp(cmd, "stat") == 0) {
            if (!arg1[0]) {
                printf("  [!] 用法: stat <path>\n");
            } else {
                fs_stat(arg1);
            }
        } else {
            printf("  [!] 未知命令: %s (输入 help 查看帮助)\n", cmd);
        }
    }
}
