#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "scheduler.h"

#define READY 0
#define BLOCKED 1
#define DONE 2
#define NEW 3
#define RUNNING 4
int scheduler_csv_mode = 0;
int load_workload(const char *filename,
                  Process processes[],
                  int *count)
{
    FILE *file = fopen(filename, "r");

    if (file == NULL) {
        perror("Cannot open workload");
        return -1;
    }

    char line[512];
    *count = 0;
    int line_number = 0;

    while (fgets(line, sizeof(line), file)) {
        line_number++;

        char *p = line;
        while (isspace((unsigned char)*p))
            p++;

        if (*p == '\0' || *p == '#')
            continue;

        if (*count >= MAX_PROCESSES) {
            fprintf(stderr, "Too many processes\n");
            fclose(file);
            return -1;
        }

        Process proc = {0};
        char *token = strtok(p, " \t\r\n");

        if (!token || strlen(token) >= MAX_PID_LENGTH)
            goto invalid;

        strcpy(proc.pid, token);

        token = strtok(NULL, " \t\r\n");
        if (!token) goto invalid;
        proc.arrival = atoi(token);

        token = strtok(NULL, " \t\r\n");
        if (!token) goto invalid;
        proc.priority = atoi(token);
        proc.original_priority = proc.priority;
        proc.current_priority = proc.priority;

        while ((token = strtok(NULL, " \t\r\n")) != NULL) {
            if (proc.burst_count >= MAX_BURSTS)
                goto invalid;

            int burst = atoi(token);

            if (burst <= 0)
                goto invalid;

            proc.bursts[proc.burst_count++] = burst;
        }

        if (proc.arrival < 0 ||
            proc.burst_count == 0 ||
            proc.burst_count % 2 == 0)
            goto invalid;

        proc.first_start = -1;
        proc.response = -1;
        proc.ready_since = proc.arrival;
        proc.state = NEW;
        proc.ready_wait_total = 0;

        processes[(*count)++] = proc;
    }

    fclose(file);

    return (*count > 0) ? 0 : -1;

invalid:
    fprintf(stderr, "Invalid workload at line %d\n", line_number);
    fclose(file);
    return -1;
}

int run_fcfs(const char *filename)
{
    Process processes[MAX_PROCESSES];
    int count = 0;

    if (load_workload(filename, processes, &count) != 0)
        return 1;

    int time = 0;
    int completed = 0;

    if (!scheduler_csv_mode) {
    printf("\nFCFS CPU Scheduling\n");
    printf("Gantt Chart:\n");
}
    while (completed < count) {

        /* Move arrived and unblocked processes to READY */
        for (int i = 0; i < count; i++) {
            Process *p = &processes[i];

            if ((p->state == NEW || p->state == BLOCKED) &&
                p->ready_since <= time) {
                p->state = READY;
            }
        }

        /* Select earliest process in the READY queue */
        int selected = -1;

    
    for (int i = 0; i < count; i++) {
            Process *p = &processes[i];

            if (p->state != READY)
                continue;

            if (selected == -1 ||
                p->ready_since < processes[selected].ready_since) {
                selected = i;
            }
        }

        /* CPU idle: jump to the next arrival or I/O completion */
        if (selected == -1) {
            int next_time = -1;

            for (int i = 0; i < count; i++) {
                Process *p = &processes[i];

                if (p->state == NEW || p->state == BLOCKED) {
                    if (next_time == -1 ||
                        p->ready_since < next_time) {
                        next_time = p->ready_since;
                    }
                }
            }

            if (next_time == -1)
                break;

            printf("| IDLE %d-%d ", time, next_time);
            time = next_time;
            continue;
        }

        Process *p = &processes[selected];

        /* Account for time spent waiting in READY */
        p->waiting += time - p->ready_since;

        int burst = p->bursts[p->current_burst];

        if (p->first_start == -1) {
            p->first_start = time;
            p->response = time - p->arrival;
        }

        printf("| %s %d-%d ", p->pid, time, time + burst);

        time += burst;
        p->current_burst++;

        /* Check whether the process has finished */
        if (p->current_burst >= p->burst_count) {
            p->completion = time;
            p->turnaround = time - p->arrival;
            p->state = DONE;
            completed++;
        } else {
            /* Move process to BLOCKED during its I/O burst */
            int io = p->bursts[p->current_burst++];

            p->ready_since = time + io;
            p->state = BLOCKED;
        }
    }

    printf("|\n\n");

    printf("PID\tArrival\tCompletion\tTurnaround\tWaiting\tResponse\n");

    for (int i = 0; i < count; i++) {
        Process *p = &processes[i];

        printf("%s\t%d\t%d\t\t%d\t\t%d\t%d\n",
               p->pid,
               p->arrival,
               p->completion,
               p->turnaround,
               p->waiting,
               p->response);
    }

    printf("\nCSV Output:\n");
    printf("pid,arrival,completion,turnaround,waiting,response\n");

    for (int i = 0; i < count; i++) {
        Process *p = &processes[i];

        printf("%s,%d,%d,%d,%d,%d\n",
               p->pid,
               p->arrival,
               p->completion,
               p->turnaround,
               p->waiting,
               p->response);
    }

    return 0;
}

int run_sjf(const char *filename)
{
    Process processes[MAX_PROCESSES];
    int count = 0;

    if (load_workload(filename, processes, &count) != 0)
        return 1;

    int time = 0;
    int completed = 0;

    printf("\nSJF CPU Scheduling (Non-preemptive)\n");
    printf("Gantt Chart:\n");

    while (completed < count) {

        for (int i = 0; i < count; i++) {
            Process *p = &processes[i];

            if ((p->state == 3 || p->state == 1) &&
                p->ready_since <= time) {
                p->state = 0;
            }
        }

        int selected = -1;

        for (int i = 0; i < count; i++) {
            Process *p = &processes[i];

            if (p->state != 0)
                continue;

            if (selected == -1 ||
                p->bursts[p->current_burst] <
                processes[selected].bursts[
                    processes[selected].current_burst]) {
                selected = i;
            }
        }

        if (selected == -1) {
            int next_time = -1;

            for (int i = 0; i < count; i++) {
                Process *p = &processes[i];

                if (p->state == 1 || p->state == 3) {
                    if (next_time == -1 ||
                        p->ready_since < next_time)
                        next_time = p->ready_since;
                }
            }

            if (next_time == -1)
                break;

            printf("| IDLE %d-%d ", time, next_time);
            time = next_time;
            continue;
        }

        Process *p = &processes[selected];

        p->waiting += time - p->ready_since;

        int burst = p->bursts[p->current_burst];

        if (p->first_start == -1) {
            p->first_start = time;
            p->response = time - p->arrival;
        }

        printf("| %s %d-%d ", p->pid, time, time + burst);

        time += burst;
        p->current_burst++;

        if (p->current_burst >= p->burst_count) {
            p->completion = time;
            p->turnaround = time - p->arrival;
            p->state = 2;
            completed++;
        } else {
            int io = p->bursts[p->current_burst++];

            p->ready_since = time + io;
            p->state = 1;
        }
    }

    printf("|\n\n");

    printf("PID\tArrival\tCompletion\tTurnaround\tWaiting\tResponse\n");

    for (int i = 0; i < count; i++) {
        Process *p = &processes[i];

        printf("%s\t%d\t%d\t\t%d\t\t%d\t%d\n",
               p->pid, p->arrival, p->completion,
               p->turnaround, p->waiting, p->response);
    }

    return 0;
}


int run_srtf(const char *filename)
{
    Process processes[MAX_PROCESSES];
    int count = 0;

    if (load_workload(filename, processes, &count) != 0)
        return 1;

    int time = 0;
    int completed = 0;
    int current = -1;
    int segment_start = 0;

    printf("\nSRTF CPU Scheduling (Preemptive)\n");
    printf("Gantt Chart:\n");

    while (completed < count) {

        /* Make arrived and unblocked processes READY */
        for (int i = 0; i < count; i++) {
            Process *p = &processes[i];

            if ((p->state == 3 || p->state == 1) &&
                p->ready_since <= time) {
                p->state = 0;
            }
        }

        /* Select process with shortest remaining CPU burst */
        int selected = -1;

        for (int i = 0; i < count; i++) {
            Process *p = &processes[i];

            if (p->state != 0)
                continue;

            int remaining_time =
                p->bursts[p->current_burst] - p->remaining;

            if (selected == -1 ||
                remaining_time <
                processes[selected].bursts[
                    processes[selected].current_burst] -
                processes[selected].remaining) {
                selected = i;
            }
        }

        /* Handle CPU idle time */
        if (selected == -1) {

            if (current != -1) {
                printf("| %s %d-%d ",
                       processes[current].pid,
                       segment_start, time);
                current = -1;
            }

            int next_time = -1;

            for (int i = 0; i < count; i++) {
                Process *p = &processes[i];

                if (p->state == 1 || p->state == 3) {
                    if (next_time == -1 ||
                        p->ready_since < next_time)
                        next_time = p->ready_since;
                }
            }

            if (next_time == -1)
                break;

            printf("| IDLE %d-%d ", time, next_time);
            time = next_time;
            continue;
        }

        /* Close previous Gantt segment on preemption */
        if (current != selected) {
            if (current != -1) {
                printf("| %s %d-%d ",
                       processes[current].pid,
                       segment_start, time);
            }

            current = selected;
            segment_start = time;
        }

        /* Account for READY queue waiting time */
        for (int i = 0; i < count; i++) {
            if (processes[i].state == 0 && i != selected)
                processes[i].waiting++;
        }

        Process *p = &processes[selected];

        if (p->first_start == -1) {
            p->first_start = time;
            p->response = time - p->arrival;
        }

        /* Execute one CPU time unit */
        p->remaining++;
        time++;

        /* Check CPU burst completion */
        if (p->remaining >= p->bursts[p->current_burst]) {

            p->current_burst++;
            p->remaining = 0;

            if (p->current_burst >= p->burst_count) {
                p->completion = time;
                p->turnaround = time - p->arrival;
                p->state = 2;
                completed++;
            } else {
                int io = p->bursts[p->current_burst++];

                p->ready_since = time + io;
                p->state = 1;
            }

            printf("| %s %d-%d ",
                   p->pid, segment_start, time);

            current = -1;
        }
    }

    if (current != -1) {
        printf("| %s %d-%d ",
               processes[current].pid,
               segment_start, time);
    }

    printf("|\n\n");

    printf("PID\tArrival\tCompletion\tTurnaround\tWaiting\tResponse\n");

    for (int i = 0; i < count; i++) {
        Process *p = &processes[i];

        printf("%s\t%d\t%d\t\t%d\t\t%d\t%d\n",
               p->pid, p->arrival, p->completion,
               p->turnaround, p->waiting, p->response);
    }

    return 0;
}


int run_priority(const char *filename)
{
    Process processes[MAX_PROCESSES];
    int count = 0;

    if (load_workload(filename, processes, &count) != 0)
        return 1;

    int time = 0;
    int completed = 0;
    int running = -1;

    for (int i = 0; i < count; i++) {
        processes[i].ready_wait_total = 0;
        processes[i].remaining = 0;
        processes[i].first_start = -1;
        processes[i].response = -1;
        processes[i].current_priority =
            processes[i].original_priority;
    }

    char last_label[MAX_PID_LENGTH];
    int segment_start = 0;
    int segment_open = 0;

    printf("\nPreemptive Priority with Aging\n");
    printf("Aging interval: 5 READY ticks\n");
    printf("Gantt Chart:\n");

    while (completed < count) {

        /* Admit arrivals and completed I/O operations. */
        for (int i = 0; i < count; i++) {
            Process *p = &processes[i];

            if ((p->state == NEW || p->state == BLOCKED) &&
                p->ready_since <= time) {
                p->state = READY;
                p->ready_since = time;
            }
        }

        /* Select the best READY process. */
        int best = -1;
        int best_priority = 0;

        for (int i = 0; i < count; i++) {
            Process *p = &processes[i];

            if (p->state != READY)
                continue;

            int ready_time =
                p->ready_wait_total + time - p->ready_since;

            int effective_priority =
                p->original_priority - ready_time / 5;

            if (effective_priority < 0)
                effective_priority = 0;

            if (best == -1 ||
                effective_priority < best_priority ||
                (effective_priority == best_priority &&
                 (p->ready_since < processes[best].ready_since ||
                  (p->ready_since == processes[best].ready_since &&
                   strcmp(p->pid, processes[best].pid) < 0)))) {

                best = i;
                best_priority = effective_priority;
            }
        }

        /* Preempt only when a strictly higher priority is READY. */
        if (running != -1 && best != -1 &&
            best_priority < processes[running].current_priority) {

            processes[running].state = READY;
            processes[running].ready_since = time;
            running = -1;
        }

        /* Dispatch if the CPU is free. */
        if (running == -1 && best != -1) {
            Process *p = &processes[best];

            p->ready_wait_total += time - p->ready_since;
            p->current_priority = best_priority;
            p->state = RUNNING;

            running = best;
        }

        /* Track Gantt chart segments. */
        char current_label[MAX_PID_LENGTH];

        if (running == -1)
            strcpy(current_label, "IDLE");
        else
            strcpy(current_label, processes[running].pid);

        if (!segment_open) {
            strcpy(last_label, current_label);
            segment_start = time;
            segment_open = 1;
        } else if (strcmp(last_label, current_label) != 0) {
            printf("| %s %d-%d ",
                   last_label, segment_start, time);

            strcpy(last_label, current_label);
            segment_start = time;
        }

        /* Advance the simulation by one CPU tick. */
        if (running == -1) {
            time++;
            continue;
        }

        Process *p = &processes[running];

        if (p->first_start == -1) {
            p->first_start = time;
            p->response = time - p->arrival;
        }

        if (p->remaining == 0)
            p->remaining = p->bursts[p->current_burst];

        p->remaining--;
        time++;

        /* Handle completion of a CPU burst. */
        if (p->remaining == 0) {

            p->current_burst++;

            /* All CPU and I/O bursts are complete. */
            if (p->current_burst >= p->burst_count) {
                p->state = DONE;
                p->completion = time;
                p->turnaround = time - p->arrival;
                p->waiting = p->ready_wait_total;

                completed++;
                running = -1;
            } else {
                /* Enter I/O, then return to READY. */
                int io_time = p->bursts[p->current_burst];

                p->current_burst++;
                p->ready_since = time + io_time;
                p->state = BLOCKED;

                running = -1;
            }
        }
    }

    if (segment_open) {
        printf("| %s %d-%d |\n\n",
               last_label, segment_start, time);
    }

    printf("PID\tArrival\tCompletion\tTurnaround\tWaiting\tResponse\n");

    for (int i = 0; i < count; i++) {
        Process *p = &processes[i];

        printf("%s\t%d\t%d\t\t%d\t\t%d\t%d\n",
               p->pid,
               p->arrival,
               p->completion,
               p->turnaround,
               p->waiting,
               p->response);
    }

    return 0;
}
int run_rr(const char *filename)
{
    Process processes[MAX_PROCESSES];
    int count = 0;

    const int quantum = 4;

    if (load_workload(filename, processes, &count) != 0)
        return 1;

    int queue[MAX_PROCESSES];
    int front = 0, rear = 0, size = 0;

    int time = 0;
    int completed = 0;
    int running = -1;
    int slice = 0;

    char last_pid[MAX_PID_LENGTH] = "";
    int segment_start = 0;
    int segment_open = 0;

    printf("\nRound Robin CPU Scheduling\n");
    printf("Time Quantum: %d\n", quantum);
    printf("Gantt Chart:\n");

    while (completed < count) {

        /* Admit arriving and unblocked processes. */
        for (int i = 0; i < count; i++) {
            Process *p = &processes[i];

            if ((p->state == NEW || p->state == BLOCKED) &&
                p->ready_since <= time) {

                p->state = READY;
                p->ready_since = time;

                queue[rear] = i;
                rear = (rear + 1) % MAX_PROCESSES;
                size++;
            }
        }

        /* Dispatch the next READY process. */
        if (running == -1 && size > 0) {
            running = queue[front];
            front = (front + 1) % MAX_PROCESSES;
            size--;

            Process *p = &processes[running];

            p->waiting += time - p->ready_since;

            if (p->first_start == -1) {
                p->first_start = time;
                p->response = time - p->arrival;
            }

            if (p->remaining <= 0)
                p->remaining = p->bursts[p->current_burst];

            slice = 0;
            p->state = RUNNING;
        }

        /* CPU idle. */
        if (running == -1) {
            if (segment_open) {
                printf("| %s %d-%d ",
                       last_pid, segment_start, time);
                segment_open = 0;
            }

            time++;
            continue;
        }

        Process *p = &processes[running];

        /* Start or continue a Gantt chart segment. */
        if (!segment_open || strcmp(last_pid, p->pid) != 0) {
            if (segment_open)
                printf("| %s %d-%d ",
                       last_pid, segment_start, time);

            strcpy(last_pid, p->pid);
            segment_start = time;
            segment_open = 1;
        }

        /* Execute one CPU tick. */
        p->remaining--;
        slice++;
        time++;

        /* CPU burst completed. */
        if (p->remaining == 0) {
            p->current_burst++;

            if (p->current_burst >= p->burst_count) {
                p->completion = time;
                p->turnaround = time - p->arrival;
                p->state = DONE;
                completed++;
o            } else {
                int io_time = p->bursts[p->current_burst];

                p->current_burst++;
                p->ready_since = time + io_time;
                p->state = BLOCKED;
            }

            running = -1;
            slice = 0;
        }

        /* Time quantum expired: move process to READY queue. */
        else if (slice == quantum) {
            p->state = READY;
            p->ready_since = time;

            queue[rear] = running;
            rear = (rear + 1) % MAX_PROCESSES;
            size++;

            running = -1;
            slice = 0;
        }
    }

    if (segment_open)
        printf("| %s %d-%d |\n\n",
               last_pid, segment_start, time);

    printf("PID\tArrival\tCompletion\tTurnaround\tWaiting\tResponse\n");

    for (int i = 0; i < count; i++) {
        Process *p = &processes[i];

        printf("%s\t%d\t%d\t\t%d\t\t%d\t%d\n",
               p->pid,
               p->arrival,
               p->completion,
               p->turnaround,
               p->waiting,
               p->response);
    }

    return 0;
}
