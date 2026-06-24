#include "process_util.h"

#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "file_util.h"
#include "status_util.h"

int fork_and_run(
    char** args,
    const bool run_in_background
) {
    const pid_t pid = fork();
    if (pid == -1) {
        print_error_with_errno_string("Fork failed");
        return -1;
    }

    if (pid == 0) {
        execv(args[0], args);
        print_formatted_string_with_errno_string(
            "exec failed to execute '%s'",
            args[0]
        );
        exit(-1);
    }

    if (!run_in_background) {
        IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
            waitpid(pid, NULL, 0),
            -1,
            print_error_with_errno_string(
                "Failed to wait for child process"
            )
        );
    }

    return 0;
}

int fork_and_run_with_input(
    char** args,
    char** input,
    const bool run_in_background
) {
    int pipe_fds[2];
    if (pipe(pipe_fds) == -1) {
        print_error_with_errno_string("Pipe failed");
        return -1;
    }

    const pid_t pid = fork();
    if (pid == -1) {
        print_error_with_errno_string("Fork failed");
        return -1;
    }

    if (pid == 0) {
        dup2(pipe_fds[0], fileno(stdin));
        execv(args[0], args);
        print_formatted_string_with_errno_string(
            "exec failed to execute '%s'",
            args[0]
        );
        exit(-1);
    }

    if (input != NULL) {
        dup2(pipe_fds[1], STDOUT_FILENO);
        size_t i = 0;
        while (input[i] != NULL) {
            write(pipe_fds[1], input[i], strlen(input[i]));
            write(pipe_fds[1], "\n", 1);
            i++;
        }
    }

    if (!run_in_background) {
        IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
            waitpid(pid, NULL, 0),
            -1,
            print_error_with_errno_string(
                "Failed to wait for child process"
            )
        );
    }

    return 0;
}

int fork_and_run_shell(
    char** args,
    const bool run_in_background
) {
    if (args == NULL || args[0] == NULL) {
        return 0;
    }

    char* path = strdup(args[0]);
    if (path == NULL) {
        print_error_with_errno_string(
            "Failed to create path"
        );
        goto cleanup;
    }

    if (args[0][0] != '/') {
        const char * bin_path = "/bin/";
        const size_t path_length = strlen(path);
        free(path);
        path = malloc(path_length + strlen(bin_path) + 1);
        if (path == NULL) {
            print_error_with_errno_string(
                "Failed to create path"
            );
            goto cleanup;
        }
        const int status = sprintf(path, "%s%s", bin_path, args[0]);
        if (status < 0) {
            print_error_with_errno_string(
                "Failed to create path to bin '%s'"
            );
            goto cleanup;
        }
        args[0] = strdup(path);
    }

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        fork_and_run(
            args,
            run_in_background
        ),
        -1,
        cleanup
    );

    free(path);
    return 0;
cleanup:
    free(path);
    return -1;
}

int redirect_stdout(const int fd) {
    const int stdout_backup = dup(STDOUT_FILENO);
    if (stdout_backup == -1) {
        print_error_with_errno_string("stdout backup failed");
        return -1;
    }
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
        dup2(fd, STDOUT_FILENO),
        -1,
        print_error_with_errno_string(
            "stdout redirect failed"
        )
    );
    return stdout_backup;
}

int restore_stdout(const int stdout_backup) {
    IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
        dup2(stdout_backup, STDOUT_FILENO),
        -1,
        print_error_with_errno_string(
            "Failed to restore stdout"
        )
    );
    return 0;
}

int redirect_stdout_to_file_then_fork_and_run_shell(
    char** args,
    const char* output_file,
    const bool run_in_background
) {
    FILE* file = open_file_for_writing_with_error_check(output_file);
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        redirect_stdout_then_fork_and_run_shell(
            args,
            fileno(file),
            run_in_background
        ),
        -1,
        cleanup
    );
    fflush(file);

    fclose(file);
    return 0;
cleanup:
    fclose(file);
    return -1;
}

int redirect_stdout_then_fork_and_run_shell(
    char** args,
    const int pipe_for_std_out,
    const bool run_in_background
) {
    const int stdout_backup = redirect_stdout(pipe_for_std_out);
    if (stdout_backup == -1) {
        goto cleanup;
    }

    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        fork_and_run_shell(
            args,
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
