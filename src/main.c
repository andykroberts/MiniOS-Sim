#include <stdio.h>
#include <string.h>
#include "sched/scheduler.h"

int main(int argc, char *argv[])
{
    if (argc == 1) {
        printf("MiniOS-Sim - Operating System Simulator\n");
        printf("CEN 302 - Project 01\n");
        printf("Usage: ./minios sched -a <algorithm> <input_file>\n");
        return 0;
    }

    if (argc != 5 ||
        strcmp(argv[1], "sched") != 0 ||
        strcmp(argv[2], "-a") != 0) {
        fprintf(stderr, "Invalid command\n");
        return 1;
    }

    if (strcmp(argv[3], "fcfs") == 0)
        return run_fcfs(argv[4]);

    if (strcmp(argv[3], "sjf") == 0)
        return run_sjf(argv[4]);

    if (strcmp(argv[3], "srtf") == 0)
        return run_srtf(argv[4]);

    fprintf(stderr, "Unsupported scheduling algorithm\n");
    return 1;
}
