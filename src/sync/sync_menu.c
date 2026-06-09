#include "sync.h"

void sync_menu(void) {
    while (1) {
        clear_screen();
        print_header("进程同步与并发控制");

        printf("  [1] 生产者—消费者问题\n");
        printf("  [2] 读者—写者问题\n");
        printf("  [3] 哲学家进餐问题\n");
        printf("  [0] 返回\n\n");

        int choice = get_int_input("  请选择 [0-3]: ", 0, 3);

        switch (choice) {
            case 0: return;
            case 1: run_producer_consumer(); break;
            case 2: run_reader_writer(); break;
            case 3: run_dining_philosophers(); break;
        }
    }
}
