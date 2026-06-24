#include <stdio.h>

#include "process.h"

int simulate_fifo(const Processes processes) {
    size_t clock = 0;
    size_t turnaround_sum = 0;
    size_t latency_sum = 0;
    const size_t number_of_processes = processes.number_of_processes;
    printf("First In First Out:\n");
    for (size_t i = 0; i < number_of_processes; i++) {
        const ProcessTimes current_process_times = processes.processTimes[i];
        const size_t arrival_time = current_process_times.arrival_time;
        const size_t burst_time = current_process_times.burst_time;

        advance_clock_if_needed(
            &clock,
            arrival_time
        );
        clock += burst_time;

        const size_t turnaround = clock - arrival_time;
        turnaround_sum += turnaround;

        const size_t latency = turnaround - burst_time;
        latency_sum += latency;

        print_stats(
            clock,
            i,
            turnaround,
            latency
        );
    }

    printf(
        "\n    Average Turnaround: %f\n",
        (double)turnaround_sum / (double)number_of_processes
    );

    printf(
        "\n    Average Latency: %f\n\n",
        (double)latency_sum / (double)number_of_processes
    );

    return 0;
}
