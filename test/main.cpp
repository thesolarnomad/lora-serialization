#include "main.h"

#include "helpers.cpp"
#include "../src/LoraEncoder.cpp"

// Inject allocation failures only into LoraMessage, without exhausting the heap.
#include <stdlib.h>
static bool failNextAllocation = false;
static void* testRealloc(void* buffer, size_t size) {
    if (failNextAllocation) {
        failNextAllocation = false;
        return NULL;
    }
    return realloc(buffer, size);
}

#define realloc testRealloc
#include "../src/LoraMessage.cpp"
#undef realloc

#include "test.cpp"
