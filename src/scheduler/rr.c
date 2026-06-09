#include "scheduler.h"

/* ================================================================
 *  Round Robin
 *  Uses a fixed-size circular queue (max size = n).
 *  New arrivals are inserted at tail; completed processes are
 *  removed; processes that used their time slice go back to tail.
 * ================================================================ */
void run_rr(PCB procs[], int n) {
    int time_slice = get_int_input("  请输入时间片大小: ", 1, 100);

    PCB p[MAX_PROCS];
    for (int i = 0; i < n; i++) {
        p[i] = procs[i];
        p[i].remaining_time = p[i].burst_time;
        p[i].start_time = -1;
    }

    /* === Circular queue of indices into p[] === */
    int queue[MAX_PROCS];         /* holds indices 0..n-1 */
    int head = 0, tail = 0;       /* head==tail && qsize==0 → empty */
    int qsize = 0;
    int in_queue[MAX_PROCS];      /* whether process i is currently in queue */
    for (int i = 0; i < n; i++) in_queue[i] = 0;

    int completed = 0;
    int current_time = 0;
    int total_idle = 0;
    int prev_pid = -1;

    /* Find the earliest arrival */
    int first_arrival = procs[0].arrival_time;
    for (int i = 1; i < n; i++)
        if (procs[i].arrival_time < first_arrival)
            first_arrival = procs[i].arrival_time;

    /* Start the clock at the first arrival (or 0 if all arrive at 0) */
    current_time = first_arrival;

    printf("\n  ═══ 时间片轮转 (RR, q=%d) ═══\n", time_slice);
    printf("\n  [甘特图]\n  ");

    /* Helper macros for circular queue ops */
#define ENQUEUE(idx) do {                          \
    queue[tail] = (idx);                           \
    tail = (tail + 1) % MAX_PROCS;                 \
    qsize++;                                       \
    in_queue[idx] = 1;                             \
} while (0)

#define DEQUEUE()  ({                               \
    int _idx = queue[head];                        \
    head = (head + 1) % MAX_PROCS;                 \
    qsize--;                                       \
    _idx; })

    /* Add processes that have arrived at time 0 */
    for (int i = 0; i < n; i++) {
        if (p[i].arrival_time <= current_time && p[i].remaining_time > 0) {
            ENQUEUE(i);
        }
    }

    while (completed < n) {
        /* Add newly arrived processes */
        for (int i = 0; i < n; i++) {
            if (!in_queue[i] && p[i].arrival_time <= current_time
                && p[i].remaining_time > 0) {
                ENQUEUE(i);
            }
        }

        if (qsize == 0) {
            /* No process ready – advance time to next arrival */
            printf("-- ");
            int next_arrival = 999999;
            for (int i = 0; i < n; i++) {
                if (p[i].remaining_time > 0
                    && p[i].arrival_time < next_arrival)
                    next_arrival = p[i].arrival_time;
            }
            if (next_arrival > current_time) {
                total_idle += next_arrival - current_time;
                current_time = next_arrival;
            } else {
                total_idle++;
                current_time++;
            }
            prev_pid = -1;
            continue;
        }

        /* Pick the process at head */
        int idx = DEQUEUE();

        if (p[idx].start_time == -1) {
            p[idx].start_time = current_time;
        }

        /* Print Gantt only when process changes */
        if (p[idx].pid != prev_pid) {
            printf("| P%d | ", p[idx].pid);
            prev_pid = p[idx].pid;
        }

        int run_time = (p[idx].remaining_time < time_slice)
                           ? p[idx].remaining_time
                           : time_slice;
        p[idx].remaining_time -= run_time;
        current_time += run_time;

        /* Add processes that arrived during this time slice */
        for (int i = 0; i < n; i++) {
            if (!in_queue[i] && p[i].arrival_time < current_time
                && p[i].remaining_time > 0) {
                ENQUEUE(i);
            }
        }

        if (p[idx].remaining_time == 0) {
            p[idx].finish_time = current_time;
            p[idx].turnaround_time =
                p[idx].finish_time - p[idx].arrival_time;
            p[idx].waiting_time =
                p[idx].turnaround_time - p[idx].burst_time;
            p[idx].weighted_tt =
                (double)p[idx].turnaround_time / p[idx].burst_time;
            completed++;
            prev_pid = -1;
        } else {
            /* Still has work – re-enter at tail */
            ENQUEUE(idx);
        }
    }
    printf("\n");

#undef ENQUEUE
#undef DEQUEUE

    /* Compute stats */
    int last_finish = p[0].finish_time;
    for (int i = 1; i < n; i++) {
        if (p[i].finish_time > last_finish) last_finish = p[i].finish_time;
    }
    int total_time = last_finish - first_arrival;
    double cpu_util = (total_time > 0)
                          ? 100.0 * (total_time - total_idle) / total_time
                          : 100.0;

    print_pcb_stats(p, n);
    printf("  CPU 利用率: %.1f%%\n", cpu_util);
    pause_and_continue();
}
