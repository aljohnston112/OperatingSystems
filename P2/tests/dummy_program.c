#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(const int argc, const char* argv[]) {
    if (argc != 4 ||
        strcmp(argv[1], "a") != 0 ||
        strcmp(argv[2], "b") != 0 ||
        strcmp(argv[3], "c") != 0
    ) {
        return -1;
    }

    const char* message = "Dummy\n";
    write(STDOUT_FILENO, message, strlen(message));
    fflush(stdout);
    return 0;
}
