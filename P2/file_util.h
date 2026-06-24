#ifndef FILE_UTIL_H
#define FILE_UTIL_H

#include <errno.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>

/**
 * Write the given message to stderr and follows it with the error message provided by strerror.
 * @param message
 */
static inline void print_error_with_errno_string(const char* message) {
    fprintf(
        stderr,
        "%s : %s\n",
        message,
        strerror(errno)
    );
}

/**
 * Write a formatted error message to stderr and append the error message provided by strerror.
 * @param format The format string
 * @param ... Variable arguments to be formatted.
 */
static inline void print_formatted_string_with_errno_string(const char* format, ...) {
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);

    fprintf(stderr, " : %s\n", strerror(errno));
}

/**
 * Opens a file under the current directory with the given name with the ability to write bytes to it.
 * If the file does not exist, it will be created.
 * Otherwise, it will be cleared.
 * If there is an error when trying to open the file, it will be printed to stderr.
 * @param file_name The name of the file to open.
 * @return A pointer to the open file, or, if there was a problem opening the file, NULL.
 */
static inline FILE* open_file_for_writing_with_error_check(const char* file_name) {
    FILE* file = fopen(file_name, "wb");
    if (!file) {
        fprintf(
            stderr,
            "Failed to open output file '%s': %s\n",
            file_name,
            strerror(errno)
        );
        return NULL;
    }
    return file;
}

/**
 * Opens a file under the current directory with the given name with the ability to read bytes from it.
 * If there is an error when trying to open the file, it will be printed to stderr.
 * @param file_name The name of the file to open.
 * @return A pointer to the open file, or, if there was a problem opening the file, NULL.
 */
static inline FILE* open_file_for_reading_with_error_check(const char* file_name) {
    FILE* file = fopen(file_name, "rb");
    if (!file) {
        fprintf(
            stderr,
            "Failed to open input file '%s': %s\n",
            file_name,
            strerror(errno)
        );
        return NULL;
    }
    return file;
}

/**
 * Write the given message to stderr.
 * @param message
 */
static inline void print_to_stderr(const char* message) {
    fprintf(
        stderr,
        "%s\n",
        message
    );
}

#endif //FILE_UTIL_H
