#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "../file_util.h"

int main() {
    if (sleep(1) != 0) {
        print_to_stderr("Failed to sleep");
        return -1;
    }

    const char *message = "Slept\n";
    write(STDOUT_FILENO, message, strlen(message));
    fflush(stdout);
    return 0;
}
