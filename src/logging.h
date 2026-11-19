#pragma once
#include "types.h"

void log_init(SampleLog* log, size_t cap);
void log_push(SampleLog* log, double ft);
int log_save(const SampleLog* log, const char* fp);
