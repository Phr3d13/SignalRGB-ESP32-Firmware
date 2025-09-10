// ...existing code...
#include <stdint.h>
#pragma once
void led_control_init();
void led_control_update(const uint8_t *rgb_data, int len);
