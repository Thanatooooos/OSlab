#include "common.h"

/* ================================================================
 *  Screen & UI Utilities
 * ================================================================ */

void clear_screen(void) {
    printf("\033[2J\033[H");
    fflush(stdout);
}

void print_header(const char *title) {
    printf("\n");
    printf("╔══════════════════════════════════════════════════╗\n");
    printf("║  %-46s ║\n", title);
    printf("╚══════════════════════════════════════════════════╝\n");
    printf("\n");
}

void print_separator(void) {
    printf("──────────────────────────────────────────────────\n");
}

void pause_and_continue(void) {
    printf("\n按 Enter 键继续...");
    fflush(stdout);
    while (getchar() != '\n');
}

/* ================================================================
 *  Input Helpers
 * ================================================================ */

int get_int_input(const char *prompt, int min, int max) {
    int val;
    char buf[64];
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        if (fgets(buf, sizeof(buf), stdin) == NULL) continue;
        if (sscanf(buf, "%d", &val) == 1) {
            if (val >= min && val <= max) return val;
            printf("  [!] 请输入 %d ~ %d 之间的整数\n", min, max);
        } else {
            printf("  [!] 输入无效，请重新输入\n");
        }
    }
}

void get_string_input(const char *prompt, char *buf, int max_len) {
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, max_len, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    /* Strip trailing newline */
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    }
}

/* ================================================================
 *  Statistics Utilities
 * ================================================================ */

void print_pcb_stats(PCB procs[], int n) {
    printf("\n┌──────┬──────────┬───────────┬──────────┬──────────┬──────────┬──────────┬──────────────┐\n");
    printf("│ %-4s │ %-8s │ %-9s │ %-8s │ %-8s │ %-8s │ %-8s │ %-12s │\n",
           "PID", "到达", "CPU时间", "开始", "完成", "周转", "等待", "带权周转");
    printf("├──────┼──────────┼───────────┼──────────┼──────────┼──────────┼──────────┼──────────────┤\n");
    for (int i = 0; i < n; i++) {
        printf("│ %4d │ %8d │ %9d │ %8d │ %8d │ %8d │ %8d │ %12.2f │\n",
               procs[i].pid,
               procs[i].arrival_time,
               procs[i].burst_time,
               procs[i].start_time,
               procs[i].finish_time,
               procs[i].turnaround_time,
               procs[i].waiting_time,
               procs[i].weighted_tt);
    }
    printf("└──────┴──────────┴───────────┴──────────┴──────────┴──────────┴──────────┴──────────────┘\n");

    printf("\n  平均周转时间:     %.2f\n", calc_avg_turnaround(procs, n));
    printf("  平均等待时间:     %.2f\n", calc_avg_waiting(procs, n));
    printf("  平均带权周转时间: %.2f\n", calc_avg_weighted_tt(procs, n));
}

double calc_avg_turnaround(PCB procs[], int n) {
    if (n == 0) return 0.0;
    double sum = 0;
    for (int i = 0; i < n; i++) sum += procs[i].turnaround_time;
    return sum / n;
}

double calc_avg_waiting(PCB procs[], int n) {
    if (n == 0) return 0.0;
    double sum = 0;
    for (int i = 0; i < n; i++) sum += procs[i].waiting_time;
    return sum / n;
}

double calc_avg_weighted_tt(PCB procs[], int n) {
    if (n == 0) return 0.0;
    double sum = 0;
    for (int i = 0; i < n; i++) sum += procs[i].weighted_tt;
    return sum / n;
}

/* ================================================================
 *  Sorting Helpers
 * ================================================================ */

static void swap_pcb(PCB *a, PCB *b) {
    PCB tmp = *a;
    *a = *b;
    *b = tmp;
}

void sort_by_arrival(PCB procs[], int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (procs[j].arrival_time > procs[j + 1].arrival_time) {
                swap_pcb(&procs[j], &procs[j + 1]);
            }
        }
    }
}

void sort_by_burst(PCB procs[], int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (procs[j].burst_time > procs[j + 1].burst_time) {
                swap_pcb(&procs[j], &procs[j + 1]);
            }
        }
    }
}

void sort_by_priority(PCB procs[], int n) {
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (procs[j].priority > procs[j + 1].priority) {
                swap_pcb(&procs[j], &procs[j + 1]);
            }
        }
    }
}
