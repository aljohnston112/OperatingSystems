#ifndef HISTORY_H
#define HISTORY_H

#include <stddef.h>

static const unsigned char HISTORY_LENGTH = 5;

typedef char** History[5];

/**
 * Initializes the history with NULL entries.
 * @param history The history to initialize.
 */
void initialize_history(History history);

/**
 * Rotates the history,
 * so that the oldest program in the history is deleted and
 * the other programs are moved one slot up.
 * The newest slot (index 0) will be cleared and set to NULL.
 * @param history The history to rotate.
 */
void rotate_history(History history);

/**
 * Rotates the history,
 * and copies the given program into the newest history slot (index 0).
 * @param history The history to rotate and copy the given program into.
 * @param args The program and its' args.
 *             The program name must be in index 0.
 * @param number_of_args The number of arguments in args.
 * @return -1 if there was an error, else 0
 */
int rotate_history_and_copy_args(
    History history,
    char** args,
    size_t number_of_args
);

/**
 * Prints the history to stdout.
 *
 * @param history The history to print.
 */
void print_history(History history);

/**
 * Frees all strings in the given array,
 * then frees the array.
 * @param args The string array to free.
 */
void free_array(char** args);

/**
 * Copies args from the history into new_args.
 *
 * @param history The shell history.
 * @param history_index The index in the history to copy the args from.
 * @param new_args A pointer that will point to the copied args.
 *                 This must be freed via free_args.
 * @param number_of_args A pointer that will point to the number of args in new_args.
 * @return -1 if there was an error, else 0.
 */
int get_args_from_history(
    History history,
    unsigned char history_index,
    char*** new_args,
    size_t* number_of_args
);

/**
 * Frees the memory of all programs in the history.
 * @param history The history to free.
 */
void free_history(const History history);

#endif //HISTORY_H