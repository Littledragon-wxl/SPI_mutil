#ifndef SPI_HAL_H
#define SPI_HAL_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    void *bus_ctx;
    int (*transfer)(void *bus_ctx, const uint8_t *tx, uint8_t *rx, size_t len);
    void (*delay_ms)(void *bus_ctx, uint32_t ms);
} spi_bus_t;

typedef struct {
    spi_bus_t *bus;
    void *device_ctx;
    void (*cs_low)(void *device_ctx);
    void (*cs_high)(void *device_ctx);
} spi_device_t;

int spi_device_transfer(spi_device_t *dev, const uint8_t *tx, uint8_t *rx, size_t len);
void spi_device_select(spi_device_t *dev);
void spi_device_deselect(spi_device_t *dev);
void spi_device_delay_ms(spi_device_t *dev, uint32_t ms);

#endif /* SPI_HAL_H */
