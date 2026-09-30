#include "math.h"

uint16_t min16(const uint16_t n1, const uint16_t n2) {
    if (n1 < n2) {
        return n1;
    }
    return n2;
}

// min of 2 numbers
uint32_t min(const uint32_t n1, const uint32_t n2) {
    if (n1 < n2) {
        return n1;
    }
    return n2;
}

uint16_t max16(const uint16_t n1, const uint16_t n2) {
    if (n1 > n2) {
        return n1;
    }
    return n2;
}

uint32_t max(const uint32_t n1, const uint32_t n2) {
    if (n1 > n2) {
        return n1;
    }
    return n2;
}

// crappy implementation for 3 numbers
uint32_t three_min(const uint32_t n1, const uint32_t n2, const uint32_t n3) {
    return min(n1, min(n2, n3));
};

uint32_t three_max(const uint32_t n1, const uint32_t n2, const uint32_t n3) {
    return max(n1, max(n2, n3));
};

// array min, numbers -> ptr to idx 0
uint32_t a_min(uint32_t* numbers, const uint32_t n) {
    uint32_t min = 4294967295; // 32 bit max

    for (int i = 0; i < n; i++) {
        if (numbers[i] < min) {
            min = numbers[i];
        }
    }

    return min;
}

// array mxa, numbers -> ptr to idx 0
uint32_t a_max(uint32_t* numbers, const uint32_t n) {
    uint32_t max = 0;

    for (int i = 0; i < n; i++) {
        if (numbers[i] > max) {
            max = numbers[i];
        }
    }

    return max;
}
