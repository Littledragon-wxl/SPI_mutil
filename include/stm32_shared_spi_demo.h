#ifndef STM32_SHARED_SPI_DEMO_H
#define STM32_SHARED_SPI_DEMO_H

/*
 * Call stm32_shared_spi_demo_init() once after MX_GPIO_Init(), MX_SPIx_Init(),
 * and any required clock setup.
 *
 * Call stm32_shared_spi_demo_process() periodically in the main loop or from
 * a scheduled task.
 */

void stm32_shared_spi_demo_init(void);
void stm32_shared_spi_demo_process(void);

#endif /* STM32_SHARED_SPI_DEMO_H */
