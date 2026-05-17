#ifndef MATRIX_LED_H
#define MATRIX_LED_H

#include <stddef.h>
#include <stdint.h>

#include "spi_hal.h"

#define MATRIX_LED_DEVICE_ID_VALUE 0xA5U
#define MATRIX_LED_ZONE_COUNT      8U

typedef struct {
    spi_device_t *spi;
} matrix_led_t;

int matrix_led_init(matrix_led_t *dev, spi_device_t *spi);
int matrix_led_read_device_id(matrix_led_t *dev, uint8_t *device_id);
int matrix_led_enable_output(matrix_led_t *dev, uint8_t enable);
int matrix_led_set_global_brightness(matrix_led_t *dev, uint8_t brightness);
int matrix_led_set_zone_brightness(matrix_led_t *dev, uint8_t zone, uint8_t brightness);
int matrix_led_apply_zone_pattern(matrix_led_t *dev, const uint8_t *zones, size_t zone_count);

#endif /* MATRIX_LED_H */
