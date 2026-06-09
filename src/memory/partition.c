#include "memory.h"

/* ================================================================
 *  Dynamic Partition — Shared State
 * ================================================================ */

/* Memory block states */
#define BLOCK_FREE -1
#define PART_MAX_PROCS 20

typedef struct {
    int memory[MEMORY_SIZE];  /* -1 = free, >= 0 = process ID */
    int proc_sizes[PART_MAX_PROCS];
    int proc_addrs[PART_MAX_PROCS];
    int proc_count;
} MemState;

static void init_memory(MemState *m) {
    for (int i = 0; i < MEMORY_SIZE; i++) m->memory[i] = BLOCK_FREE;
    m->proc_count = 0;
}

static void print_memory_map(MemState *m) {
    printf("\n  [内存布局]  总大小: %d 单位\n", MEMORY_SIZE);

    /* Compact ASCII bar (max 80 columns) */
    printf("  ");
    int scale = (MEMORY_SIZE > 80) ? (MEMORY_SIZE / 80 + 1) : 1;

    for (int pos = 0; pos < MEMORY_SIZE; pos += scale) {
        int val = m->memory[pos];
        if (val == BLOCK_FREE)
            printf("·");
        else
            printf("█");
    }
    printf("\n");

    /* Annotate allocated blocks */
    printf("\n  已分配块:\n");
    int i = 0;
    int found = 0;
    while (i < MEMORY_SIZE) {
        if (m->memory[i] != BLOCK_FREE) {
            int pid = m->memory[i];
            int start = i;
            while (i < MEMORY_SIZE && m->memory[i] == pid) i++;
            printf("    P%d: [%d, %d)  %d 单位\n", pid, start, i, i - start);
            found = 1;
        } else {
            i++;
        }
    }
    if (!found) printf("    (无)\n");
}

static double calc_external_frag(MemState *m) {
    int total_free = 0;
    int max_free_block = 0;
    int current_free = 0;

    for (int i = 0; i < MEMORY_SIZE; i++) {
        if (m->memory[i] == BLOCK_FREE) {
            current_free++;
            total_free++;
            if (current_free > max_free_block) max_free_block = current_free;
        } else {
            current_free = 0;
        }
    }
    if (total_free == 0) return 0.0;
    return 100.0 * (total_free - max_free_block) / total_free;
}

static int count_free_blocks(MemState *m) {
    int count = 0;
    int in_free = 0;
    for (int i = 0; i < MEMORY_SIZE; i++) {
        if (m->memory[i] == BLOCK_FREE && !in_free) {
            count++;
            in_free = 1;
        } else if (m->memory[i] != BLOCK_FREE) {
            in_free = 0;
        }
    }
    return count;
}

/* ================================================================
 *  First Fit
 * ================================================================ */

typedef struct {
    int start;
    int size;
} FreeBlockInfo;

static void run_partition_allocator(int use_best_fit) {
    MemState m;
    init_memory(&m);

    const char *algo_name = use_best_fit ? "最佳适应 (BF)" : "首次适应 (FF)";
    printf("\n  ═══ 动态分区分配: %s ═══\n", algo_name);

    while (1) {
        print_memory_map(&m);
        printf("\n  外部碎片率: %.1f%%  |  空闲块数: %d\n",
               calc_external_frag(&m), count_free_blocks(&m));
        printf("\n  [1] 分配内存\n");
        printf("  [2] 释放内存\n");
        printf("  [0] 返回\n");

        int op = get_int_input("\n  请选择: ", 0, 2);

        if (op == 0) break;

        if (op == 1) {
            if (m.proc_count >= PART_MAX_PROCS) {
                printf("  [!] 进程数已达上限\n");
                continue;
            }

            int pid = get_int_input("  新进程 ID: ", 1, 999);
            int size = get_int_input("  需要内存大小: ", 1, MEMORY_SIZE);

            /* Find all free blocks */
            FreeBlockInfo free_blocks[MEMORY_SIZE];
            int fb_count = 0;
            int i = 0;
            while (i < MEMORY_SIZE) {
                if (m.memory[i] == BLOCK_FREE) {
                    int start = i;
                    while (i < MEMORY_SIZE && m.memory[i] == BLOCK_FREE) i++;
                    free_blocks[fb_count].start = start;
                    free_blocks[fb_count].size = i - start;
                    fb_count++;
                } else {
                    i++;
                }
            }

            /* Choose block based on algorithm */
            int chosen = -1;
            if (use_best_fit) {
                int best_size = MEMORY_SIZE + 1;
                for (int b = 0; b < fb_count; b++) {
                    if (free_blocks[b].size >= size && free_blocks[b].size < best_size) {
                        best_size = free_blocks[b].size;
                        chosen = b;
                    }
                }
            } else {
                /* First Fit */
                for (int b = 0; b < fb_count; b++) {
                    if (free_blocks[b].size >= size) {
                        chosen = b;
                        break;
                    }
                }
            }

            if (chosen == -1) {
                printf("  [!] 分配失败：没有足够大的连续空闲块\n");
                continue;
            }

            /* Allocate */
            int addr = free_blocks[chosen].start;
            for (int k = addr; k < addr + size; k++) {
                m.memory[k] = pid;
            }

            m.proc_sizes[m.proc_count] = size;
            m.proc_addrs[m.proc_count] = addr;
            m.proc_count++;

            printf("  [✓] 已为 P%d 分配 %d 单位 (起始地址 %d)\n", pid, size, addr);

        } else if (op == 2) {
            int pid = get_int_input("  要释放的进程 ID: ", 1, 999);

            int found = 0;
            for (int i = 0; i < MEMORY_SIZE; i++) {
                if (m.memory[i] == pid) {
                    m.memory[i] = BLOCK_FREE;
                    found = 1;
                }
            }

            if (found) {
                printf("  [✓] P%d 已释放\n", pid);
            } else {
                printf("  [!] 未找到 P%d\n", pid);
            }
        }
    }
}

/* ================================================================
 *  Menu
 * ================================================================ */
void partition_menu(void) {
    clear_screen();
    print_header("动态分区分配");

    printf("  [1] 首次适应 (First Fit)\n");
    printf("  [2] 最佳适应 (Best Fit)\n");
    printf("  [0] 返回\n\n");

    int choice = get_int_input("  请选择 [0-2]: ", 0, 2);
    if (choice == 0) return;

    run_partition_allocator(choice == 2);
}

void run_first_fit(void) {
    run_partition_allocator(0);
}

void run_best_fit(void) {
    run_partition_allocator(1);
}
