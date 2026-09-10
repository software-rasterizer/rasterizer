#include "benchmark.h"

#include <stdio.h>


double ft_samples[SAMPLE_SIZE];
double fps_samples[SAMPLE_SIZE];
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

double min_fps() {
    return 1.0 / ft_samples[ft_counter - 1] * 1000;
}

double max_fps() {
    return 1.0 / ft_samples[0] * 1000;
}

BenchmarkResults get_benchmarks() {
    const BenchmarkResults res = {
        .avg_fps = avg_fps(),
        .avg_ft = avg_frame_time(),
        .min_ft = ft_samples[0],
        .max_ft = ft_samples[ft_counter-1],
        .min_fps = min_fps(),
        .max_fps = max_fps(),
        .frames = frame_count,
        .sample_count = ft_counter
    };

    return res;
}
