#include "stm32_spi_port.h"

static int stm32_spi_transfer(void *bus_ctx, const uint8_t *tx, uint8_t *rx, size_t len)
{
    HAL_StatusTypeDef hal_ret;
    stm32_spi_bus_port_t *port = (stm32_spi_bus_port_t *)bus_ctx;

    if ((port == NULL) || (port->hspi == NULL) || (len == 0U)) {
        return -1;
    }

    if ((tx != NULL) && (rx != NULL)) {
        hal_ret = HAL_SPI_TransmitReceive(port->hspi, (uint8_t *)tx, rx, (uint16_t)len, port->timeout_ms);
    } else if (tx != NULL) {
        hal_ret = HAL_SPI_Transmit(port->hspi, (uint8_t *)tx, (uint16_t)len, port->timeout_ms);
    } else if (rx != NULL) {
        hal_ret = HAL_SPI_Receive(port->hspi, rx, (uint16_t)len, port->timeout_ms);
    } else {
        return 0;
    }

    return (hal_ret == HAL_OK) ? 0 : -1;
}

static void stm32_spi_delay_ms(void *bus_ctx, uint32_t ms)
{
    stm32_spi_bus_port_t *port = (stm32_spi_bus_port_t *)bus_ctx;
    (void)port;

    HAL_Delay(ms);
}

static void stm32_spi_cs_low(void *device_ctx)
{
    stm32_spi_device_port_t *port = (stm32_spi_device_port_t *)device_ctx;

    HAL_GPIO_WritePin(port->cs_port, port->cs_pin, GPIO_PIN_RESET);
}

static void stm32_spi_cs_high(void *device_ctx)
{
    stm32_spi_device_port_t *port = (stm32_spi_device_port_t *)device_ctx;

    HAL_GPIO_WritePin(port->cs_port, port->cs_pin, GPIO_PIN_SET);
}

int stm32_spi_bus_init(spi_bus_t *bus, stm32_spi_bus_port_t *port)
{
    if ((bus == NULL) || (port == NULL) || (port->hspi == NULL)) {
        return -1;
    }

    bus->bus_ctx = port;
    bus->transfer = stm32_spi_transfer;
    bus->delay_ms = stm32_spi_delay_ms;

    return 0;
}

int stm32_spi_device_init(spi_device_t *device, spi_bus_t *bus, stm32_spi_device_port_t *port)
{
    if ((device == NULL) || (bus == NULL) || (port == NULL)) {
        return -1;
    }

    device->bus = bus;
    device->device_ctx = port;
    device->cs_low = stm32_spi_cs_low;
    device->cs_high = stm32_spi_cs_high;

    /*
     * Keep CS inactive after initialization so multiple devices can share the
     * same bus safely.
     */
    HAL_GPIO_WritePin(port->cs_port, port->cs_pin, GPIO_PIN_SET);

    return 0;
}
