#include "common.h"
#include "scheduler.h"
#include "memory.h"
#include "sync.h"
#include "filesystem.h"

static void print_main_menu(void) {
    clear_screen();
    printf("\n");
    printf("╔══════════════════════════════════════════════════╗\n");
    printf("║       操作系统课程设计 - 主菜单                   ║\n");
    printf("╠══════════════════════════════════════════════════╣\n");
    printf("║  [1] 处理机调度模拟                               ║\n");
    printf("║  [2] 内存管理模拟                                 ║\n");
    printf("║  [3] 进程同步与并发控制                           ║\n");
    printf("║  [4] 文件系统                                     ║\n");
    printf("║  [0] 退出                                         ║\n");
    printf("╚══════════════════════════════════════════════════╝\n");
    printf("\n  请选择 [0-4]: ");
}

int main(void) {
    int choice;
    while (1) {
        print_main_menu();
        choice = get_int_input("", 0, 4);  /* prompt already in print_main_menu */

        switch (choice) {
            case 0:
                printf("\n  再见！\n");
                return 0;
            case 1:
                scheduler_menu();
                break;
            case 2: {
                /* Memory sub-menu */
                clear_screen();
                print_header("内存管理模拟");
                printf("  [1] 页面置换 (FIFO / LRU)\n");
                printf("  [2] 动态分区 (首次适应 / 最佳适应)\n");
                printf("  [0] 返回\n\n");
                int sub = get_int_input("  请选择 [0-2]: ", 0, 2);
                if (sub == 1) page_replacement_menu();
                else if (sub == 2) partition_menu();
                break;
            }
            case 3:
                sync_menu();
                break;
            case 4:
                fs_init();
                filesystem_menu();
                fs_shutdown();
                break;
            default:
                break;
        }
    }
    return 0;
}
