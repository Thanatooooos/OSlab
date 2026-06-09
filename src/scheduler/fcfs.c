#include "scheduler.h"

void run_fcfs(PCB procs[], int n) {
    sort_by_arrival(procs, n);

    int current_time = 0;
    int completed = 0;
    int total_idle = 0;

    printf("\n  ═══ 先来先服务 (FCFS) 调度 ═══\n");
    printf("\n  [甘特图]\n  ");

    for (int i = 0; i < n; i++) {
        if (current_time < procs[i].arrival_time) {
            total_idle += procs[i].arrival_time - current_time;
            printf("-- ");
            current_time = procs[i].arrival_time;
        }

        procs[i].start_time = current_time;
        procs[i].finish_time = current_time + procs[i].burst_time;
        procs[i].turnaround_time = procs[i].finish_time - procs[i].arrival_time;
        procs[i].waiting_time = procs[i].turnaround_time - procs[i].burst_time;
        procs[i].weighted_tt = (double)procs[i].turnaround_time / procs[i].burst_time;

        printf("| P%d | ", procs[i].pid);
        current_time = procs[i].finish_time;
        completed++;
    }
    printf("\n");

    /* Timeline */
    current_time = (procs[0].arrival_time < procs[0].start_time) ? procs[0].arrival_time : 0;
    printf("  %d", current_time);
    for (int i = 0; i < n; i++) {
        if (i == 0 && procs[i].arrival_time > 0) {
            printf("      %d", procs[i].arrival_time);
        }
        printf("       %d", procs[i].finish_time);
    }
    printf("\n");

    int total_time = procs[n-1].finish_time - procs[0].arrival_time;
    double cpu_util = (total_time > 0) ? 100.0 * (total_time - total_idle) / total_time : 100.0;

    print_pcb_stats(procs, n);
    printf("  CPU 利用率: %.1f%%\n", cpu_util);

    pause_and_continue();
}
