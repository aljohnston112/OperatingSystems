#ifndef RR_H
#define RR_H

#include <stddef.h>

#include "process.h"

typedef struct {
    size_t process_number;
    size_t time_left;
} RoundRobinProcess;

void perform_rr(
    Processes processes,
    size_t rr_quantum,
    RoundRobinProcess* times_left
);

#endif //RR_H