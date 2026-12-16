#include <stdio.h>
#include <string.h>
#include "sched/scheduler.h"

int main(int argc, char *argv[])
{
    if (argc == 1) {
        printf("MiniOS-Sim - Operating System Simulator\n");
        printf("CEN 302 - Project 01\n");
        printf("Usage: ./minios sched -a <algorithm> [--csv|--trace] <input_file>\n");
        return 0;
    }

    if (strcmp(argv[1], "sched") != 0) {
        fprintf(stderr, "Invalid command\n");
        return 1;
    }

    int csv_mode = 0;
    const char *algorithm;
    const char *filename;

    if (argc == 5 && strcmp(argv[2], "-a") == 0) {
        algorithm = argv[3];
        filename = argv[4];
    } else if (argc == 6 && strcmp(argv[2], "-a") == 0) {
        if (strcmp(argv[4], "--csv") == 0) {
            csv_mode = 1;
        } else if (strcmp(argv[4], "--trace") == 0) {
            fprintf(stderr, "Trace mode is not implemented yet\n");
            return 1;
        } else {
            fprintf(stderr, "Invalid output option\n");
            return 1;
        }

        algorithm = argv[3];
        filename = argv[5];
    } else {
        fprintf(stderr, "Invalid command\n");
        return 1;
    }

    scheduler_csv_mode = csv_mode;

    if (strcmp(algorithm, "fcfs") == 0)
        return run_fcfs(filename);
    if (strcmp(algorithm, "sjf") == 0)
        return run_sjf(filename);
    if (strcmp(algorithm, "srtf") == 0)
        return run_srtf(filename);
    if (strcmp(algorithm, "priority") == 0)
        return run_priority(filename);
    if (strcmp(algorithm, "rr") == 0)
        return run_rr(filename);

    fprintf(stderr, "Unsupported scheduling algorithm\n");
    return 1;
}
