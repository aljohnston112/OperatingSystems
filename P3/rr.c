#include "rr.h"

#include <stdio.h>

void perform_rr(
    const Processes processes,
    const size_t rr_quantum,
    RoundRobinProcess* times_left
) {
    if (times_left == NULL) {
        return;
    }

    printf("Round Robin:\n");
    size_t clock = 0;
    ProcessTimes process_times = processes.processTimes[0];
    size_t arrival_time = process_times.arrival_time;
    advance_clock_if_needed(
        &clock,
        arrival_time
    );

    // Add all process that arrive at the start
    size_t i = 0;
    size_t next_index = 0;
    size_t queue_size = 0;
    const size_t number_of_processes = processes.number_of_processes;
    while (i < number_of_processes && arrival_time <= clock) {
        times_left[i] = (RoundRobinProcess){
            .process_number = i,
            .time_left = process_times.burst_time
        };
        i++;
        process_times = processes.processTimes[i];
        arrival_time = process_times.arrival_time;
    }
    next_index = i;
    queue_size = i;

    // Clear out the rest of the process' times left
    while (i < number_of_processes) {
        times_left[i++] = (RoundRobinProcess){
            .process_number = number_of_processes,
            .time_left = 0
        };
    }

    // Perform the simulation
    size_t turnaround_sum = 0;
    size_t latency_sum = 0;
    while (
        times_left[0].process_number != number_of_processes &&
        queue_size != 0
    ) {
        const size_t process_index = times_left[0].process_number;
        const size_t current_time_left = times_left[0].time_left;
        if (current_time_left <= rr_quantum) {
            // The current process will finish
            clock += current_time_left;

            const ProcessTimes current_process_times =
                processes.processTimes[process_index];
            const size_t current_arrival_time =
                current_process_times.arrival_time;
            const size_t turnaround = clock - current_arrival_time;
            turnaround_sum += turnaround;

            const size_t current_burst_time = current_process_times.burst_time;
            const size_t latency = turnaround - current_burst_time;
            latency_sum += latency;

            print_stats(
                clock,
                process_index,
                turnaround,
                latency
            );

            // Remove first process
            for (size_t j = 1; j < queue_size; j++) {
                times_left[j - 1].process_number = times_left[j].process_number;
                times_left[j - 1].time_left = times_left[j].time_left;
            }
            queue_size--;

            // Add processes that arrived
            while (next_index < number_of_processes &&
                processes.processTimes[next_index].arrival_time <= clock
            ) {
                times_left[queue_size++] = (RoundRobinProcess){
                    .process_number = next_index,
                    .time_left = processes.processTimes[next_index].burst_time
                };
                next_index++;
            }
        } else {
            // The current process will not finish
            clock += rr_quantum;
            const RoundRobinProcess process_to_rotate = times_left[0];

            // Rotate the processes
            for (size_t j = 1; j < queue_size; j++) {
                times_left[j - 1].process_number = times_left[j].process_number;
                times_left[j - 1].time_left = times_left[j].time_left;
            }
            queue_size--;

            // Add processes that arrived
            while (next_index < number_of_processes &&
                processes.processTimes[next_index].arrival_time <= clock
            ) {
                times_left[queue_size++] = (RoundRobinProcess){
                    .process_number = next_index,
                    .time_left = processes.processTimes[next_index].burst_time
                };
                next_index++;
            }

            times_left[queue_size++] = process_to_rotate;
            times_left[queue_size - 1].time_left -= rr_quantum;
        }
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
