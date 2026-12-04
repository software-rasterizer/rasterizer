#include "threadpool.h"

#include <immintrin.h>
#include <stdint.h>
#include <stdlib.h>
#include <SDL3/SDL_atomic.h>
#include <SDL3/SDL_mutex.h>
#include <SDL3/SDL_thread.h>

// time to keep thread busy in ms even without load
#define SPIN_ITERATIONS 4000

static struct {
    SDL_Thread** threads;
    int count;

    SDL_Mutex* mutex;
    SDL_Condition* start_cv;
    SDL_Condition* done_cv;

    SDL_AtomicInt generation; // bumped once per tp_run
    SDL_AtomicInt pending; // workers still busy with the current generation
    SDL_AtomicInt quit;

    TaskFn fn;
    void* ctx;
} pool = { .count = 1 };

static int worker_main(void* arg) {
    const int idx = (int) (intptr_t) arg;
    int seen = 0;

    for (;;) {
        int spins = 0;
        while (SDL_GetAtomicInt(&pool.generation) == seen && !SDL_GetAtomicInt(&pool.quit) && spins < SPIN_ITERATIONS) {
            _mm_pause();
            spins++;
        }

        SDL_LockMutex(pool.mutex);
        while (SDL_GetAtomicInt(&pool.generation) == seen && !SDL_GetAtomicInt(&pool.quit)) {
            SDL_WaitCondition(pool.start_cv, pool.mutex);
        }
        SDL_UnlockMutex(pool.mutex);

        if (SDL_GetAtomicInt(&pool.quit)) {
            return 0;
        }

        seen = SDL_GetAtomicInt(&pool.generation);
        SDL_MemoryBarrierAcquire();
        pool.fn(pool.ctx, idx, pool.count);

        // last one out wakes the main thread (signal under the lock so the wake-up can't be lost)
        if (SDL_AddAtomicInt(&pool.pending, -1) == 1) {
            SDL_LockMutex(pool.mutex);
            SDL_SignalCondition(pool.done_cv);
            SDL_UnlockMutex(pool.mutex);
        }
    }
}

void tp_init(int thread_count) {
    if (thread_count < 1) thread_count = 1;
    tp_shutdown();

    pool.count = thread_count;
    if (thread_count == 1) return; // run everything inline

    pool.mutex = SDL_CreateMutex();
    pool.start_cv = SDL_CreateCondition();
    pool.done_cv = SDL_CreateCondition();
    SDL_SetAtomicInt(&pool.generation, 0);
    SDL_SetAtomicInt(&pool.pending, 0);
    SDL_SetAtomicInt(&pool.quit, 0);

    pool.threads = calloc(thread_count, sizeof(SDL_Thread*));
    for (int i = 1; i < thread_count; i++) {
        pool.threads[i] = SDL_CreateThread(worker_main, "raster-worker", (void*) (intptr_t) i);
    }
}

void tp_shutdown(void) {
    if (pool.threads == nullptr) {
        pool.count = 1;
        return;
    }

    SDL_LockMutex(pool.mutex);
    SDL_SetAtomicInt(&pool.quit, 1);
    SDL_BroadcastCondition(pool.start_cv);
    SDL_UnlockMutex(pool.mutex);

    for (int i = 1; i < pool.count; i++) {
        SDL_WaitThread(pool.threads[i], nullptr);
    }

    free(pool.threads);
    pool.threads = nullptr;
    SDL_DestroyCondition(pool.start_cv);
    SDL_DestroyCondition(pool.done_cv);
    SDL_DestroyMutex(pool.mutex);
    pool.count = 1;
}

int tp_thread_count(void) {
    return pool.count;
}

void tp_run(const TaskFn fn, void* ctx) {
    if (pool.count == 1) {
        fn(ctx, 0, 1);
        return;
    }

    SDL_LockMutex(pool.mutex);
    pool.fn = fn;
    pool.ctx = ctx;
    SDL_SetAtomicInt(&pool.pending, pool.count - 1);
    SDL_MemoryBarrierRelease();
    SDL_AddAtomicInt(&pool.generation, 1);
    SDL_BroadcastCondition(pool.start_cv);
    SDL_UnlockMutex(pool.mutex);

    // main thread does its share too
    fn(ctx, 0, pool.count);

    int spins = 0;
    while (SDL_GetAtomicInt(&pool.pending) > 0 && spins < SPIN_ITERATIONS) {
        _mm_pause();
        spins++;
    }

    SDL_LockMutex(pool.mutex);
    while (SDL_GetAtomicInt(&pool.pending) > 0) {
        SDL_WaitCondition(pool.done_cv, pool.mutex);
    }
    SDL_UnlockMutex(pool.mutex);
    SDL_MemoryBarrierAcquire();
}
