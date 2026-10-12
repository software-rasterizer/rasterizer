#pragma once

#include <stdint.h>

// min/max
uint16_t min16(uint16_t n1, uint16_t n2);
uint32_t min(uint32_t n1, uint32_t n2);
uint16_t max16(uint16_t n1, uint16_t n2);
uint32_t max(uint32_t n1, uint32_t n2);
uint32_t three_min(uint32_t n1, uint32_t n2, uint32_t n3);
uint32_t three_max(uint32_t n1, uint32_t n2, uint32_t n3);

// array min/max
uint32_t a_min(const uint32_t* numbers, uint32_t n);  // n = length
uint32_t a_max(const uint32_t* numbers, uint32_t n);

