#include "spi_hal.h"

int spi_device_transfer(spi_device_t *dev, const uint8_t *tx, uint8_t *rx, size_t len)
{
    if ((dev == NULL) || (dev->bus == NULL) || (dev->bus->transfer == NULL)) {
        return -1;
    }

    return dev->bus->transfer(dev->bus->bus_ctx, tx, rx, len);
}

void spi_device_select(spi_device_t *dev)
{
    if ((dev != NULL) && (dev->cs_low != NULL)) {
        dev->cs_low(dev->device_ctx);
    }
}

void spi_device_deselect(spi_device_t *dev)
{
    if ((dev != NULL) && (dev->cs_high != NULL)) {
        dev->cs_high(dev->device_ctx);
    }
}

void spi_device_delay_ms(spi_device_t *dev, uint32_t ms)
{
    if ((dev != NULL) && (dev->bus != NULL) && (dev->bus->delay_ms != NULL)) {
        dev->bus->delay_ms(dev->bus->bus_ctx, ms);
    }
}
