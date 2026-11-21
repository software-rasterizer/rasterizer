#include "logging.h"
#include <stdio.h>
#include <stdlib.h>

void log_init(SampleLog* log, const size_t cap) {
    log->ft = malloc(cap * sizeof(double));
    log->count = 0;
    log->cap = cap;
}

void log_push(SampleLog* log, const double ft) {
    if (log->count == log->cap) {
        log->cap *= 2;
        log->ft = realloc(log->ft, log->cap * sizeof(double));

        if (log->ft == nullptr) {
            exit(100);
        }
    }
    log->ft[log->count++] = ft;
}

int log_save(const SampleLog* log, const char* fp) {
    FILE* f = fopen(fp, "w");
    if (!f) return -1; // return error

    // columns
    fputs("frame,ms\n",f);
    for (uint32_t i = 0; i < log->count; i++) {
        // log line
        fprintf(f, "%u,%.4f\n", i, log->ft[i]);
    }
    fclose(f);
    return 0;
}