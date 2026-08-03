#pragma once

#include <stdint.h>

// min/max
uint32_t min(uint32_t n1, uint32_t n2);
uint32_t max(uint32_t n1, uint32_t n2);
uint32_t threeMin(uint32_t n1, uint32_t n2, uint32_t n3);
uint32_t threeMax(uint32_t n1, uint32_t n2, uint32_t n3);

// array min/max
uint32_t aMin(uint32_t* numbers, uint32_t n);  // n = length
uint32_t aMax(uint32_t* numbers, uint32_t n);

