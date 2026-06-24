#include <assert.h>
#include <pthread.h>
#include <stdio.h>

#include "clinic.h"
#include "file_util.h"
#include "status_util.h"

/**
 * Parses the given string through a format string into the
 * variable arguments passed in as the last arguments of this function.
 *
 * @param string The string to parse the line from.
 * @param format The format string.
 * @param n_format The number of arguments in the format string.
 * @param ... The variables to put the formatted strings into.
 * @return -1 if there was an error, else 0.
 */
int parse_from_format(
    const char* string,
    const char* format,
    const int n_format,
    ...
) {
    const unsigned long line_length = strlen(string);
    if (line_length == -1) {
        print_to_stderr("Failed to read line");
        return -1;
    }

    va_list args;
    va_start(args, n_format);
    const size_t n_scanned = vsscanf(string, format, args);
    va_end(args);
    if (n_scanned != n_format) {
        print_to_stderr("Invalid input");
        return -1;
    }

    return 0;
}

/**
 * Runs a clinic simulation.
 * The clinic has a parking lot with unlimited capacity,
 * a waiting room with a fixed capacity, and a doctor's office.
 *
 * @param argc The number of args. Theres should be at 4.
 * @param args The first arg is the name of the program.
 *             The second arg is the number of patients
 *             that will arrive at the hospital.
 *             The third arg is the waiting room capacity.
 *             The fourth args is the max wait time for doctor visits
 *             and time till patients arrive at the hospital.
 *             All arguments except for the first must be integer values.
 * @return -1 if there was an error, else false.
 */
int main(const int argc, const char** args) {
    if (argc < 4) {
        printf(
            "Usage: \n"
            "    program "
            "[number_of_patients] "
            "[waiting_room_capacity] "
            "[max_wait_time_in_milliseconds]\n"
        );
    }

    // Parse the args
    size_t number_of_patients = 0;
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        parse_from_format(
            args[1],
            "%ld",
            1,
            &number_of_patients
        ),
        -1,
        print_to_stderr(
            "The first program argument should be an integer"
        ),
        error
    );

    size_t number_of_chairs = 0;
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        parse_from_format(
            args[2],
            "%ld",
            1,
            &number_of_chairs
        ),
        -1,
        print_to_stderr(
            "The second program argument should be an integer"
        ),
        error
    );

    size_t max_waiting_time_ms = 0;
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        parse_from_format(
            args[3],
            "%ld",
            1,
            &max_waiting_time_ms
        ),
        -1,
        print_to_stderr(
            "The third program argument should be an integer"
        ),
        error
    );

    // Run the simulation
    init_and_run_simulation(
        number_of_patients,
        number_of_chairs,
        max_waiting_time_ms
    );
    return 0;
error:
    return -1;
}