#include "scheduler.h"

/* Placeholder — will be filled in Phase 2 */
void scheduler_menu(void) {
    print_header("处理机调度模拟");
    printf("  [1] 先来先服务 (FCFS)\n");
    printf("  [2] 短作业优先 - 非抢占 (SJF-NP)\n");
    printf("  [3] 最短剩余时间优先 (SRTF)\n");
    printf("  [4] 时间片轮转 (RR)\n");
    printf("  [5] 优先级调度 - 非抢占 (Priority-NP)\n");
    printf("  [6] 优先级调度 - 抢占 (Priority-P)\n");
    printf("  [0] 返回\n\n");

    int choice = get_int_input("  请选择 [0-6]: ", 0, 6);
    if (choice == 0) return;

    PCB procs[MAX_PROCS];
    int n = input_processes(procs, (SchedAlgo)(choice - 1));
    if (n <= 0) return;

    switch (choice) {
        case 1: run_fcfs(procs, n); break;
        case 2: run_sjf_np(procs, n); break;
        case 3: run_srtf(procs, n); break;
        case 4: run_rr(procs, n); break;
        case 5: run_prio_np(procs, n); break;
        case 6: run_prio_p(procs, n); break;
    }
}

int input_processes(PCB procs[], SchedAlgo algo) {
    int n = get_int_input("  请输入进程数量 (1-20): ", 1, MAX_PROCS);
    printf("\n");
    for (int i = 0; i < n; i++) {
        printf("  ── 进程 P%d ──\n", i + 1);
        procs[i].pid = i + 1;
        procs[i].arrival_time = get_int_input("    到达时间: ", 0, 999);
        procs[i].burst_time = get_int_input("    CPU时间:  ", 1, 999);
        procs[i].remaining_time = procs[i].burst_time;
        procs[i].start_time = -1;
        procs[i].finish_time = 0;
        procs[i].turnaround_time = 0;
        procs[i].waiting_time = 0;
        procs[i].weighted_tt = 0.0;
        procs[i].state = STATE_READY;

        if (algo == ALGO_PRIO_NP || algo == ALGO_PRIO_P) {
            procs[i].priority = get_int_input("    优先级 (越小越高): ", 0, 99);
        } else {
            procs[i].priority = 0;
        }
    }
    return n;
}
