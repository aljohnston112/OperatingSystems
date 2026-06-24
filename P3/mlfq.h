#ifndef MLFQ_H
#define MLFQ_H
#include <stdbool.h>
#include <stddef.h>

#include "process.h"

typedef struct {
    size_t process_number;
    size_t time_left;
    size_t time_accumulated;
} MLFQProcessState;

void rotate(
    MLFQProcessState* mlfq_process,
    size_t queue_size
);

MLFQProcessState remove_first(
    MLFQProcessState* mlfq_process,
    size_t* queue_size
);

void reset_queues(
    MLFQProcessState* times_left[4],
    size_t queue_sizes[4]
);

bool are_all_queues_empty(const size_t* queue_sizes);

/**
* Runs the process through a simulation of the
 * multi level feedback queue scheduling algorithm and
 * prints the finish time, turnaround time, and
 * latency of each process as it finishes.
 * Then the average turnaround time and latency are printed.
 *
 * @param processes
 * @param times_left
 * @param highest_quantum
 * @param mlfq_s
 */
void perform_mlfq(
    Processes processes,
    MLFQProcessState* times_left[4],
    size_t highest_quantum,
    size_t mlfq_s
);

#endif //MLFQ_H
