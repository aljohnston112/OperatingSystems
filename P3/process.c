#include "process.h"

#include <stdlib.h>

#include "file_util.h"

int initialize_processes(
    const size_t number_of_processes,
    Processes* processes
) {
    processes->number_of_processes = number_of_processes;
    processes->processTimes =
        malloc(sizeof(ProcessTimes) * number_of_processes);
    if (processes->processTimes == NULL) {
        printf_with_errno_string(
            "Failed to malloc for process data"
        );
        return -1;
    }
    return 0;
}

void free_processes(const Processes* processes) {
    if (processes && processes->processTimes) {
        free(processes->processTimes);
    }
}

void advance_clock_if_needed(size_t* clock, const size_t arrival_time) {
    if (*clock < arrival_time) {
        *clock = arrival_time;
    }
}

void print_stats(
    const size_t clock,
    const size_t process_number,
    const size_t turnaround,
    const size_t latency
) {
    printf(
        "    Process %ld:\n"
        "        Finish Time: %ld\n"
        "        Turnaround Time: %ld\n"
        "        Latency: %ld\n",
        process_number,
        clock,
        turnaround,
        latency
    );
}