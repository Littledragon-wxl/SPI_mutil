#ifndef LIS3DH_H
#define LIS3DH_H

#include <stdint.h>

#include "spi_hal.h"

#define LIS3DH_WHO_AM_I_VALUE 0x33U

typedef struct {
    spi_device_t *spi;
} lis3dh_t;

typedef struct {
    int16_t raw_x;
    int16_t raw_y;
    int16_t raw_z;
    float x_g;
    float y_g;
    float z_g;
} lis3dh_sample_t;

int lis3dh_init(lis3dh_t *dev, spi_device_t *spi);
int lis3dh_read_who_am_i(lis3dh_t *dev, uint8_t *who_am_i);
int lis3dh_config_default(lis3dh_t *dev);
int lis3dh_read_xyz(lis3dh_t *dev, lis3dh_sample_t *sample);

#endif /* LIS3DH_H */
