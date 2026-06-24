#ifndef PROCESS_H
#define PROCESS_H

#include <stddef.h>

/**
 * A wrapper for the process times
 */
typedef struct {
    size_t arrival_time;
    size_t burst_time;
} ProcessTimes;

/**
 * An array of processes
 */
typedef struct {
    size_t number_of_processes;
    ProcessTimes* processTimes;
} Processes;

/**
 * Allocates memory for the processes.
 *
 * @param number_of_processes The number of processes.
 * @param processes The processes to initialize.
 * @return -1 if there was an error, else 0.
 */
int initialize_processes(
    size_t number_of_processes,
    Processes* processes
);

/**
 * Frees the memory of the processes.
 *
 * @param processes The processes to free.
 */
void free_processes(const Processes* processes);

/**
 * Sets clock to the greater of the two arguments.
 *
 * @param clock The current clock .
 * @param arrival_time The arrival time of the next process.
 */
void advance_clock_if_needed(
    size_t* clock,
    size_t arrival_time
);

/**
 * Prints the finish time, turnaround time, and latency
 *
 * @param clock
 * @param process_number
 * @param turnaround
 * @param latency
 */
void print_stats(
    size_t clock,
    size_t process_number,
    size_t turnaround,
    size_t latency
);

#endif //PROCESS_H
