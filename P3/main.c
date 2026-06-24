#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "fifo.h"
#include "file_util.h"
#include "mlfq.h"
#include "process.h"
#include "rr.h"
#include "sjf.h"
#include "status_util.h"

/**
 * Runs processes through a simulation of the
 * multi level feedback queue scheduling algorithm.
 *
 * @param processes The processes.
 * @param highest_quantum The time quantum of the highest queue.
 * @param mlfq_s The time interval to reset the queues at.
 */
void simulate_mlfq(
    const Processes processes,
    const size_t highest_quantum,
    const size_t mlfq_s
) {
    const size_t number_of_queues = 4;
    MLFQProcessState* mlfq_process_states[number_of_queues];
    for (size_t i = 0; i < number_of_queues; i++) {
        mlfq_process_states[i] = malloc(
            sizeof(MLFQProcessState) * processes.number_of_processes
        );
    }
    perform_mlfq(
        processes,
        mlfq_process_states,
        highest_quantum,
        mlfq_s
    );
    for (size_t i = 0; i < number_of_queues; i++) {
        free(mlfq_process_states[i]);
    }
}

/**
 * Runs processes through a simulation of the
 * round robin scheduling algorithm.
 *
 * @param processes The processes
 * @param rr_quantum The round robin time quantum.
 */
void simulate_rr(
    const Processes processes,
    const size_t rr_quantum
) {
    RoundRobinProcess* times_left =
        malloc(sizeof(RoundRobinProcess) * processes.number_of_processes);
    perform_rr(
        processes,
        rr_quantum,
        times_left
    );
    free(times_left);
}

/**
 * Runs processes through a simulation of the
 * shortest job first scheduling algorithm.
 *
 * @param processes The processes.
 */
void simulate_sjf(const Processes processes) {
    size_t* times_left =
        malloc(sizeof(size_t) * processes.number_of_processes);
    perform_sjf(
        processes,
        times_left
    );
    free(times_left);
}

/**
 * Parses the next line in the given file through a format string into the
 * variable arguments passed in as the last arguments of this function.
 *
 * @param file The file to parse the line from.
 * @param format The format string.
 * @param n_format The number of arguments in the format string.
 * @param ... The variables to put the formatted strings into.
 * @return -1 if there was an error, else 0.
 */
int parse_from_format(
    FILE* file,
    const char* format,
    const int n_format,
    ...
) {
    char* line;
    size_t buffer_size = 0;
    const ssize_t line_length = getline(&line, &buffer_size, file);
    if (line_length == -1) {
        print_to_stderr("Failed to read line");
        return -1;
    }

    va_list args;
    va_start(args, n_format);
    const size_t n_scanned = vsscanf(line, format, args);
    va_end(args);
    if (n_scanned != n_format) {
        print_to_stderr("Invalid input");
        return -1;
    }

    return 0;
}

/**
 * Parses the simulation information from the given file and runs the
 * first-in first-out, shortest job first, round robin,
 * and multi level feedback queue simulations.
 *
 * @param file The file with the simulation information.
 * @return -1 if there was an error, else 0.
 */
int parse_file_and_simulate(FILE* file) {
    // Initialize the processes
    Processes processes = {};
    size_t number_of_processes = 0;
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        parse_from_format(
            file,
            "%ld",
            1,
            &number_of_processes
        ),
        -1,
        print_to_stderr("Failed to read number of processes"),
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
        initialize_processes(number_of_processes, &processes),
        -1,
        print_to_stderr("Failed to initialize processes")
    );

    // Fill the process times
    for (size_t i = 0; i < number_of_processes; i++) {
        IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
            parse_from_format(
                file,
                "%ld,%ld",
                2,
                &processes.processTimes[i].arrival_time,
                &processes.processTimes[i].burst_time
            ),
            -1,
            print_to_stderr("Failed to read process times"),
            cleanup
        );
    }

    // Read the simulation config information
    size_t rr_quantum;
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        parse_from_format(
            file,
            "%ld",
            1,
            &rr_quantum
        ),
        -1,
        print_to_stderr("Failed to read round robin quantum"),
        cleanup
    );
    size_t highest_quantum;
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        parse_from_format(
            file,
            "%ld",
            1,
            &highest_quantum
        ),
        -1,
        print_to_stderr("Failed to read highest queue quantum"),
        cleanup
    );
    size_t mlfq_s;
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        parse_from_format(
            file,
            "%ld",
            1,
            &mlfq_s
        ),
        -1,
        print_to_stderr("Failed to read highest queue quantum"),
        cleanup
    );

    // Run the simulations
    simulate_fifo(processes);
    simulate_sjf(processes);
    simulate_rr(processes, rr_quantum);
    simulate_mlfq(processes, highest_quantum, mlfq_s);

    free_processes(&processes);
    return 0;
cleanup:
    free_processes(&processes);
    return -1;
}

/**
 * Parses simulation information from the given input file and runs the
 * first-in first-out, shortest job first, round robin,
 * and multi level feedback queue simulations.
 *
 * The input file must have the following format:
 *     NUMBER OF PROCESSES
 *     ONE PROCESS PER LINE, GIVING ITS T_ARRIVAL, T_BURST
 *     ...
 *     ROUND ROBIN QUANTUM
 *     HIGHEST_QUEUE_QUANTUM
 *     MLFQ S VALUE
 *
 * @param argc
 * @param argv Must have the input file name at index 1.
 * @return -1 if there was an error, else 0.
 */
int main(const int argc, const char* argv[]) {
    if (argc < 2) {
        printf("Usage: \nprogram [input_file]\n");
        return 0;
    }

    const char* file_name = argv[1];
    FILE* file = fopen_for_reading_with_error_check(file_name);
    if (file == NULL) {
        printf(
            "Failed to open input file: %s",
            file_name
        );
        return -1;
    }

    parse_file_and_simulate(file);

    fclose(file);
    file = NULL;
    return 0;
}
