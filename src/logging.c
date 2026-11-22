#include "logging.h"
#include <stdio.h>
#include <stdlib.h>


uint64_t frame_hash(const void* data, const size_t nbytes) {
    if (data == nullptr && nbytes > 0) {
        fprintf(stderr, "frame_hash: nullptr\n");
        return 0;
    }

    const uint8_t* p = (uint8_t*) data;

    uint64_t h = 14695981039346656037ull;
    for (size_t i = 0; i < nbytes; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return h;
}

void log_init(SampleLog* log, const size_t cap) {
    log->ft = malloc(cap * sizeof(double));
    log->hash = malloc(cap * sizeof(uint64_t));

    if (!log->ft || !log->hash) {
        free(log->ft);
        free(log->hash);
        exit(1);
    }

    log->count = 0;
    log->cap = cap;
}

void log_push(SampleLog* log, const double ft, uint64_t hash) {
    if (log->count == log->cap) {
        log->cap *= 2;
        log->ft = realloc(log->ft, log->cap * sizeof(double));
        log->hash = realloc(log->hash, log->cap * sizeof(uint64_t));

        if (log->ft == nullptr || log->hash == nullptr) {
            exit(100);
        }
    }

    log->ft[log->count] = ft;
    log->hash[log->count] = hash;
    log->count++;
}

int log_save(const SampleLog* log, const char* fp) {
    FILE* f = fopen(fp, "w");
    if (!f) return -1; // return error

    // columns
    fputs("frame,ms,hash\n", f);
    for (uint32_t i = 0; i < log->count; i++) {
        // log line
        fprintf(f, "%u,%.4f,%llu\n", i, log->ft[i], log->hash[i]);
    }
    fclose(f);
    return 0;
}
