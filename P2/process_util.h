#ifndef PROCESS_UTIL_H
#define PROCESS_UTIL_H

#include <stdbool.h>
#include <stdio.h>

/**
 * Creates a fork and runs the program under test with the given args in the child process.
 * @param args The args of the program.
 * @param input Input to the child program as an array of lines.
 *              Each string will be appended with a newline when written to stdin.
 * @param run_in_background Whether to run the program
 *                          in the background or
 *                          wait for the process to complete.
 * @return 0 if there is no error, else -1
 */
int fork_and_run_with_input(
    char** args,
    char** input,
    bool run_in_background
);

/**
 * Creates a fork and runs the program with the given args
 * in the child process.
 * @param args The args of the program.
 * @param run_in_background Whether to run the program
 *                          in the background or
 *                          wait for the process to complete.
 * @return 0 if there is no error, else -1
 */
int fork_and_run_shell(
    char** args,
    bool run_in_background
);

/**
 * Redirects stdout to the given file descriptor.
 * @param fd The file descriptor to redirect stdout to.
 * @return -1 if there was an error,
 *         else a handle to a backup of stdout.
 */
int redirect_stdout(int fd);

/**
 * Sets stdout to the given file descriptor.
 * @param stdout_backup The file descriptor to replace stdout with.
 * @return -1 if there was an error, else 0.
 */
int restore_stdout(int stdout_backup);

/**
 * Redirects stdout to the given file,
 * and runs the given program on a fork.
 * @param args The args of the program.
 *             The first element must be the program name.
 * @param output_file The file to direct stdout to.
 * @param run_in_background If true, the child process will not be waited for.
 * @return -1 if there was an error, else 0.
 */
int redirect_stdout_to_file_then_fork_and_run_shell(
    char** args,
    const char* output_file,
    bool run_in_background
);

/**
 * Redirects stdout to the given file descriptor,
 * and runs the given program on a fork.
 * @param args The args of the program.
 *             The first element must be the program name.
 * @param pipe_for_std_out The file descriptor to direct stdout to.
 * @param run_in_background If true, the child process will not be waited for.
 * @return -1 if there was an error, else 0.
 */
int redirect_stdout_then_fork_and_run_shell(
    char** args,
    int pipe_for_std_out,
    bool run_in_background
);

#endif //PROCESS_UTIL_H
