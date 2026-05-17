#ifndef STM32_DEMO_BOARD_H
#define STM32_DEMO_BOARD_H

/*
 * This file is a board mapping template for STM32CubeMX projects.
 * Adjust the SPI handle and CS pin macros to match your generated project.
 */

#include "main.h"

#ifndef SPI_SENSOR_DEMO_HSPI
extern SPI_HandleTypeDef hspi1;
#define SPI_SENSOR_DEMO_HSPI (&hspi1)
#endif

#ifndef SPI_SENSOR_DEMO_TIMEOUT_MS
#define SPI_SENSOR_DEMO_TIMEOUT_MS 10U
#endif

#ifndef LIS3DH_SPI_CS_GPIO_Port
#define LIS3DH_SPI_CS_GPIO_Port GPIOA
#endif

#ifndef LIS3DH_SPI_CS_Pin
#define LIS3DH_SPI_CS_Pin GPIO_PIN_4
#endif

#ifndef MATRIX_LED_SPI_CS_GPIO_Port
#define MATRIX_LED_SPI_CS_GPIO_Port GPIOA
#endif

#ifndef MATRIX_LED_SPI_CS_Pin
#define MATRIX_LED_SPI_CS_Pin GPIO_PIN_5
#endif

#endif /* STM32_DEMO_BOARD_H */
