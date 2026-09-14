#include "benchmark.h"

#include <stdio.h>


/*
 * binary search and insert thing
 */

// bin search for value
uint64_t binary_search(double array[], const double item, const uint64_t low, const uint64_t high) {
    if (high <= low) {
        return item > array[low] ? low + 1 : low;
    }

    const uint64_t middle = (low + high) / 2;
    const double mid_value = array[middle];

    // exact middle
    if (item == mid_value) return middle + 1;

    // upper half
    if (item > mid_value) return binary_search(array, item, middle + 1, high);
    // lower half
    return binary_search(array, item, low, middle - 1);
}

// insertion sort
void insertion_sort(double array[], const int size) {
    for (int i = 1; i < size + 1; i++) {
        uint64_t j = i - 1;
        const double item = array[i];
        const uint64_t loc = binary_search(array, item, 0, j);

        // push after location
        while (j >= loc) {
            array[j + 1] = array[j];
            j--;
        }
        array[j + 1] = item;
    }
}


/*
 * tris per second
 */

uint64_t tri_count;
double total_triangle_time;

void record_triangles(const uint64_t tris, const double time) {
    tri_count += tris;
    total_triangle_time += time;
}

// triangles per second
double get_tps() {
    return (double)tri_count / total_triangle_time;
}

/*
 * Frame time and FPS
*/

double ft_samples[SAMPLE_SIZE];
uint64_t ft_counter;
uint64_t frame_count;
double total_frame_time;

// push to sample array
void record_frame_time(const double ft) {
    if (ft < 0.000001) return; // inf
    if (ft_counter < SAMPLE_SIZE) {
        ft_samples[ft_counter++] = ft;
        total_frame_time += ft;
        frame_count++;
    }
}


void sort_samples() {
    insertion_sort(ft_samples, SAMPLE_SIZE);
    printf("Sorted %d items", SAMPLE_SIZE);
}

double avg_frame_time() {
    return total_frame_time / (double) (ft_counter + 1);
}

double avg_fps() {
    return 1.0 / avg_frame_time() * 1000;
}

double recent_avg_fps() {
    double recent_times = 0;

    for (int i = 0; i < 100; i++) {
        recent_times += ft_samples[i];
    }

    const double avg_recent_frame_time = recent_times / (double) 100; // last 100 samples
    return 1.0 / avg_recent_frame_time * 1000;
}

double min_fps() {
    return 1.0 / ft_samples[ft_counter - 1] * 1000;
}

double max_fps() {
    return 1.0 / ft_samples[0] * 1000;
}

BenchmarkResults get_benchmarks() {
    sort_samples();

    const double p95 = ft_samples[(int)(ft_counter * 0.95)];
    const double p99 = ft_samples[(int)(ft_counter * 0.99)];

    const BenchmarkResults res = {
        .avg_fps = avg_fps(),
        .avg_ft = avg_frame_time(),
        .min_ft = ft_samples[0],
        .max_ft = ft_samples[ft_counter-1],
        .min_fps = min_fps(),
        .max_fps = max_fps(),
        .frames = frame_count,
        .sample_count = ft_counter,
        .tri_count = tri_count,
        .avg_tps = get_tps(),
        .p95 = p95,
        .p99 = p99
    };

    return res;
}
