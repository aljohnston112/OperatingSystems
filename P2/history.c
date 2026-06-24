#include "history.h"

#include <stddef.h>
#include <stdlib.h>

#include "file_util.h"

void initialize_history(History history) {
    for (size_t i = 0; i < HISTORY_LENGTH; i++) {
        history[i] = NULL;
    }
}

void rotate_history(History history) {
    // Delete oldest history
    size_t i = 0;
    if (history[HISTORY_LENGTH - 1] != NULL) {
        // Delete every arg
        while (history[HISTORY_LENGTH - 1][i] != NULL) {
            free(history[HISTORY_LENGTH - 1][i]);
            i++;
        }
    }
    free(history[HISTORY_LENGTH - 1]);

    // Rotate the rest
    for (i = HISTORY_LENGTH - 1; i > 0; i--) {
        history[i] = history[i - 1];
    }
    history[0] = NULL;
}

int rotate_history_and_copy_args(
    History history,
    char** args,
    const size_t number_of_args
) {
    rotate_history(history);

    // Find oldest available history slot
    unsigned char history_index = 0;
    size_t i;
    for (i = 0; i < HISTORY_LENGTH; i--) {
        if (history[i] == NULL) {
            history_index = i;
            break;
        }
    }

    // Allocate room for args
    history[history_index] = malloc(
        sizeof(char*) * (number_of_args + 1)
    );
    if (history[history_index] == NULL) {
        print_error_with_errno_string(
            "Failed to allocate memory for history"
        );
        return -1;
    }

    // Copy the args
    for (i = 0; i < number_of_args; i++) {
        history[history_index][i] = strdup(args[i]);
        if (history[history_index][i] == NULL) {
            print_error_with_errno_string(
                "Failed to copy args"
            );
            goto cleanup;
        }
    }
    history[history_index][number_of_args] = NULL;
    return 0;
cleanup:
    free_array(history[history_index]);
    history[history_index] = NULL;
    return -1;
}

void print_history(History history) {
    for (size_t i = HISTORY_LENGTH; i > 0; i--) {
        if (history[i - 1] != NULL) {
            printf("%lu: ", i);

            // Print the args
            size_t j = 0;
            while (history[i - 1][j] != NULL) {
                printf("%s ", history[i - 1][j]);
                j++;
            }
            printf("\n");
        }
    }
}

void free_array(char** args) {
    size_t i = 0;
    while (args[i] != NULL) {
        free(args[i]);
        i++;
    }
    free(args);
}

int get_args_from_history(
    History history,
    const unsigned char history_index,
    char*** new_args,
    size_t* number_of_args
) {
    (*new_args) = NULL;
    (*number_of_args) = 0;

    if ((history_index < 1) | (history_index > 5)) {
        print_to_stderr(
            "Invalid argument to r; must be a number between 1 and 5"
        );
        return 0;
    }

    char** history_args = history[history_index - 1];
    if (history_args == NULL) {
        print_to_stderr(
            "Invalid argument to r; no history at given index"
        );
        return 0;
    }

    // Count the number of new args
    *number_of_args = 0;
    while (history_args[*number_of_args] != NULL) {
        (*number_of_args)++;
    }

    // History args must be copied over because
    // history rotation might delete them
    (*new_args) = malloc(sizeof(char*) * (*number_of_args + 1));
    for (size_t i = 0; i < *number_of_args; i++) {
        (*new_args)[i] = strdup(history_args[i]);
        if ((*new_args)[i] == NULL) {
            print_error_with_errno_string(
                "Failed to copy args"
            );
            goto cleanup;
        }
    }
    (*new_args)[*number_of_args] = NULL;

    return 0;
cleanup:
    free_array(*new_args);
    (*new_args) = NULL;
    (*number_of_args) = 0;
    return -1;
}

void free_history(const History history) {
    for (size_t i = 0; i < HISTORY_LENGTH; i++) {
        if (history[i] != NULL) {
            free_array(history[i]);
        }
    }
}
