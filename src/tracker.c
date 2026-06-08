#define _GNU_SOURCE
#include "tracker.h"
#include <execinfo.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>

#define MAX_ENTRIES 1048576
#define STACK_DEPTH 8

typedef struct {
    void*  ptr;
    size_t size;
    void*  stack[STACK_DEPTH];
    int    stack_depth;
    int    freed;
} AllocEntry;

static AllocEntry* entries    = NULL;
static size_t      entry_count = 0;
static size_t      capacity    = 0;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static size_t total_allocated = 0;
static size_t total_freed     = 0;

void tracker_init(void) {
    capacity = 4096;
    entries  = (AllocEntry*)malloc(capacity * sizeof(AllocEntry));
    memset(entries, 0, capacity * sizeof(AllocEntry));
}

static AllocEntry* find_free_slot(void) {
    if (entry_count >= MAX_ENTRIES) return NULL;
    if (entry_count >= capacity) {
        capacity *= 2;
        entries = realloc(entries, capacity * sizeof(AllocEntry));
    }
    return &entries[entry_count++];
}

void tracker_record_alloc(void* ptr, size_t size) {
    if (!entries) return;
    pthread_mutex_lock(&lock);
    AllocEntry* e = find_free_slot();
    if (e) {
        e->ptr   = ptr;
        e->size  = size;
        e->freed = 0;
        e->stack_depth = backtrace(e->stack, STACK_DEPTH);
        total_allocated += size;
    }
    pthread_mutex_unlock(&lock);
}

void tracker_record_free(void* ptr) {
    if (!entries || !ptr) return;
    pthread_mutex_lock(&lock);
    for (size_t i = 0; i < entry_count; i++) {
        if (entries[i].ptr == ptr && !entries[i].freed) {
            entries[i].freed = 1;
            total_freed += entries[i].size;
            break;
        }
    }
    pthread_mutex_unlock(&lock);
}

void tracker_report(const char* output_path) {
    if (!entries) return;
    FILE* f = fopen(output_path, "w");
    if (!f) f = stderr;

    size_t live_bytes = total_allocated - total_freed;
    fprintf(f, "=== MemWatch Report ===\n");
    fprintf(f, "Total allocated: %zu bytes\n", total_allocated);
    fprintf(f, "Total freed:     %zu bytes\n", total_freed);
    fprintf(f, "Live (leaked):   %zu bytes\n\n", live_bytes);

    for (size_t i = 0; i < entry_count; i++) {
        if (!entries[i].freed) {
            char** syms = backtrace_symbols(entries[i].stack, entries[i].stack_depth);
            fprintf(f, "LEAK %zu bytes @ %p\n", entries[i].size, entries[i].ptr);
            for (int j = 2; j < entries[i].stack_depth; j++)
                fprintf(f, "  %s\n", syms ? syms[j] : "?");
            free(syms);
        }
    }

    if (f != stderr) fclose(f);
}
