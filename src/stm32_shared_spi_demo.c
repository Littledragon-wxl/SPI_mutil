#include "stm32_shared_spi_demo.h"

#include <stddef.h>
#include <stdint.h>

#include "lis3dh.h"
#include "matrix_led.h"
#include "stm32_demo_board.h"
#include "stm32_spi_port.h"

static spi_bus_t g_shared_bus;
static spi_device_t g_sensor_spi;
static spi_device_t g_matrix_spi;
static lis3dh_t g_sensor;
static matrix_led_t g_matrix_led;
static stm32_spi_bus_port_t g_bus_port;
static stm32_spi_device_port_t g_sensor_port;
static stm32_spi_device_port_t g_matrix_port;
static uint8_t g_initialized;

static void app_build_matrix_pattern(const lis3dh_sample_t *sample, uint8_t zones[MATRIX_LED_ZONE_COUNT])
{
    size_t i;
    static const uint8_t base_pattern[MATRIX_LED_ZONE_COUNT] = {
        24U, 48U, 96U, 128U, 128U, 96U, 48U, 24U
    };

    for (i = 0; i < MATRIX_LED_ZONE_COUNT; ++i) {
        zones[i] = base_pattern[i];
    }

    /*
     * Educational example only:
     * use body lateral acceleration to bias the lamp pattern left or right.
     * Real automotive matrix control must integrate more inputs and safety
     * logic than this demo.
     */
    if (sample->x_g > 0.08f) {
        zones[5] = 144U;
        zones[6] = 176U;
        zones[7] = 208U;
    } else if (sample->x_g < -0.08f) {
        zones[0] = 208U;
        zones[1] = 176U;
        zones[2] = 144U;
    }
}

void stm32_shared_spi_demo_init(void)
{
    uint8_t sensor_id = 0U;
    uint8_t matrix_id = 0U;
    int ret;

    g_bus_port.hspi = SPI_SENSOR_DEMO_HSPI;
    g_bus_port.timeout_ms = SPI_SENSOR_DEMO_TIMEOUT_MS;

    g_sensor_port.cs_port = LIS3DH_SPI_CS_GPIO_Port;
    g_sensor_port.cs_pin = LIS3DH_SPI_CS_Pin;

    g_matrix_port.cs_port = MATRIX_LED_SPI_CS_GPIO_Port;
    g_matrix_port.cs_pin = MATRIX_LED_SPI_CS_Pin;

    ret = stm32_spi_bus_init(&g_shared_bus, &g_bus_port);
    if (ret != 0) {
        Error_Handler();
    }

    ret = stm32_spi_device_init(&g_sensor_spi, &g_shared_bus, &g_sensor_port);
    if (ret != 0) {
        Error_Handler();
    }

    ret = stm32_spi_device_init(&g_matrix_spi, &g_shared_bus, &g_matrix_port);
    if (ret != 0) {
        Error_Handler();
    }

    ret = lis3dh_init(&g_sensor, &g_sensor_spi);
    if (ret != 0) {
        Error_Handler();
    }

    ret = matrix_led_init(&g_matrix_led, &g_matrix_spi);
    if (ret != 0) {
        Error_Handler();
    }

    ret = lis3dh_read_who_am_i(&g_sensor, &sensor_id);
    if ((ret != 0) || (sensor_id != LIS3DH_WHO_AM_I_VALUE)) {
        Error_Handler();
    }

    ret = matrix_led_read_device_id(&g_matrix_led, &matrix_id);
    if ((ret != 0) || (matrix_id != MATRIX_LED_DEVICE_ID_VALUE)) {
        Error_Handler();
    }

    ret = lis3dh_config_default(&g_sensor);
    if (ret != 0) {
        Error_Handler();
    }

    ret = matrix_led_set_global_brightness(&g_matrix_led, 160U);
    if (ret != 0) {
        Error_Handler();
    }

    ret = matrix_led_enable_output(&g_matrix_led, 1U);
    if (ret != 0) {
        Error_Handler();
    }

    g_initialized = 1U;
}

void stm32_shared_spi_demo_process(void)
{
    lis3dh_sample_t sample;
    uint8_t zones[MATRIX_LED_ZONE_COUNT];
    int ret;

    if (g_initialized == 0U) {
        return;
    }

    ret = lis3dh_read_xyz(&g_sensor, &sample);
    if (ret != 0) {
        Error_Handler();
    }

    app_build_matrix_pattern(&sample, zones);

    ret = matrix_led_apply_zone_pattern(&g_matrix_led, zones, MATRIX_LED_ZONE_COUNT);
    if (ret != 0) {
        Error_Handler();
    }

    spi_device_delay_ms(&g_sensor_spi, 20U);
}
