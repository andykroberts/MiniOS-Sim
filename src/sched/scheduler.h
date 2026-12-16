#ifndef SCHEDULER_H
#define SCHEDULER_H

#define MAX_PROCESSES 100
#define MAX_BURSTS 20
#define MAX_PID_LENGTH 32

typedef struct {
    char pid[MAX_PID_LENGTH];

    int arrival;
    int priority;
    int original_priority;
    int current_priority;

    int bursts[MAX_BURSTS];
    int burst_count;
    int current_burst;

    int completion;
    int turnaround;
    int waiting;
    int response;

    int first_start;
    int ready_since;

    int remaining;
    int state;
    int ready_wait_total;
} Process;

int load_workload(const char *filename,
                  Process processes[],
                  int *count);

int run_fcfs(const char *filename);

int run_sjf(const char *filename);
int run_srtf(const char *filename);
int run_priority(const char *filename);
int run_rr(const char *filename);
extern int scheduler_csv_mode;
#endif
