#pragma once
#include <stddef.h>

void tracker_init(void);
void tracker_record_alloc(void* ptr, size_t size);
void tracker_record_free(void* ptr);
void tracker_report(const char* output_path);
