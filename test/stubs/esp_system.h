#pragma once
#include <stdint.h>
inline uint32_t esp_random() { return 1234; }
inline unsigned esp_get_free_heap_size() { return 0; }
inline unsigned esp_get_minimum_free_heap_size() { return 0; }
