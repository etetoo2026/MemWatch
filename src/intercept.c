#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "tracker.h"

static void* (*real_malloc)(size_t)           = NULL;
static void* (*real_calloc)(size_t, size_t)   = NULL;
static void* (*real_realloc)(void*, size_t)   = NULL;
static void  (*real_free)(void*)              = NULL;

static int initializing = 0;

static void init_hooks(void) {
    if (real_malloc) return;
    initializing = 1;
    real_malloc  = dlsym(RTLD_NEXT, "malloc");
    real_calloc  = dlsym(RTLD_NEXT, "calloc");
    real_realloc = dlsym(RTLD_NEXT, "realloc");
    real_free    = dlsym(RTLD_NEXT, "free");
    initializing = 0;
    tracker_init();
}

void* malloc(size_t size) {
    if (!real_malloc) init_hooks();
    void* ptr = real_malloc(size);
    if (ptr && !initializing) tracker_record_alloc(ptr, size);
    return ptr;
}

void* calloc(size_t nmemb, size_t size) {
    if (!real_calloc) init_hooks();
    void* ptr = real_calloc(nmemb, size);
    if (ptr && !initializing) tracker_record_alloc(ptr, nmemb * size);
    return ptr;
}

void* realloc(void* ptr, size_t size) {
    if (!real_realloc) init_hooks();
    if (ptr && !initializing) tracker_record_free(ptr);
    void* new_ptr = real_realloc(ptr, size);
    if (new_ptr && !initializing) tracker_record_alloc(new_ptr, size);
    return new_ptr;
}

void free(void* ptr) {
    if (!real_free) init_hooks();
    if (ptr && !initializing) tracker_record_free(ptr);
    real_free(ptr);
}

__attribute__((destructor))
static void on_exit(void) {
    tracker_report("memwatch.log");
}
