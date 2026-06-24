#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../file_util.h"
#include "../status_util.h"
#include "instruction_writer.h"

/**
 * These tests could have been done with popen, but I wanted to practice with forks and pipes.
 */

/**
 * Execute the program under test with the given command line args.
 * @param test_program_file_name The file name of the program to be run on the microputer.
 * @param output_file_name The file name of the output file of the program under test.
 */
void exec_program(
    char* test_program_file_name,
    char* output_file_name
) {
    char* args[4];
    char* program_name = "../program";
    args[0] = program_name;
    args[1] = test_program_file_name;
    args[2] = output_file_name;
    args[3] = NULL;
    execv(program_name, args);
}

/**
 * Creates a fork and runs the program under test with the given args in the child process.
 * @param test_program_file_name The file name of the program to be run on the microputer.
 * @param output_file_name The file name of the output file of the program under test.
 * @return 0 if there is no error, else -1
 */
int fork_and_run(
    char* test_program_file_name,
    char* output_file_name
) {
    const pid_t pid = fork();
    if (pid == -1) {
        print_error_with_errno_string("Fork failed");
        return -1;
    }

    if (pid == 0) {
        exec_program(
            test_program_file_name,
            output_file_name
        );
        print_error_with_errno_string("exec failed");
    } else {
        IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
            waitpid(pid, NULL, 0),
            -1,
            print_error_with_errno_string("Failed to wait for child process")
        );
    }

    return 0;
}

int program_too_large_test(void) {
    // Write a 32 instruction program
    char* test_program_file_name = "large_program.bin";
    FILE* file = open_file_for_writing_with_error_check(test_program_file_name);
    if (!file) {
        return -1;
    }
    for (int i = 0; i < 32; i++) {
        IF_RETURN_VALUE_MATCHES_THEN_JUMP(
            write_ldi(file, 16, 200),
            -1,
            cleanup
        );
    }
    fclose(file);
    file = NULL;

    IF_RETURN_VALUE_MATCHES_THEN_RETURN_ERROR(
        fork_and_run(
            test_program_file_name,
            "should_not_exist.out"
        ),
        -1
    );

    return 0;
cleanup:
    fclose(file);
    return -1;
}

/**
 * Checks if the read end of a pipe is empty.
 * @param pipe_for_std_out The pipe to check.
 * @return 0 if the pipe is empty, else -1.
 */
int verify_pipe_is_empty(const int* pipe_for_std_out) {
    const int pipe_flags = fcntl(pipe_for_std_out[0], F_GETFL);
    if (pipe_flags == -1) {
        print_error_with_errno_string("Failed to get pipe flags");
        return -1;
    }
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
        fcntl(pipe_for_std_out[0], F_SETFL, pipe_flags | O_NONBLOCK),
        -1,
        print_error_with_errno_string("Failed to set pipe flags")
    );

    char buffer[1];
    const ssize_t status = read(pipe_for_std_out[0], buffer, 1);
    if (status != -1 || errno != EAGAIN) {
        print_to_stderr("pipe was not empty");
        goto cleanup;
    }

    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
        fcntl(pipe_for_std_out[0], F_SETFL, pipe_flags),
        -1,
        print_error_with_errno_string("Failed to set pipe flags back to default")
    );
    return 0;
cleanup:
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
        fcntl(pipe_for_std_out[0], F_SETFL, pipe_flags),
        -1,
        print_error_with_errno_string("Failed to set pipe flags back to default")
    );
    return -1;
}

int redirect_stdout(int* pipe_for_std_out) {
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
        pipe(pipe_for_std_out),
        -1,
        print_error_with_errno_string( "Failed to create pipe")
    );

    const int stdout_backup = dup(STDOUT_FILENO);
    if (stdout_backup == -1) {
        print_error_with_errno_string("stdout backup failed");
        return -1;
    }
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
        dup2(pipe_for_std_out[1], STDOUT_FILENO),
        -1,
        print_error_with_errno_string("stdout redirect failed")
    );
    return stdout_backup;
}

int restore_stdout(const int stdout_backup) {
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
        dup2(stdout_backup, STDOUT_FILENO),
        -1,
        print_error_with_errno_string("Failed to restore stdout")
    );
    return 0;
}

int redirect_stdout_then_fork_and_run_program(
    char* test_program_file_name,
    char* output_file,
    int* pipe_for_std_out
) {
    const int stdout_backup = redirect_stdout(pipe_for_std_out);
    if (stdout_backup == -1) {
        goto cleanup;
    }

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        fork_and_run(
            test_program_file_name,
            output_file
        ),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_RETURN_ERROR(
        restore_stdout(stdout_backup),
        -1
    );

    return 0;
cleanup:
    IF_RETURN_VALUE_MATCHES_THEN_RETURN_ERROR(
        restore_stdout(stdout_backup),
        -1
    );
    return -1;
}

/**
 * Closes both ends of the given pipe.
 * @param pipefd The pipe to close.
 */
void safe_close_pipe(const int* pipefd) {
    if (pipefd[0] != -1) {
        close(pipefd[0]);
    }
    if (pipefd[1] != -1) {
        close(pipefd[1]);
    }
}

int empty_program_test() {
    // Create the empty program
    char* test_program_file_name = "empty_program.bin";
    FILE* file = open_file_for_writing_with_error_check(test_program_file_name);
    if (!file) {
        return -1;
    }
    fclose(file);
    file = NULL;

    IF_RETURN_VALUE_MATCHES_THEN_RETURN_ERROR(
        fork_and_run(
            test_program_file_name,
            "empty_program.out"
        ),
        -1
    );

    return 0;
}

int unaligned_program_test(void) {
    // Create a program with a one byte (invalid) instruction
    char* test_program_file_name = "unaligned_program.bin";
    FILE* file = open_file_for_writing_with_error_check(test_program_file_name);
    if (!file) {
        return -1;
    }

    const unsigned char unaligned_instruction = 0b11111111;
    if (fwrite(&unaligned_instruction, 1, 1, file) != 1) {
        print_formatted_string_with_errno_string(
            "Failed to write unaligned instruction to file '%s'",
            test_program_file_name
        );
    }
    fclose(file);
    file = NULL;

    IF_RETURN_VALUE_MATCHES_THEN_RETURN_ERROR(
        fork_and_run(
            test_program_file_name,
            "unaligned_program.out"
        ),
        -1
    );

    return 0;
}

int ldi_and_prt_test(void) {
    // Create a program that loads registers 0 to 7 and prints them in that order
    char* test_program_file_name = "ldi_and_prt_test_program.bin";
    FILE* file = open_file_for_writing_with_error_check(test_program_file_name);
    if (!file) {
        goto cleanup;
    }

    for (unsigned char i = 0; i < 8; i++) {
        IF_RETURN_VALUE_MATCHES_THEN_JUMP(
            write_ldi(file, i, i),
            -1,
            cleanup
        );
    }
    for (unsigned char i = 0; i < 8; i++) {
        IF_RETURN_VALUE_MATCHES_THEN_JUMP(
            write_prt(file, i),
            -1,
            cleanup
        );
    }

    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        fflush(file),
        EOF,
        print_formatted_string_with_errno_string(
            "Failed to flush file '%s'",
            test_program_file_name
        ),
        cleanup
    );

    int pipe_for_std_out[2];
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_then_fork_and_run_program(
            test_program_file_name,
            "ldi_and_prt_test_program.out",
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    // Make sure the program output is correct
    char buffer[4];
    buffer[2] = '\0';
    for (int i = 0; i < 8; i++) {
        char str[3];
        if (sprintf(str, "%hhu", i) < 1) {
            print_to_stderr("Error formatting unsigned char.");
            goto cleanup;
        }
        str[1] = '\n';
        str[2] = '\0';
        IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
            read(pipe_for_std_out[0], buffer, 2),
            -1,
            print_to_stderr("Failed to read from pipe."),
            cleanup
        );
        if (strcmp(buffer, str) != 0) {
            print_to_stderr("ldi_and_prt_test failed");
            goto cleanup;
        }
    }

    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        print_to_stderr("ldi_and_prt_test failed"),
        cleanup
    );

    // Clear the program and overwrite it with one that
    // loads registers 8 to 16 and prints them in that order
    file = freopen(NULL, "w", file);
    if (file == NULL) {
        print_formatted_string_with_errno_string(
            "Failed to clear file '%s'",
            test_program_file_name
        );
    }
    for (unsigned char i = 8; i < 16; i++) {
        IF_RETURN_VALUE_MATCHES_THEN_JUMP(
            write_ldi(file, i, i),
            -1,
            cleanup
        );
    }
    for (unsigned char i = 8; i < 16; i++) {
        IF_RETURN_VALUE_MATCHES_THEN_JUMP(
            write_prt(file, i),
            -1,
            cleanup
        );
    }
    fclose(file);
    file = NULL;

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_then_fork_and_run_program(
            test_program_file_name,
            "ldi_and_prt_test_program.out",
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    // Make sure the program output is correct
    buffer[3] = '\0';
    for (int i = 8; i < 16; i++) {
        char str[4];
        if (sprintf(str, "%hhu", i) < 0) {
            print_to_stderr("Error reading from pipe");
            goto cleanup;
        }
        if (i > 9) {
            str[2] = '\n';
            str[3] = '\0';
            IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
                read(pipe_for_std_out[0], buffer, 3),
                -1,
                print_to_stderr("Failed to read from pipe."),
                cleanup
            );

            if (strcmp(buffer, str) != 0) {
                print_to_stderr("ldi_and_prt_test failed");
                goto cleanup;
            }
        } else {
            str[1] = '\n';
            str[2] = '\0';
            if (read(pipe_for_std_out[0], buffer, 2) == -1) {
                print_to_stderr("Failed to read from pipe");
                goto cleanup;
            }

            if (strcmp(buffer, str) != 0) {
                print_to_stderr("ldi_and_prt_test failed");
                goto cleanup;
            }
        }
    }

    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        print_to_stderr("ldi_and_prt_test failed"),
        cleanup
    );

    safe_close_pipe(pipe_for_std_out);
    return 0;

cleanup:
    safe_close_pipe(pipe_for_std_out);
    if (file) {
        fclose(file);
        file = NULL;
    }
    return -1;
}

int add_test(void) {
    // Create a program that loads two registers, adds them, and prints the result.
    char* test_program_file_name = "add_test_program.bin";
    FILE* file = open_file_for_writing_with_error_check(test_program_file_name);
    if (!file) {
        goto cleanup;
    }
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_ldi(file, 0, 250),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_ldi(file, 1, 100),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_add(file, 0, 1, 1),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_prt(file, 1),
        -1,
        cleanup
    );
    fclose(file);
    file = NULL;

    int pipe_for_std_out[2];
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_then_fork_and_run_program(
            test_program_file_name,
            "add_test_program.out",
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    // Make sure the program output is correct
    char str[4];
    if (sprintf(str, "%hhu", (unsigned char)(250 + 100)) < 1) {
        print_to_stderr("Error formatting unsigned char.");
        goto cleanup;
    }
    str[2] = '\n';
    str[3] = '\0';
    char buffer[4];
    buffer[3] = '\0';
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        read(pipe_for_std_out[0], buffer, 3),
        -1,
        print_to_stderr("Failed to read from pipe."),
        cleanup
    );

    if (strcmp(buffer, str) != 0) {
        print_to_stderr("add_test failed");
        goto cleanup;
    }

    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        print_to_stderr("add_test failed"),
        cleanup
    );

    safe_close_pipe(pipe_for_std_out);
    return 0;

cleanup:
    safe_close_pipe(pipe_for_std_out);
    if (file) {
        fclose(file);
        file = NULL;
    }
    return -1;
}

int and_test(void) {
    // Create a program that loads two registers, ands them, and prints the result.
    char* test_program_file_name = "and_test_program.bin";
    FILE* file = open_file_for_writing_with_error_check(test_program_file_name);
    if (!file) {
        goto cleanup;
    }
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_ldi(file, 0, 250),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_ldi(file, 1, 100),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_and(file, 0, 1, 1),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_prt(file, 1),
        -1,
        cleanup
    );
    fclose(file);
    file = NULL;

    int pipe_for_std_out[2];
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_then_fork_and_run_program(
            test_program_file_name,
            "and_test_program.out",
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    // Make sure the program output is correct
    char str[4];
    if (sprintf(str, "%hhu", (unsigned char)(250 & 100)) < 1) {
        print_to_stderr("Error formatting unsigned char.");
        goto cleanup;
    }
    str[2] = '\n';
    str[3] = '\0';
    char buffer[4];
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        read(pipe_for_std_out[0], buffer, 3),
        -1,
        print_to_stderr("Failed to read from pipe."),
        cleanup
    );
    if (strcmp(buffer, str) != 0) {
        print_to_stderr("and_test failed");
        goto cleanup;
    }

    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        print_to_stderr("and_test failed"),
        cleanup
    );

    safe_close_pipe(pipe_for_std_out);
    return 0;

cleanup:
    safe_close_pipe(pipe_for_std_out);
    if (file) {
        fclose(file);
        file = NULL;
    }
    return -1;
}

int or_test(void) {
    // Create a program that loads two registers, ors them, and prints the result.
    char* test_program_file_name = "or_test_program.bin";
    FILE* file = open_file_for_writing_with_error_check(test_program_file_name);
    if (!file) {
        goto cleanup;
    }
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_ldi(file, 0, 250),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_ldi(file, 1, 100),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_or(file, 0, 1, 1),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_prt(file, 1),
        -1,
        cleanup
    );
    fclose(file);
    file = NULL;

    int pipe_for_std_out[2];
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_then_fork_and_run_program(
            test_program_file_name,
            "or_test_program.out",
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    // Make sure the program output is correct
    char str[5];
    if (sprintf(str, "%hhu", (unsigned char)(250 | 100)) < 1) {
        print_to_stderr("Error formatting unsigned char.");
        goto cleanup;
    }
    str[3] = '\n';
    str[4] = '\0';
    char buffer[5];
    buffer[4] = '\0';
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        read(pipe_for_std_out[0], buffer, 4),
        -1,
        print_to_stderr("Failed to read from pipe."),
        cleanup
    );

    if (strcmp(buffer, str) != 0) {
        print_to_stderr("or_test failed");
        goto cleanup;
    }

    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        print_to_stderr("or_test failed"),
        cleanup
    );

    safe_close_pipe(pipe_for_std_out);
    return 0;

cleanup:
    safe_close_pipe(pipe_for_std_out);
    if (file) {
        fclose(file);
        file = NULL;
    }
    return -1;
}

int xor_test(void) {
    // Create a program that loads two registers, xors them, and prints the result.
    char* test_program_file_name = "xor_test_program.bin";
    FILE* file = open_file_for_writing_with_error_check(test_program_file_name);
    if (!file) {
        goto cleanup;
    }
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_ldi(file, 0, 250),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_ldi(file, 1, 100),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_xor(file, 0, 1, 1),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_prt(file, 1),
        -1,
        cleanup
    );
    fclose(file);
    file = NULL;

    int pipe_for_std_out[2];
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_then_fork_and_run_program(
            test_program_file_name,
            "xor_test_program.out",
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    // Make sure the program output is correct
    char str[5];
    if (sprintf(str, "%hhu", (unsigned char)(250 ^ 100)) < 1) {
        print_to_stderr("Error formatting unsigned char.");
        goto cleanup;
    }
    str[3] = '\n';
    str[4] = '\0';
    char buffer[5];
    buffer[4] = '\0';
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        read(pipe_for_std_out[0], buffer, 4),
        -1,
        print_to_stderr("Failed to read from pipe."),
        cleanup
    );

    if (strcmp(buffer, str) != 0) {
        print_to_stderr("xor_test failed");
        goto cleanup;
    }

    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        print_to_stderr("xor_test failed"),
        cleanup
    );

    safe_close_pipe(pipe_for_std_out);
    return 0;

cleanup:
    safe_close_pipe(pipe_for_std_out);
    if (file) {
        fclose(file);
        file = NULL;
    }
    return -1;
}

int rdd_test(void) {
    // Create a program that loads one register with user input, and prints the input.
    char* test_program_file_name = "rdd_test_program.bin";
    FILE* file = open_file_for_writing_with_error_check(test_program_file_name);
    if (!file) {
        goto cleanup;
    }
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_rdd(file, 0),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_prt(file, 0),
        -1,
        cleanup
    );
    fclose(file);
    file = NULL;

    int pipe_for_stdin[2];
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        pipe(pipe_for_stdin),
        -1,
        print_error_with_errno_string("Failed to create pipe"),
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        dup2(pipe_for_stdin[0], STDIN_FILENO),
        -1,
        print_error_with_errno_string("Failed to duplicate stdin"),
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        write(pipe_for_stdin[1], "123\n", strlen("123\n")),
        -1,
        print_error_with_errno_string("Failed to write to stdin pipe"),
        cleanup
    );

    int pipe_for_std_out[2];
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_then_fork_and_run_program(
            test_program_file_name,
            "rdd_test_program.out",
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    // Make sure the program output is correct
    char str[5];
    if (sprintf(str, "%hhu", (unsigned char)123) < 1) {
        print_to_stderr("Error formatting unsigned char");
        goto cleanup;
    }
    str[3] = '\n';
    str[4] = '\0';
    char buffer[5];
    buffer[4] = '\0';
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        read(pipe_for_std_out[0], buffer, 4),
        -1,
        print_to_stderr("Failed to read from pipe."),
        cleanup
    );
    if (strcmp(buffer, str) != 0) {
        print_to_stderr("rdd_test failed");
        goto cleanup;
    }

    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        print_to_stderr("rdd_test failed"),
        cleanup
    );
    safe_close_pipe(pipe_for_std_out);
    return 0;

cleanup:
    safe_close_pipe(pipe_for_std_out);
    if (file) {
        fclose(file);
        file = NULL;
    }
    return -1;
}

int blt_test(void) {
    // Create a program that loads one register with 0,
    // prints the register content,
    // adds 1,
    // and branches back two instructions while the register's value is less than 2.
    char* test_program_file_name = "blt_test_program.bin";
    FILE* file = open_file_for_writing_with_error_check(test_program_file_name);
    if (!file) {
        goto cleanup;
    }
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_ldi(file, 0, 0),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_ldi(file, 1, 1),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_ldi(file, 2, 2),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_prt(file, 0),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_add(file, 0, 1, 0),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        write_blt(file, 0, 2, 6),
        -1,
        cleanup
    );
    fclose(file);
    file = NULL;

    // Make sure the program output is correct
    int pipe_for_std_out[2];
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_then_fork_and_run_program(
            test_program_file_name,
            "blt_test_program.out",
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    // Make sure the program output is correct
    const char* str = "0\n";
    char buffer[3];
    buffer[2] = '\0';
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        read(pipe_for_std_out[0], buffer, 2),
        -1,
        print_to_stderr("Failed to read from pipe."),
        cleanup
    );
    if (strcmp(buffer, str) != 0) {
        print_to_stderr("blt_test failed");
        goto cleanup;
    }
    str = "1\n";
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        read(pipe_for_std_out[0], buffer, 2),
        -1,
        print_to_stderr("Failed to read from pipe."),
        cleanup
    );

    if (strcmp(buffer, str) != 0) {
        print_to_stderr("blt_test failed");
        goto cleanup;
    }

    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        print_to_stderr("blt_test failed"),
        cleanup
    );

    safe_close_pipe(pipe_for_std_out);
    return 0;
cleanup:
    safe_close_pipe(pipe_for_std_out);
    if (file) {
        fclose(file);
        file = NULL;
    }
    return -1;
}

#define CHECK_TEST(func_call, str) \
    do { \
        if ((func_call) != (0)) { \
            print_to_stderr(str); \
        } \
    } while (0)


int main() {
    CHECK_TEST(
        program_too_large_test(),
        "Large program test failed"
    );
    CHECK_TEST(
        empty_program_test(),
        "Empty program test failed"
    );
    CHECK_TEST(
        unaligned_program_test(),
        "Unaligned program test failed"
    );
    CHECK_TEST(
        ldi_and_prt_test(),
        "LDI and PRT test failed"
    );
    CHECK_TEST(
        add_test(),
        "ADD test failed"
    );
    CHECK_TEST(
        and_test(),
        "AND test failed"
    );
    CHECK_TEST(
        or_test(),
        "OR test failed"
    );
    CHECK_TEST(
        xor_test(),
        "XOR test failed"
    );
    CHECK_TEST(
        rdd_test(),
        "RDD test failed"
    );
    CHECK_TEST(
        blt_test(),
        "BLT test failed"
    );
}
