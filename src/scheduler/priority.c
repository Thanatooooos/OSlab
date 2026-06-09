#include "scheduler.h"

/* ================================================================
 *  Priority Non-Preemptive
 * ================================================================ */
void run_prio_np(PCB procs[], int n) {
    PCB *ready_queue[MAX_PROCS];
    int rq_size = 0;
    int completed[MAX_PROCS] = {0};
    int current_time = 0;
    int total_idle = 0;
    int done = 0;

    printf("\n  ═══ 优先级调度 - 非抢占 (Priority-NP) ═══\n");
    printf("\n  [甘特图]\n  ");

    while (done < n) {
        /* Add newly arrived processes */
        for (int i = 0; i < n; i++) {
            if (!completed[i] && procs[i].arrival_time <= current_time) {
                int found = 0;
                for (int j = 0; j < rq_size; j++) {
                    if (ready_queue[j]->pid == procs[i].pid) { found = 1; break; }
                }
                if (!found) {
                    ready_queue[rq_size++] = &procs[i];
                }
            }
        }

        if (rq_size == 0) {
            printf("-- ");
            int next_arrival = 999999;
            for (int i = 0; i < n; i++) {
                if (!completed[i] && procs[i].arrival_time < next_arrival)
                    next_arrival = procs[i].arrival_time;
            }
            total_idle += next_arrival - current_time;
            current_time = next_arrival;
            continue;
        }

        /* Find highest priority (smallest number) */
        int best = 0;
        for (int i = 1; i < rq_size; i++) {
            if (ready_queue[i]->priority < ready_queue[best]->priority) {
                best = i;
            }
        }

        PCB *p = ready_queue[best];
        p->start_time = current_time;
        p->finish_time = current_time + p->burst_time;
        p->turnaround_time = p->finish_time - p->arrival_time;
        p->waiting_time = p->turnaround_time - p->burst_time;
        p->weighted_tt = (double)p->turnaround_time / p->burst_time;

        printf("| P%d(p=%d) | ", p->pid, p->priority);
        current_time = p->finish_time;
        completed[p->pid - 1] = 1;

        /* Remove from queue */
        for (int i = best; i < rq_size - 1; i++) {
            ready_queue[i] = ready_queue[i + 1];
        }
        rq_size--;
        done++;
    }
    printf("\n");

    int first_arrival = procs[0].arrival_time;
    for (int i = 1; i < n; i++) {
        if (procs[i].arrival_time < first_arrival) first_arrival = procs[i].arrival_time;
    }
    int last_finish = procs[0].finish_time;
    for (int i = 1; i < n; i++) {
        if (procs[i].finish_time > last_finish) last_finish = procs[i].finish_time;
    }
    int total_time = last_finish - first_arrival;
    double cpu_util = (total_time > 0) ? 100.0 * (total_time - total_idle) / total_time : 100.0;

    print_pcb_stats(procs, n);
    printf("  CPU 利用率: %.1f%%\n", cpu_util);
    pause_and_continue();
}

/* ================================================================
 *  Priority Preemptive
 * ================================================================ */
void run_prio_p(PCB procs[], int n) {
    int completed = 0;
    int current_time = 0;
    int total_idle = 0;
    int prev_pid = -1;

    PCB p[MAX_PROCS];
    for (int i = 0; i < n; i++) {
        p[i] = procs[i];
        p[i].remaining_time = p[i].burst_time;
        p[i].start_time = -1;
    }

    printf("\n  ═══ 优先级调度 - 抢占 (Priority-P) ═══\n");
    printf("\n  [甘特图]\n  ");

    while (completed < n) {
        /* Find arrived process with highest priority (smallest priority number) */
        int chosen = -1;
        int best_priority = 999999;

        for (int i = 0; i < n; i++) {
            if (p[i].remaining_time > 0 && p[i].arrival_time <= current_time) {
                if (p[i].priority < best_priority) {
                    best_priority = p[i].priority;
                    chosen = i;
                }
            }
        }

        if (chosen == -1) {
            printf("-- ");
            total_idle++;
            current_time++;
            prev_pid = -1;
            continue;
        }

        if (p[chosen].pid != prev_pid) {
            printf("| P%d(p=%d) | ", p[chosen].pid, p[chosen].priority);
            prev_pid = p[chosen].pid;
        }

        if (p[chosen].start_time == -1) {
            p[chosen].start_time = current_time;
        }

        p[chosen].remaining_time--;
        current_time++;

        if (p[chosen].remaining_time == 0) {
            p[chosen].finish_time = current_time;
            p[chosen].turnaround_time = p[chosen].finish_time - p[chosen].arrival_time;
            p[chosen].waiting_time = p[chosen].turnaround_time - p[chosen].burst_time;
            p[chosen].weighted_tt = (double)p[chosen].turnaround_time / p[chosen].burst_time;
            completed++;
            prev_pid = -1;
        }
    }
    printf("\n");

    int first_arrival = p[0].arrival_time;
    for (int i = 1; i < n; i++) {
        if (p[i].arrival_time < first_arrival) first_arrival = p[i].arrival_time;
    }
    int last_finish = p[0].finish_time;
    for (int i = 1; i < n; i++) {
        if (p[i].finish_time > last_finish) last_finish = p[i].finish_time;
    }
    int total_time = last_finish - first_arrival;
    double cpu_util = (total_time > 0) ? 100.0 * (total_time - total_idle) / total_time : 100.0;

    print_pcb_stats(p, n);
    printf("  CPU 利用率: %.1f%%\n", cpu_util);
    pause_and_continue();
}
