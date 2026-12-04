#pragma once

// threads are created once and saved, part of spinup time

typedef void (*TaskFn)(void* ctx, int thread_idx, int thread_count);

void tp_init(int thread_count);
void tp_shutdown(void);
int tp_thread_count(void);
void tp_run(TaskFn fn, void* ctx);
