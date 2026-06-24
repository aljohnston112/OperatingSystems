#ifndef SJF_H
#define SJF_H

#include "process.h"

/**
 * Get the index of the minimum non-zero element.
 *
 * @param elements The array of elements to search.
 * @param size The number of elements.
 * @return The index of the minimum non-zero element.
 *         Otherwise, if all elements are zero, size
 */
size_t get_min(
    const size_t* elements,
    size_t size
);

void perform_sjf(
    Processes processes,
    size_t* times_left
);

#endif //SJF_H
