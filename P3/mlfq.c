#include "mlfq.h"

#include <stdio.h>

#include "file_util.h"

void rotate(
    MLFQProcessState* mlfq_process,
    const size_t queue_size
) {
    const MLFQProcessState temp = mlfq_process[0];
    for (size_t i = 1; i < queue_size; i++) {
        mlfq_process[i - 1] = mlfq_process[i];
    }
    mlfq_process[queue_size - 1] = temp;
}

MLFQProcessState remove_first(
    MLFQProcessState* mlfq_process,
    size_t* queue_size
) {
    if (*queue_size == 0) {
        return (MLFQProcessState){0};
    }
    const MLFQProcessState first = mlfq_process[0];
    for (size_t i = 1; i < *queue_size; i++) {
        mlfq_process[i - 1] = mlfq_process[i];
    }
    (*queue_size)--;
    return first;
}

void reset_queues(
    MLFQProcessState* times_left[4],
    size_t queue_sizes[4]
) {
    size_t current_queue = 1;
    while (current_queue < 4) {
        while (queue_sizes[current_queue] > 0) {
            const MLFQProcessState process = remove_first(
                times_left[current_queue],
                &queue_sizes[current_queue]
            );
            times_left[0][queue_sizes[0]++] = process;
        }
        current_queue++;
    }
}

bool are_all_queues_empty(const size_t* queue_sizes) {
    for (size_t i = 0; i < 4; i++) {
        if (queue_sizes[i] != 0) {
            return false;
        }
    }
    return true;
}

void perform_mlfq(
    const Processes processes,
    MLFQProcessState* times_left[4],
    const size_t highest_quantum,
    const size_t mlfq_s
) {
    if (times_left == NULL) {
        return;
    }
    const size_t number_of_queues = 4;

    // Set up queue times
    size_t queue_times[number_of_queues];
    queue_times[0] = highest_quantum;
    for (size_t i = 1; i < number_of_queues; i++) {
        queue_times[i] = queue_times[i - 1] * 2;
    }

    // Clear the queues
    const size_t number_of_processes = processes.number_of_processes;
    for (size_t i = 0; i < number_of_queues; i++) {
        for (size_t j = 0; j < number_of_processes; j++) {
            times_left[i][j] = (MLFQProcessState){
                .process_number = number_of_processes,
                .time_left = 0,
                .time_accumulated = 0
            };
        }
    }
    // And their sizes
    size_t queue_sizes[number_of_queues];
    for (size_t i = 0; i < number_of_queues; i++) {
        queue_sizes[i] = 0;
    }

    // Start simulation
    printf("Multi Level Feedback Queue:\n");
    size_t clock = 0;
    size_t current_process = 0;
    MLFQProcessState running_during_reset = (MLFQProcessState){
        .process_number = number_of_processes,
        .time_left = 0,
        .time_accumulated = 0
    };
    size_t queue_time_quantum_at_reset = 0;
    size_t turnaround_sum = 0;
    size_t latency_sum = 0;
    while (current_process < number_of_processes ||
        !are_all_queues_empty(queue_sizes)
    ) {
        // Find the highest non-empty queue
        size_t current_queue = 0;
        while (current_queue < number_of_queues &&
            queue_sizes[current_queue] == 0
        ) {
            current_queue++;
        }
        MLFQProcessState current_time_left = (MLFQProcessState){
            .process_number = number_of_processes,
            .time_left = 0,
            .time_accumulated = 0
        };
        if (current_queue < number_of_queues) {
            current_time_left = times_left[current_queue][0];
        }

        // Check for reset
        if (clock != 0 && clock % mlfq_s == 0) {
            running_during_reset = current_time_left;
            queue_time_quantum_at_reset = queue_times[current_queue];
            reset_queues(times_left, queue_sizes);
        }

        // Add newly arrived processes
        const size_t previous_process = current_process;
        while (current_process < number_of_processes &&
            processes.processTimes[current_process].arrival_time <= clock
        ) {
            const ProcessTimes process_times =
                processes.processTimes[current_process];
            times_left[0][queue_sizes[0]++] = (MLFQProcessState){
                .process_number = current_process,
                .time_left = process_times.burst_time,
                .time_accumulated = 0
            };
            current_process++;
        }

        if (running_during_reset.process_number != number_of_processes) {
            // Process interrupted by reset
            running_during_reset.time_accumulated++;
            running_during_reset.time_left--;
            if (running_during_reset.time_left == 0) {
                // Process interrupted by reset finished
                running_during_reset.process_number = number_of_processes;
                const MLFQProcessState temp = remove_first(
                    times_left[0],
                    &queue_sizes[0]
                );
                const ProcessTimes current_process_times =
                    processes.processTimes[temp.process_number];
                const size_t current_arrival_time =
                    current_process_times.arrival_time;
                const size_t turnaround = clock - current_arrival_time + 1;
                turnaround_sum += turnaround;

                const size_t current_burst_time = current_process_times.
                    burst_time;
                const size_t latency = turnaround - current_burst_time;
                latency_sum += latency;

                print_stats(
                    clock + 1,
                    temp.process_number,
                    turnaround,
                    latency
                );
            } else {
                // Process has not finished
                if (running_during_reset.time_accumulated >
                    queue_time_quantum_at_reset
                ) {
                    print_to_stderr("Too much time accumulated");
                }
                if (running_during_reset.time_accumulated ==
                    queue_time_quantum_at_reset
                ) {
                    // The process interrupted at reset has reached quantum
                    current_time_left = times_left[0][0];
                    if (current_time_left.process_number !=
                        running_during_reset.process_number
                    ) {
                        print_to_stderr("Bad queue");
                    }
                    remove_first(
                        times_left[0],
                        &queue_sizes[0]
                    );
                    running_during_reset.time_accumulated = 0;
                    times_left[0][queue_sizes[0]++] = running_during_reset;
                    running_during_reset.process_number = number_of_processes;
                }
            }
        } else {
            // No process interrupted by reset
            if (previous_process == current_process) {
                // No processes added
                current_time_left.time_left--;
                current_time_left.time_accumulated++;

                if (current_time_left.time_left == 0) {
                    // Process finished
                    remove_first(
                        times_left[current_queue],
                        &queue_sizes[current_queue]
                    );
                    const ProcessTimes current_process_times =
                        processes.processTimes[current_time_left.
                            process_number];
                    const size_t current_arrival_time =
                        current_process_times.arrival_time;
                    const size_t turnaround = clock - current_arrival_time + 1;
                    turnaround_sum += turnaround;

                    const size_t current_burst_time =
                        current_process_times.burst_time;
                    const size_t latency = turnaround - current_burst_time;
                    latency_sum += latency;

                    print_stats(
                        clock + 1,
                        current_time_left.process_number,
                        turnaround,
                        latency
                    );
                } else {
                    // Process not finished
                    if (current_time_left.time_accumulated >
                        queue_times[current_queue]
                    ) {
                        print_to_stderr("Too much time accumulated");
                    }
                    if (current_time_left.time_accumulated ==
                        queue_times[current_queue]
                    ) {
                        // The process has reached time quantum
                        remove_first(
                            times_left[current_queue],
                            &queue_sizes[current_queue]
                        );
                        current_time_left.time_accumulated = 0;
                        const size_t next_queue = current_queue + 1;
                        if (next_queue < number_of_queues) {
                            times_left[next_queue][queue_sizes[next_queue]++] =
                                current_time_left;
                        } else {
                            times_left[current_queue]
                                [queue_sizes[current_queue]++] =
                                current_time_left;
                        }
                    } else {
                        times_left[current_queue][0] = current_time_left;
                    }
                }
            } else {
                // Processes added
                clock--;
            }
        }
        clock++;
    }

    printf(
        "\n    Average Turnaround: %f\n",
        (double)turnaround_sum / (double)number_of_processes
    );

    printf(
        "\n    Average Latency: %f\n\n",
        (double)latency_sum / (double)number_of_processes
    );
}
