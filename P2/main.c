#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "file_util.h"
#include "history.h"
#include "process_util.h"
#include "status_util.h"

/**
 * Runs the given program.
 * @param args The program and its' arguments.
 * @param number_of_args The number of arguments in args.
 * @return -1 if there was an error, else 0.
 */
int run_program(char** args, const size_t number_of_args) {
    // Check if we need to run in background or redirect to a file
    bool run_in_background = false;
    size_t ampersand_i = 0;
    const char* output_file = NULL;
    for (size_t i = 0; i < number_of_args; i++) {
        if (!run_in_background && strcmp(args[i], "&") == 0) {
            ampersand_i = i;
            run_in_background = true;
        }
        if (strcmp(args[i], ">") == 0) {
            i++;
            if (i < number_of_args) {
                output_file = args[i];
            }
            args[i - 1] = NULL;
        }
        if (run_in_background) {
            args[ampersand_i] = NULL;
        }
    }

    // Run the program
    if (output_file != NULL) {
        IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
            redirect_stdout_to_file_then_fork_and_run_shell(
                args,
                output_file,
                run_in_background
            ),
            -1,
            print_to_stderr("Failed to run program")
        );
    } else {
        IF_RETURN_VALUE_MATCHES_THEN_RUN_FUNCTION_AND_RETURN_ERROR(
            fork_and_run_shell(
                args,
                run_in_background
            ),
            -1,
            print_to_stderr("Failed to run program")
        );
    }
    return 0;
}

/**
 * Tries to run the program provided in args.
 * @param history The shell history.
 * @param args The program and its' arguments.
 *             The first argument must be the program name.
*              All args that follow except for & and > [filename]
 *             are used as arguments for the program.
 *             Arguments after & or > [filename] will be ignored.
 * @param number_of_args The number of arguments in args.
 * @return -1 if there was an error, else 0.
 */
int try_run_program(
    History history,
    char** args,
    const size_t number_of_args
) {
    IF_RETURN_VALUE_MATCHES_THEN_RETURN_ERROR(
        rotate_history_and_copy_args(
            history,
            args,
            number_of_args
        ),
        -1
    );

    IF_RETURN_VALUE_MATCHES_THEN_RETURN_ERROR(
        run_program(args, number_of_args),
        -1
    );
    return 0;
}

/**
 * Runs the history command.
 * @param history The shell history.
 * @param args The arguments of the history command.
 *             The first argument is ignored.
 * @param number_of_args The number of arguments in args.
 * @return
 */
int run_history_command(
    History history,
    char** args,
    const size_t number_of_args
) {
    if (number_of_args < 2) {
        print_to_stderr(
            "At least one argument is expected for the r command"
        );
        return 0;
    }

    // Extract the history index
    const char* input_format = "%hhu";
    unsigned char input;
    if (sscanf(args[1], input_format, &input) != 1) {
        print_to_stderr(
            "Invalid argument to r; must be a number between 1 and 5"
        );
        return 0;
    }

    char** new_args;
    size_t number_of_history_args;
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        get_args_from_history(
            history,
            input,
            &new_args,
            &number_of_history_args
        ),
        -1,
        cleanup
    );
    if (new_args == NULL || number_of_history_args == 0) {
        return 0;
    }

    // Use the new args
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        try_run_program(
            history,
            new_args,
            number_of_history_args
        ),
        -1,
        cleanup
    );

    free_array(new_args);
    return 0;
cleanup:
    free_array(new_args);
    return -1;
}

/**
 * Tries to run the args as a command or program.
 * The first arg must be the command or program name,
 * All args that follow except for & and > [filename]
 * are used as arguments for the program.
 * Arguments after & or > [filename] will be ignored.
 * @param history The shell history.
 * @param args The program arguments.
 * @param number_of_args The number of arguments in args.
 * @param quit A pointer that will be set to false
 *             if the given line represents the quit command.
 * @return -1 if there was an error, else 0.
 */
int attempt_to_run_user_provided_args(
    History history,
    char** args,
    const size_t number_of_args,
    bool* quit
) {
    *quit = false;
    if (number_of_args == 0) {
        return 0;
    }

    if (strcasecmp(args[0], "hist") == 0) {
        print_history(history);
    } else if (strcasecmp(args[0], "quit") == 0) {
        *quit = true;
    } else if (strcasecmp(args[0], "r") == 0) {
        IF_RETURN_VALUE_MATCHES_THEN_RETURN_ERROR(
            run_history_command(
                history,
                args,
                number_of_args
            ),
            -1
        );
    } else {
        IF_RETURN_VALUE_MATCHES_THEN_RETURN_ERROR(
            try_run_program(
                history,
                args,
                number_of_args
            ),
            -1
        );
    }

    return 0;
}

/**
 * Extracts the args from the given line.
 * The args are pointers to the line,
 * so when the line if freed,
 * the args will become invalid!
 * It is up to the caller to free the args array!
 * @param line The line to parse the args from.
 * @param line_size The number of characters in the line.
 * @param args A pointer to which the args will be returned.
 *             A NULL terminated list of strings.
 * @param number_of_args A pointer to which the number of args
 *                       in the args array will be returned.
 * @return -1 if there was an error, else 0.
 */
int parse_args(
    char* line,
    const size_t line_size,
    char*** args,
    size_t* number_of_args
) {
    // Skip leading space
    size_t i = 0;
    bool is_space = true;
    while (is_space && i < line_size) {
        if (!isspace(line[i])) {
            is_space = false;
        }
        i++;
    }
    i--;
    const size_t index_of_first_char = i;

    // Count the number of args
    *number_of_args = 0;
    bool in_string = false;
    bool previous_is_space = true;
    bool is_single_quote = false;

    while (i < line_size) {
        // Because malloc(0) has non-portable behavior
        // malloc(1) will be used when there are no args
        if (!in_string && isspace(line[i]) && !previous_is_space) {
            // New arg
            previous_is_space = true;
            (*number_of_args)++;
        } else if (!in_string && !isspace(line[i])) {
            previous_is_space = false;
        }
        if (line[i] == '"') {
            if (!in_string) {
                is_single_quote = false;
            }
            if (!is_single_quote) {
                in_string = !in_string;
            }
        } else if (line[i] == '\'') {
            if (!in_string) {
                is_single_quote = true;
            }
            if (is_single_quote) {
                in_string = !in_string;
            }
        }
        i++;
    }

    // Allocate the array for the args and NULL at the end
    *args = malloc(
        sizeof(char*) * (*number_of_args + 1)
    );
    if (*args == NULL) {
        print_error_with_errno_string(
            "Failed to allocate space for arguments"
        );
        return -1;
    }

    // Add references to the args and null terminate them
    size_t current_arg = 0;
    i = index_of_first_char;
    in_string = false;
    is_single_quote = false;
    while (i < line_size) {
        // Add reference to the arg
        (*args)[current_arg++] = &line[i];
        while ((!isspace(line[i]) || in_string) && (i < line_size)) {
            if (line[i] == '"') {
                if (!in_string) {
                    is_single_quote = false;
                    if (i + 1 < line_size) {
                        // Skip the quote
                        current_arg--;
                        (*args)[current_arg++] = &line[i + 1];
                    }
                } else if (!is_single_quote) {
                    // End of string
                    line[i] = '\0';
                }
                if (!is_single_quote) {
                    in_string = !in_string;
                }
            } else if (line[i] == '\'') {
                if (!in_string) {
                    is_single_quote = true;
                    if (i + 1 < line_size) {
                        // Skip the quote
                        current_arg--;
                        (*args)[current_arg++] = &line[i + 1];
                    }
                } else if (is_single_quote) {
                    // End of string
                    line[i] = '\0';
                }
                if (is_single_quote) {
                    in_string = !in_string;
                }
            }
            i++;
        }
        // End of arg
        line[i++] = '\0';

        // Skip white space
        while (i < line_size && isspace(line[i])) {
            line[i++] = '\0';
        }
    }

    // End the array
    (*args)[(*number_of_args)] = NULL;

    // Handle case where there are no args
    if ((*number_of_args) == 1 && strcmp((*args)[0], "") == 0) {
        (*number_of_args) = 0;
        free(*args);
        *args = NULL;
    }
    return 0;
}

/**
 * Attempts to parse the given line and
 * run the command or program it represents
 * passing along args in the line.
 * @param history The shell history.
 * @param line The line to attempt to parse and run.
 * @param line_size The number of characters in the given line.
 * @param quit A pointer that will be set to false
 *             if the given line represents the quit command.
 * @return -1 if there was an error, else 0.
 */
int attempt_to_execute_line(
    History history,
    char* line,
    const size_t line_size,
    bool* quit
) {
    // Parse the args
    char** args = NULL;
    size_t number_of_args;
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        parse_args(
            line,
            line_size,
            &args,
            &number_of_args
        ),
        -1,
        cleanup
    );

    // Try to use the args
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        attempt_to_run_user_provided_args(
            history,
            args,
            number_of_args,
            quit
        ),
        -1,
        cleanup
    );
    free(args);
    return 0;
cleanup:
    free(args);
    return -1;
}

/**
 * Starts the shell.
 * @param history The history to be used with the shell.
 * @return -1 if there was an error, else 0.
 */
int start_shell(History history) {
    char* line = NULL;
    bool quit = false;
    while (!quit) {
        // Print the prompt
        printf(">>");
        fflush(stdout);

        // Get next line from stdin
        line = NULL;
        size_t buffer_size = 0;
        const size_t line_size = getline(
            &line,
            &buffer_size,
            stdin
        );
        if (line_size == -1) {
            print_to_stderr("Failed to read line");
            goto cleanup;
        }

        // Try to execute the line
        IF_RETURN_VALUE_MATCHES_THEN_JUMP(
            attempt_to_execute_line(
                history,
                line,
                line_size,
                &quit
            ),
            -1,
            cleanup
        );
        free(line);
    }
    return 0;
cleanup:
    free(line);
    return -1;
}

/**
 * A simple shell that can be used to run programs in the /bin folder
 * or user defined programs given their full path.
 *
 * Arguments to the programs are supported via
 * whitespace separated arguments provided on the same line
 * as the program name.
 * The arguments must appear after the program name and
 * some whitespace.
 *
 * If & is provided as an argument,
 * the shell will run the program in the background,
 * and any arguments provided after it will be ignored
 * unless they are for redirection.
 *
 * If > is provided as an argument,
 * stdout will be redirected to a file.
 * The file will have the name of the next argument, and
 * will be created in the directory the shell is run in.
 *
 * In addition to programs,
 * the hist command can be used to display up to
 * the last 5 programs that were run.
 *
 * There is also an r command that can be used
 * to rerun a program in the history.
 * It takes a number between 1 and 5 as an argument.
 * The number is an index into the history,
 * and is used to determine which program in history to run.
 *
 * Finally, there is the quit command which is used
 * to quit the shell.
 *
 * @return -1 if there was an error, else 0.
 */
int main() {
    History history;
    initialize_history(history);
    IF_RETURN_VALUE_MATCHES_THEN_JUMP(
        start_shell(history),
        -1,
        error
    );

    free_history(history);
    return 0;
error:
    free_history(history);
    return -1;
}
