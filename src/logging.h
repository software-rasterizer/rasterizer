#pragma once
#include "types.h"

uint64_t frame_hash(const void *data, size_t nbytes);
void log_init(SampleLog* log, size_t cap);
void log_push(SampleLog* log, double ft, uint64_t hash);
int log_save(const SampleLog* log, const char* fp);