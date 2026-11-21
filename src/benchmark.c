#include "benchmark.h"

#include <float.h>
#include <stdlib.h>
#include <string.h>


double total_time;

/*
 * tris per second
 */

uint64_t tri_count;
double total_triangle_time; // total time
static uint64_t pending_tris;

void record_triangles(const uint64_t tris, const double time) {
    if (total_time > SPINUP_TIME) {
        tri_count += tris;
        total_triangle_time += time;
        pending_tris += tris;
    }
    total_time += time;
}

/*
 * Frame time, FPS and TPS
*/

double ft_samples[SAMPLE_SIZE];
uint64_t ft_counter;
uint64_t frame_count;
double total_frame_time;

// placeholder values
static double min_ft_seen = 1e10;
static double max_ft_seen = 0.0;

// calculate triangles per second
double get_tps() {
    return total_frame_time > 0.0000001 ? (double) tri_count * 1000.0 / total_frame_time : 0.0;
}

/*
 * rolling window stats
 */

static WinSample win_samples[WINDOW_CAP];  // window samples
static uint64_t win_head;
static uint64_t win_count;
static double win_time;  // total time in 500ms window
static uint64_t win_tris;  // triangles in this window
static uint64_t win_pushes;  //


// fetch index of the tail
static uint64_t win_tail() {
    return (win_head + WINDOW_CAP - win_count) % WINDOW_CAP;
}

// remove entry from window, pops tail; remove triangles and time from window stats
static void win_pop() {
    const uint64_t t = win_tail();
    win_time -= win_samples[t].ft;
    win_tris -= win_samples[t].tris;
    win_count--;
}

// calculate sum of to get only last 500ms
static void win_resync() {
    double time = 0;
    uint64_t tris = 0;

    for (uint64_t i = 0; i < win_count; i++) {
        const WinSample* s = &win_samples[(win_tail() + i) % WINDOW_CAP];
        time += s->ft;
        tris += s->tris;
    }

    win_time = time;
    win_tris = tris;
}

static void win_push(const double ft, const uint64_t tris) {
    if (win_count == WINDOW_CAP) win_pop(); // pop oldest

    // insert at win_head
    win_samples[win_head] = (WinSample){ ft, tris };
    win_head = (win_head + 1) % WINDOW_CAP;  // loop around if cap reached
    win_count++;
    win_time += ft;
    win_tris += tris;

    while (win_count > 1 && win_time - win_samples[win_tail()].ft >= WINDOW_MS) win_pop();

    if (++win_pushes % WINDOW_CAP == 0) win_resync();
}

static double current_ft() {
    return win_count ? win_time / (double) win_count : 0.0;
}

static double current_fps() {
    return win_time > 0.0000001 ? (double) win_count * 1000.0 / win_time : 0.0;
}

static double current_tps() {
    return win_time > 0.0000001 ? (double) win_tris * 1000.0 / win_time : 0.0;
}

// push to sample array
void record_frame_time(const double ft) {
    if (ft < 0.0000001) return; // inf; pending_tris kept, they roll into the next entry
    if (total_time < SPINUP_TIME) return; // skip if warmup phase

    // push ft and tris to rolling windows
    win_push(ft, pending_tris);
    pending_tris = 0;

    total_frame_time += ft;
    frame_count++;

    if (ft < min_ft_seen) min_ft_seen = ft;
    if (ft > max_ft_seen) max_ft_seen = ft;

    if (ft_counter < SAMPLE_SIZE) ft_samples[ft_counter++] = ft;
}

double avg_frame_time() {
    return frame_count ? total_frame_time / (double) frame_count : 0.0;
}

double avg_fps() {
    const double ft = avg_frame_time();
    return ft > 0.0000001 ? 1000.0 / ft : 0.0;
}

double min_fps() {
    return max_ft_seen > 0.0000001 ? 1000.0 / max_ft_seen : 0.0;
}

double max_fps() {
    return min_ft_seen < DBL_MAX ? 1000.0 / min_ft_seen : 0.0;
}

/*
 * benchmarking calculations
 */


static double ft_sorted[SAMPLE_SIZE];
static double p95_cache;
static double p99_cache;

static int cmp_double(const void* a, const void* b) {
    const double x = *(const double *) a;
    const double y = *(const double *) b;
    return (x > y) - (x < y);
}

static void refresh_percentiles() {
    memcpy(ft_sorted, ft_samples, ft_counter * sizeof(double));
    qsort(ft_sorted, ft_counter, sizeof(double), cmp_double);

    p95_cache = ft_sorted[(uint64_t) ((double) ft_counter * 0.95)];
    p99_cache = ft_sorted[(uint64_t) ((double) ft_counter * 0.99)];
}

BenchmarkResults get_benchmarks() {
    BenchmarkResults res = { 0 };
    if (ft_counter == 0) return res;

    // refresh percentiles every now and then
    if (p95_cache == 0.0 || frame_count % PERCENTILE_INTERVAL == 0) refresh_percentiles();

    res = (BenchmarkResults){
        .avg_fps = avg_fps(),
        .avg_ft = avg_frame_time(),
        .min_ft = min_ft_seen,
        .max_ft = max_ft_seen,
        .min_fps = min_fps(),
        .max_fps = max_fps(),
        .frames = frame_count,
        .sample_count = ft_counter,
        .tri_count = tri_count,
        .avg_tps = get_tps(),
        .p95 = p95_cache,
        .p99 = p99_cache,
        .current_fps = current_fps(),
        .current_ft = current_ft(),
        .current_tps = current_tps()
    };

    return res;
}
