#include <stdio.h>

#define MAX_PROCS 50
#define MAX_SLOTS 500

typedef struct {
    int pid;
    int burst_time;
    int remaining_time;
    int security_level; // 0 = trusted, 1 = untrusted
    int mem_need;
    int waiting_time;
    int turnaround_time;
    int completion_time;
} Process;

typedef struct {
    int pid;
    int start_time;
    int end_time;
} Slot;

/* ---------- Helper: print basic results ---------- */

void print_results(const char *title, Process procs[], int n) {
    printf("\n=== %s ===\n", title);
    double total_wt = 0, total_tat = 0;

    printf("PID\tBT\tWT\tTAT\tCOMP\n");
    for (int i = 0; i < n; i++) {
        printf("%d\t%d\t%d\t%d\t%d\n",
               procs[i].pid,
               procs[i].burst_time,
               procs[i].waiting_time,
               procs[i].turnaround_time,
               procs[i].completion_time);
        total_wt  += procs[i].waiting_time;
        total_tat += procs[i].turnaround_time;
    }
    printf("Avg WT  = %.2f\n", total_wt / n);
    printf("Avg TAT = %.2f\n", total_tat / n);
}

/* ---------- Baseline Round Robin ---------- */

void round_robin(Process procs[], int n, int time_quantum) {
    Process p[MAX_PROCS];
    Slot gantt[MAX_SLOTS];
    int slot_count = 0;

    // copy processes
    for (int i = 0; i < n; i++) {
        p[i] = procs[i];
        p[i].remaining_time = p[i].burst_time;
    }

    int time = 0;
    int done;
    do {
        done = 1;
        for (int i = 0; i < n; i++) {
            if (p[i].remaining_time > 0) {
                done = 0;
                int exec = (p[i].remaining_time > time_quantum)
                           ? time_quantum : p[i].remaining_time;

                // record gantt slot
                gantt[slot_count].pid = p[i].pid;
                gantt[slot_count].start_time = time;
                time += exec;
                gantt[slot_count].end_time = time;
                slot_count++;

                p[i].remaining_time -= exec;

                if (p[i].remaining_time == 0) {
                    p[i].completion_time = time;
                }
            }
        }
    } while (!done);

    // compute WT and TAT
    for (int i = 0; i < n; i++) {
        p[i].turnaround_time = p[i].completion_time; // arrival = 0
        p[i].waiting_time = p[i].turnaround_time - p[i].burst_time;
    }

    // print gantt
    printf("\n[Gantt Chart - RR]\n");
    for (int i = 0; i < slot_count; i++) {
        printf("| P%d (%d-%d) ", gantt[i].pid,
               gantt[i].start_time,
               gantt[i].end_time);
    }
    printf("|\n");

    print_results("Round Robin", p, n);
}

/* ---------- Secure Round Robin ---------- */

void secure_rr(Process procs[], int n,
               int base_quantum,
               int mem_limit,
               double untrusted_cpu_limit) {
    Process p[MAX_PROCS];
    Slot gantt[MAX_SLOTS];
    int slot_count = 0;

    for (int i = 0; i < n; i++) {
        p[i] = procs[i];
        p[i].remaining_time = p[i].burst_time;
    }

    int time = 0;
    int done;
    int total_cpu_time_trusted = 0;
    int total_cpu_time_untrusted = 0;

    int total_mem_used = 0;
    for (int i = 0; i < n; i++) {
        total_mem_used += p[i].mem_need; // very rough model
    }

    do {
        done = 1;

        // Pass 1: run trusted processes first
        for (int i = 0; i < n; i++) {
            if (p[i].remaining_time > 0 && p[i].security_level == 0) {
                done = 0;

                int tq = base_quantum;
                int exec = (p[i].remaining_time > tq) ? tq : p[i].remaining_time;

                gantt[slot_count].pid = p[i].pid;
                gantt[slot_count].start_time = time;
                time += exec;
                gantt[slot_count].end_time = time;
                slot_count++;

                p[i].remaining_time -= exec;
                total_cpu_time_trusted += exec;

                if (p[i].remaining_time == 0) {
                    p[i].completion_time = time;
                }
            }
        }

        // Pass 2: run untrusted processes with limits
        for (int i = 0; i < n; i++) {
            if (p[i].remaining_time > 0 && p[i].security_level == 1) {
                done = 0;

                double total_cpu = total_cpu_time_trusted + total_cpu_time_untrusted;
                double current_untrusted_ratio =
                    (total_cpu == 0) ? 0.0 :
                    ((double)total_cpu_time_untrusted / total_cpu);

                // Check CPU share limit
                if (current_untrusted_ratio > untrusted_cpu_limit) {
                    // skip this untrusted process in this round
                    continue;
                }

                // Check memory limit: if mem_limit exceeded, throttle untrusted
                if (total_mem_used > mem_limit) {
                    continue;
                }

                int tq = base_quantum / 2; // smaller quantum for untrusted
                if (tq <= 0) tq = 1;

                int exec = (p[i].remaining_time > tq) ? tq : p[i].remaining_time;

                gantt[slot_count].pid = p[i].pid;
                gantt[slot_count].start_time = time;
                time += exec;
                gantt[slot_count].end_time = time;
                slot_count++;

                p[i].remaining_time -= exec;
                total_cpu_time_untrusted += exec;

                if (p[i].remaining_time == 0) {
                    p[i].completion_time = time;
                }
            }
        }

    } while (!done);

    // compute WT and TAT
    for (int i = 0; i < n; i++) {
        p[i].turnaround_time = p[i].completion_time;
        p[i].waiting_time = p[i].turnaround_time - p[i].burst_time;
    }

    // print gantt
    printf("\n[Gantt Chart - Secure RR]\n");
    for (int i = 0; i < slot_count; i++) {
        printf("| P%d (%d-%d) ", gantt[i].pid,
               gantt[i].start_time,
               gantt[i].end_time);
    }
    printf("|\n");

    print_results("Secure Round Robin", p, n);
}

/* ---------- Main: small demo ---------- */

int main(void) {
    int n = 4;
    Process procs[4] = {
        {1, 10, 10, 0, 200, 0, 0, 0}, // trusted
        {2, 15, 15, 1, 400, 0, 0, 0}, // untrusted
        {3, 20, 20, 1, 300, 0, 0, 0}, // untrusted
        {4,  5,  5, 0, 100, 0, 0, 0}  // trusted
    };

    int base_quantum = 4;
    int mem_limit = 800;
    double untrusted_cpu_limit = 0.4;

    round_robin(procs, n, base_quantum);
    secure_rr(procs, n, base_quantum, mem_limit, untrusted_cpu_limit);

    return 0;
}
