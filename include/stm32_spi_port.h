#ifndef STM32_SPI_PORT_H
#define STM32_SPI_PORT_H

#include "main.h"
#include "spi_hal.h"

typedef struct {
    SPI_HandleTypeDef *hspi;
    uint32_t timeout_ms;
} stm32_spi_bus_port_t;

typedef struct {
    GPIO_TypeDef *cs_port;
    uint16_t cs_pin;
} stm32_spi_device_port_t;

int stm32_spi_bus_init(spi_bus_t *bus, stm32_spi_bus_port_t *port);
int stm32_spi_device_init(spi_device_t *device, spi_bus_t *bus, stm32_spi_device_port_t *port);

#endif /* STM32_SPI_PORT_H */
