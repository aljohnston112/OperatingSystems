#ifndef FILE_UTIL_H
#define FILE_UTIL_H

#include <errno.h>
#include <stdarg.h>
#include <string.h>
#include <stdio.h>

/**
 * Write the given message to stderr.
 *
 * @param message
 */
static inline void print_to_stderr(const char* message) {
    fprintf(
        stderr,
        "%s\n",
        message
    );
}

/**
 * Write a formatted error message to stderr with
 * the error message provided by strerror appended.
 *
 * @param format The format string
 * @param ... Variable arguments to be formatted.
 */
static inline void printf_with_errno_string(const char* format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);

    fprintf(stderr, " : %s\n", strerror(errno));
}

/**
 * Opens a file under the current directory with the
 * given name with the ability to read bytes from it.
 * If there is an error when trying to open the file,
 * it will be printed to stderr and NULL will be returned.
 *
 * @param file_name The name of the file to open.
 * @return A pointer to the open file, or,
 *         if there was a problem opening the file, NULL.
 */
static inline FILE* fopen_for_reading_with_error_check(const char* file_name) {
    FILE* file = fopen(file_name, "rb");
    if (!file) {
        printf_with_errno_string(
            "Failed to open file for reading '%s'\n",
            file_name
        );
        file = NULL;
    }
    return file;
}

#endif //FILE_UTIL_H