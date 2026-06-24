#include "sjf.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

size_t get_min(
    const size_t* elements,
    const size_t size
) {
    size_t min_i = 0;
    size_t min = SIZE_MAX;
    for (size_t i = 0; i < size; i++) {
        const size_t time = elements[i];
        if (time != 0 && time < min) {
            min_i = i;
            min = time;
        }
    }
    if (min_i == 0 && min == SIZE_MAX) {
        min_i = size;
    }

    return min_i;
}

void perform_sjf(
    const Processes processes,
    size_t* times_left
) {
    if (times_left == NULL) {
        return;
    }

    printf("Shortest Job First:\n");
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
    const size_t number_of_processes = processes.number_of_processes;
    while (i < number_of_processes && arrival_time <= clock) {
        times_left[i] = process_times.burst_time;
        i++;
        process_times = processes.processTimes[i];
        arrival_time = process_times.arrival_time;
    }
    next_index = i;

    // Clear out the rest of the process' times left
    while (i < number_of_processes) {
        times_left[i++] = 0;
    }

    // Perform the simulation
    size_t turnaround_sum = 0;
    size_t latency_sum = 0;
    size_t min_i = get_min(times_left, number_of_processes);

    while (min_i != number_of_processes) {
        const ProcessTimes current_times = processes.processTimes[min_i];
        const size_t current_arrival_time = current_times.arrival_time;
        const size_t current_burst_time = current_times.burst_time;
        const size_t time_to_finish = times_left[min_i];

        if (next_index < number_of_processes) {
            // There are still processes arriving
            ProcessTimes next_times = processes.processTimes[next_index];
            size_t next_arrival_time = next_times.arrival_time;

            if (clock + time_to_finish > next_arrival_time) {
                // possibly preempted
                const size_t current_clock = clock;
                clock += (next_arrival_time - clock);
                times_left[min_i] -= next_arrival_time - current_clock;
                times_left[next_index] = next_times.burst_time;
                next_index++;

                // Add all other processes that may
                // have preempted at the same time
                while (next_index < number_of_processes &&
                    processes.processTimes[next_index].arrival_time <= clock
                ) {
                    next_times = processes.processTimes[next_index];
                    times_left[next_index] = next_times.burst_time;
                    next_index++;
                }
            } else {
                // not preempted
                clock += time_to_finish;
                times_left[min_i] = 0;

                const size_t turnaround = clock - current_arrival_time;
                turnaround_sum += turnaround;

                const size_t latency = turnaround - current_burst_time;
                latency_sum += latency;

                print_stats(
                    clock,
                    min_i,
                    turnaround,
                    latency
                );

                // Add future processes if there are no processes left
                min_i = get_min(times_left, number_of_processes);
                if (min_i == number_of_processes &&
                    next_index <= number_of_processes
                ) {
                    next_times = processes.processTimes[next_index];
                    times_left[next_index] = next_times.burst_time;
                    next_arrival_time = next_times.arrival_time;
                    advance_clock_if_needed(&clock, next_arrival_time);
                    next_index++;

                    // Add all other processes that arrived
                    // at the same time as the next process
                    while (next_index < number_of_processes &&
                        processes.processTimes[next_index].arrival_time <= clock
                    ) {
                        next_times = processes.processTimes[next_index];
                        times_left[next_index] = next_times.burst_time;
                        next_index++;
                    }
                }
            }
        } else {
            // No more processes arriving
            clock += time_to_finish;
            times_left[min_i] = 0;

            const size_t turnaround = clock - current_arrival_time;
            turnaround_sum += turnaround;

            const size_t latency = turnaround - current_burst_time;
            latency_sum += latency;

            print_stats(
                clock,
                min_i,
                turnaround,
                latency
            );
        }
        min_i = get_min(times_left, number_of_processes);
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