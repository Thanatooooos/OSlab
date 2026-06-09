#include "memory.h"

/* ================================================================
 *  Page Replacement Menu
 * ================================================================ */
void page_replacement_menu(void) {
    clear_screen();
    print_header("页面置换算法");

    printf("  [1] FIFO (先进先出)\n");
    printf("  [2] LRU (最近最久未使用)\n");
    printf("  [0] 返回\n\n");

    int choice = get_int_input("  请选择 [0-2]: ", 0, 2);
    if (choice == 0) return;

    int ref_len = get_int_input("  请输入页面引用串长度 (1-64): ", 1, MAX_PAGES);
    int ref_string[MAX_PAGES];

    printf("  请输入页面引用串 (空格分隔): ");
    fflush(stdout);
    for (int i = 0; i < ref_len; i++) {
        if (scanf("%d", &ref_string[i]) != 1) {
            ref_string[i] = 0;
        }
    }
    while (getchar() != '\n'); /* clear input buffer */

    int num_frames = get_int_input("  请输入物理块数 (1-16): ", 1, MAX_FRAMES);

    if (choice == 1) {
        run_fifo_page(ref_string, ref_len, num_frames);
    } else {
        run_lru_page(ref_string, ref_len, num_frames);
    }
}

/* ================================================================
 *  FIFO Page Replacement
 * ================================================================ */
void run_fifo_page(int ref_string[], int ref_len, int num_frames) {
    int frames[MAX_FRAMES];
    int next_replace = 0;   /* FIFO pointer */
    int page_faults = 0;

    /* Initialize frames to -1 (empty) */
    for (int i = 0; i < num_frames; i++) frames[i] = -1;

    printf("\n  ═══ FIFO 页面置换 ═══\n");
    printf("  ┌──────┬──────────────────────┬────────┐\n");
    printf("  │ 页面 │ 帧状态               │ 缺页？ │\n");
    printf("  ├──────┼──────────────────────┼────────┤\n");

    for (int i = 0; i < ref_len; i++) {
        int page = ref_string[i];
        int hit = 0;

        /* Check if page is already in a frame */
        for (int j = 0; j < num_frames; j++) {
            if (frames[j] == page) {
                hit = 1;
                break;
            }
        }

        if (!hit) {
            page_faults++;
            frames[next_replace] = page;
            next_replace = (next_replace + 1) % num_frames;
        }

        /* Print row */
        printf("  │ %4d │ ", page);
        for (int j = 0; j < num_frames; j++) {
            if (frames[j] == -1)
                printf("[ ]");
            else
                printf("[%d]", frames[j]);
        }
        printf(" │ %-6s │\n", hit ? "否" : "★ 是");
        fflush(stdout);
    }

    printf("  └──────┴──────────────────────┴────────┘\n");
    printf("\n  缺页次数: %d / %d\n", page_faults, ref_len);
    printf("  缺页率:   %.1f%%\n", 100.0 * page_faults / ref_len);

    pause_and_continue();
}

/* ================================================================
 *  LRU Page Replacement
 * ================================================================ */
void run_lru_page(int ref_string[], int ref_len, int num_frames) {
    int frames[MAX_FRAMES];
    int last_used[MAX_FRAMES]; /* Timestamp of last use */
    int page_faults = 0;
    int time = 0;

    for (int i = 0; i < num_frames; i++) {
        frames[i] = -1;
        last_used[i] = -1;
    }

    printf("\n  ═══ LRU 页面置换 ═══\n");
    printf("  ┌──────┬──────────────────────┬────────┐\n");
    printf("  │ 页面 │ 帧状态               │ 缺页？ │\n");
    printf("  ├──────┼──────────────────────┼────────┤\n");

    for (int i = 0; i < ref_len; i++) {
        int page = ref_string[i];
        int hit = 0;
        time++;

        /* Check hit */
        for (int j = 0; j < num_frames; j++) {
            if (frames[j] == page) {
                hit = 1;
                last_used[j] = time;
                break;
            }
        }

        if (!hit) {
            page_faults++;

            /* Find empty frame first */
            int target = -1;
            for (int j = 0; j < num_frames; j++) {
                if (frames[j] == -1) {
                    target = j;
                    break;
                }
            }

            /* If all full, find LRU */
            if (target == -1) {
                int oldest_time = time;
                for (int j = 0; j < num_frames; j++) {
                    if (last_used[j] < oldest_time) {
                        oldest_time = last_used[j];
                        target = j;
                    }
                }
            }

            frames[target] = page;
            last_used[target] = time;
        }

        /* Print row */
        printf("  │ %4d │ ", page);
        for (int j = 0; j < num_frames; j++) {
            if (frames[j] == -1)
                printf("[ ]");
            else
                printf("[%d]", frames[j]);
        }
        printf(" │ %-6s │\n", hit ? "否" : "★ 是");
        fflush(stdout);
    }

    printf("  └──────┴──────────────────────┴────────┘\n");
    printf("\n  缺页次数: %d / %d\n", page_faults, ref_len);
    printf("  缺页率:   %.1f%%\n", 100.0 * page_faults / ref_len);

    pause_and_continue();
}
