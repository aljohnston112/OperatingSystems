#include <fcntl.h>
#include <stdbool.h>
#include <stdlib.h>
#include <unistd.h>

#include  "../file_util.h"
#include "../process_util.h"
#include "../status_util.h"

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

int redirect_stdout_to_pipe_then_fork_and_run_program(
    char** args,
    char** input,
    const int pipe_for_std_out,
    const bool run_in_background
) {
    const int stdout_backup = redirect_stdout(pipe_for_std_out);
    if (stdout_backup == -1) {
        goto cleanup;
    }

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        fork_and_run_with_input(
            args,
            input,
            run_in_background
        ),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        restore_stdout(stdout_backup),
        -1,
        cleanup
    );
    return 0;
cleanup:
    restore_stdout(stdout_backup);
    return -1;
}

int redirect_stdout_and_run_program(
    char* test_program,
    char** input,
    int* pipe_for_std_out
) {
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
        pipe(pipe_for_std_out),
        -1,
        print_error_with_errno_string( "Failed to create pipe")
    );

    char* args[2];
    args[0] = test_program;
    args[1] = NULL;

    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
        redirect_stdout_to_pipe_then_fork_and_run_program(
            args,
            input,
            pipe_for_std_out[1],
            true
        ),
        -1,
        print_error_with_errno_string( "Failed to run test program")
    );
    return 0;
}

/**
 * Checks if the read end of a pipe is empty.
 * The write end of the pipe will be closed if it is not closed.
 * @param pipe_for_std_out The pipe to check.
 * @return 0 if the pipe is empty, else -1.
 */
int verify_pipe_is_empty(const int* pipe_for_std_out) {
    if (pipe_for_std_out[1] != -1) {
        IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
            close(pipe_for_std_out[1]),
            -1,
            print_to_stderr("Failed to close write end of pipe")
        );
    }
    char buffer[1];
    const ssize_t read_status = read(
        pipe_for_std_out[0],
        buffer,
        1
    );
    if (read_status == -1 && errno != EBADF) {
        print_to_stderr("pipe had an error");
        return -1;
    }
    if (read_status != 0) {
        print_to_stderr("pipe had data");
        return -1;
    }
    return 0;
}

int verify_file_is_empty(const int file_fd) {
    char buffer[1];
    const ssize_t read_status = read(
        file_fd,
        buffer,
        1
    );
    if (read_status == -1 && errno != EBADF) {
        print_to_stderr("file had an error");
        return -1;
    }
    if (read_status != 0) {
        print_to_stderr("file had data");
        return -1;
    }
    return 0;
}

int verify_string(
    const int pipe_to_read,
    const char* expected
) {
    const size_t buffer_size = (strlen(expected) + 1);
    char* buffer = malloc((sizeof(char)) * buffer_size);
    if (buffer == NULL) {
        print_error_with_errno_string(
            "Failed to allocate buffer"
        );
        goto cleanup;
    }
    buffer[buffer_size - 1] = '\0';

    memset(buffer, 0, buffer_size);

    size_t total_read = 0;

    while (total_read < strlen(expected)) {
        const ssize_t bytes_read = read(pipe_to_read, buffer + total_read, strlen(expected) - total_read);
        if (bytes_read == -1) {
            if (errno == EINTR) continue;
            print_to_stderr("Failed to read from pipe");
            free(buffer);
            return -1;
        }
        if (bytes_read == 0) {
            print_to_stderr("Pipe closed before reading all data");
            free(buffer);
            return -1;
        }
        total_read += bytes_read;
    }

    if (strcmp(buffer, expected) != 0) {
        print_to_stderr("string check failed");
        goto cleanup;
    }

    free(buffer);
    return 0;
cleanup:
    free(buffer);
    return -1;
}

int verify_prompt(int pipe_for_std_out[2]) {
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
        verify_string(pipe_for_std_out[0], ">>"),
        -1,
        print_to_stderr("Prompt not verified")
    );
    return 0;
}

int displays_prompt_at_start(char* test_program) {
    int pipe_for_std_out[2];

    char* input[2] = {"quit", NULL};
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_and_run_program(
            test_program,
            input,
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_prompt(pipe_for_std_out),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        cleanup
    );

    safe_close_pipe(pipe_for_std_out);
    return 0;
cleanup:
    safe_close_pipe(pipe_for_std_out);
    return -1;
}

int bin_command_works(char* test_program) {
    int pipe_for_std_out[2];

    char* input[3] = {"echo 0", "quit", NULL};
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_and_run_program(
            test_program,
            input,
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_prompt(pipe_for_std_out),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_string(
            pipe_for_std_out[0],
            "0\n"
        ),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_prompt(pipe_for_std_out),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        cleanup
    );

    safe_close_pipe(pipe_for_std_out);
    return 0;
cleanup:
    safe_close_pipe(pipe_for_std_out);
    return -1;
}

int get_full_path_to_program(
    const char* program_name,
    char** full_program_path
) {
    char* cwd = getcwd(NULL, 0);
    if (cwd == NULL) {
        print_error_with_errno_string(
            "Failed to get cwd"
        );
        goto cleanup;
    }
    const size_t buffer_size = strlen(cwd) + strlen(program_name) + 2;
    *full_program_path = malloc(sizeof(char) * buffer_size);
    if (*full_program_path == NULL) {
        print_error_with_errno_string(
            "Failed to allocate for program path"
        );
        goto cleanup;
    }
    if (snprintf(*full_program_path,
                 buffer_size,
                 "%s/%s",
                 cwd,
                 program_name) < 0
    ) {
        print_error_with_errno_string(
            "Failed to create program path"
        );
        goto cleanup;
    }
    free(cwd);
    return 0;
cleanup:
    free(cwd);
    free(*full_program_path);
    return -1;
}

int user_program_works(char* test_program) {
    const char* dummy_program = "dummy_program a b c";
    char* user_program = NULL;

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        get_full_path_to_program(
            dummy_program,
            &user_program
        ),
        -1,
        cleanup
    );

    int pipe_for_std_out[2];
    char* input[3] = {user_program, "quit", NULL};
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_and_run_program(
            test_program,
            input,
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_prompt(pipe_for_std_out),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_string(pipe_for_std_out[0], "Dummy\n"),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_prompt(pipe_for_std_out),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        cleanup
    );

    safe_close_pipe(pipe_for_std_out);
    free(user_program);
    return 0;
cleanup:
    safe_close_pipe(pipe_for_std_out);
    free(user_program);
    return -1;
}

int shell_waits_for_bin_command(char* test_program) {
    char* bin_command = "sh -c 'sleep 1; echo \"Hello World\"'";

    int pipe_for_std_out[2];
    char* input[3] = {bin_command, "quit", NULL};
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_and_run_program(
            test_program,
            input,
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_prompt(pipe_for_std_out),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_string(pipe_for_std_out[0], "Hello World\n"),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_prompt(pipe_for_std_out),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        cleanup
    );

    safe_close_pipe(pipe_for_std_out);
    return 0;
cleanup:
    safe_close_pipe(pipe_for_std_out);
    return -1;
}

int shell_waits_for_user_program(char* test_program) {
    const char* sleep_program = "sleep_program";
    char* user_program = NULL;

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        get_full_path_to_program(
            sleep_program,
            &user_program
        ),
        -1,
        cleanup
    );

    int pipe_for_std_out[2];
    char* input[3] = {user_program, "quit", NULL};
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_and_run_program(
            test_program,
            input,
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_prompt(pipe_for_std_out),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_string(pipe_for_std_out[0], "Slept\n"),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_prompt(pipe_for_std_out),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        cleanup
    );

    safe_close_pipe(pipe_for_std_out);
    free(user_program);
    return 0;
cleanup:
    safe_close_pipe(pipe_for_std_out);
    free(user_program);
    return -1;
}

int shell_does_not_wait_for_bin_command(char* test_program) {
    char* bin_command = "sh -c 'sleep 1; echo \"Hello World\"' &";

    int pipe_for_std_out[2];
    char* input[3] = {bin_command, "quit", NULL};
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_and_run_program(
            test_program,
            input,
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_prompt(pipe_for_std_out),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_prompt(pipe_for_std_out),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_string(pipe_for_std_out[0], "Hello World\n"),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        cleanup
    );

    safe_close_pipe(pipe_for_std_out);
    return 0;
cleanup:
    safe_close_pipe(pipe_for_std_out);
    return -1;
}

int shell_does_not_wait_for_user_program(char* test_program) {
    const char* sleep_program = "sleep_program &";
    char* user_program = NULL;

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        get_full_path_to_program(
            sleep_program,
            &user_program
        ),
        -1,
        cleanup
    );

    int pipe_for_std_out[2];
    char* input[3] = {user_program, "quit", NULL};
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_and_run_program(
            test_program,
            input,
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_prompt(pipe_for_std_out),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_prompt(pipe_for_std_out),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_string(pipe_for_std_out[0], "Slept\n"),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        cleanup
    );

    safe_close_pipe(pipe_for_std_out);
    free(user_program);
    return 0;
cleanup:
    safe_close_pipe(pipe_for_std_out);
    free(user_program);
    return -1;
}

int shell_outputs_to_file(char* test_program) {
    const char* output_file = "test_output.txt";
    if (access(output_file, F_OK) == 0) {
        if (remove(output_file) != 0) {
            perror("Error deleting file");
            goto cleanup;
        }
    }

    const char* sleep_program = "dummy_program a b c > test_output.txt";
    char* user_program = NULL;

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        get_full_path_to_program(
            sleep_program,
            &user_program
        ),
        -1,
        cleanup
    );

    int pipe_for_std_out[2];
    char* input[3] = {user_program, "quit", NULL};
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_and_run_program(
            test_program,
            input,
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_prompt(pipe_for_std_out),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_prompt(pipe_for_std_out),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        cleanup
    );

    // Verify file contents
    FILE* file = open_file_for_reading_with_error_check(output_file);
    char* line = NULL;
    size_t buffer_size = 0;
    const size_t line_size = getline(
        &line,
        &buffer_size,
        file
    );
    if (line_size == -1) {
        print_to_stderr("Failed to read line.");
        goto cleanup;
    }
    if (strcmp(line, "Dummy\n") != 0) {
        print_to_stderr("File contents were incorrect");
        goto cleanup;
    }

    safe_close_pipe(pipe_for_std_out);
    free(user_program);
    return 0;
cleanup:
    safe_close_pipe(pipe_for_std_out);
    free(user_program);
    return -1;
}

int history_rotates(char* test_program) {
    int pipe_for_std_out[2];
    char* input[16] = {
        "echo 0",
        "hist",
        "true &",
        "hist",
        "echo 2 > test_output.txt",
        "hist",
        "echo 3 > test_output1.txt &",
        "hist",
        "echo 4 & > test_output2.txt",
        "hist",
        "echo 4",
        "hist",
        "echo 5",
        "hist",
        "quit",
        NULL
    };
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_and_run_program(
            test_program,
            input,
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_string(
            pipe_for_std_out[0],
            ">>"
            "0\n"
            ">>1: echo 0 \n"
            ">>>>2: echo 0 \n"
            "1: true & \n"
            ">>>>3: echo 0 \n"
            "2: true & \n"
            "1: echo 2 > test_output.txt \n"
            ">>>>4: echo 0 \n"
            "3: true & \n"
            "2: echo 2 > test_output.txt \n"
            "1: echo 3 > test_output1.txt & \n"
            ">>>>5: echo 0 \n"
            "4: true & \n"
            "3: echo 2 > test_output.txt \n"
            "2: echo 3 > test_output1.txt & \n"
            "1: echo 4 & > test_output2.txt \n"
            ">>4\n"
            ">>5: true & \n"
            "4: echo 2 > test_output.txt \n"
            "3: echo 3 > test_output1.txt & \n"
            "2: echo 4 & > test_output2.txt \n"
            "1: echo 4 \n"
            ">>5\n"
            ">>5: echo 2 > test_output.txt \n"
            "4: echo 3 > test_output1.txt & \n"
            "3: echo 4 & > test_output2.txt \n"
            "2: echo 4 \n"
            "1: echo 5 \n"
            ">>"
        ),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        cleanup
    );

    FILE* test_file = fopen("test_output.txt", "r");
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_string(fileno(test_file), "2\n"),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_file_is_empty(fileno(test_file)),
        -1,
        cleanup
    );

    FILE* test_file1 = fopen("test_output1.txt", "r");
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_string(fileno(test_file1), "3\n"),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_file_is_empty(fileno(test_file1)),
        -1,
        cleanup
    );

    FILE* test_file2 = fopen("test_output2.txt", "r");
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_string(fileno(test_file2), "4\n"),
        -1,
        cleanup
    );
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_file_is_empty(fileno(test_file2)),
        -1,
        cleanup
    );

    safe_close_pipe(pipe_for_std_out);
    return 0;
cleanup:
    safe_close_pipe(pipe_for_std_out);
    return -1;
}


int repeat_command_works(char* test_program) {
    int pipe_for_std_out[2];
    char* input[16] = {
        "echo 0",
        "echo 1",
        "echo 2",
        "echo 3",
        "echo 4",
        "r 5", // 0
        "r 4", // 2
        "r 3", // 4
        "r 2", // 0
        "r 1", // 0
        "quit",
        NULL
    };
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_and_run_program(
            test_program,
            input,
            pipe_for_std_out
        ),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_string(
            pipe_for_std_out[0],
            ">>0\n"
            ">>1\n"
            ">>2\n"
            ">>3\n"
            ">>4\n"
            ">>0\n"
            ">>2\n"
            ">>4\n"
            ">>2\n"
            ">>2\n"
            ">>"
        ),
        -1,
        cleanup
    );

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        verify_pipe_is_empty(pipe_for_std_out),
        -1,
        cleanup
    );

    safe_close_pipe(pipe_for_std_out);
    return 0;
cleanup:
    safe_close_pipe(pipe_for_std_out);
    return -1;
}

#define CHECK_TEST(func_call, str) \
    do { \
        if ((func_call) != (0)) { \
            print_to_stderr(str); \
        } \
    } while (0)

int main() {
    char* test_program = "../program";
    CHECK_TEST(
        displays_prompt_at_start(test_program),
        "Prompt test failed"
    );
    CHECK_TEST(
        bin_command_works(test_program),
        "Bin command test failed"
    );
    CHECK_TEST(
        user_program_works(test_program),
        "user program test failed"
    );

    // These two tests will only verify the shell waited if the time
    // the sleep program sleeps before printing is greater than
    // the time it takes the shell to print ">>"
    CHECK_TEST(
        shell_waits_for_bin_command(test_program),
        "Bin command wait test failed"
    );
    CHECK_TEST(
        shell_waits_for_user_program(test_program),
        "User program wait test failed"
    );

    // These two tests will only verify the shell did not wait
    // if the time the sleep program sleeps before printing is less
    // than the time it takes the shell to print ">>"
    CHECK_TEST(
        shell_does_not_wait_for_bin_command(test_program),
        "Bin command non-wait test failed"
    );
    CHECK_TEST(
        shell_does_not_wait_for_user_program(test_program),
        "User program non-wait test failed"
    );

    CHECK_TEST(
        shell_outputs_to_file(test_program),
        "Shell redirection test failed"
    );

    CHECK_TEST(
        history_rotates(test_program),
        "History rotation test failed"
    );

    CHECK_TEST(
        repeat_command_works(test_program),
        "Repeat command test failed"
    );
}
