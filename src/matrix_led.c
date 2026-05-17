#include "matrix_led.h"

#define MATRIX_LED_REG_DEVICE_ID          0x00U
#define MATRIX_LED_REG_OUTPUT_ENABLE      0x01U
#define MATRIX_LED_REG_GLOBAL_BRIGHTNESS  0x02U
#define MATRIX_LED_REG_ZONE_BASE          0x10U

#define MATRIX_LED_SPI_READ               0x80U

static int matrix_led_transfer_checked(matrix_led_t *dev, const uint8_t *tx, uint8_t *rx, size_t len)
{
    if ((dev == NULL) || (dev->spi == NULL)) {
        return -1;
    }

    return spi_device_transfer(dev->spi, tx, rx, len);
}

static void matrix_led_cs_low(matrix_led_t *dev)
{
    if ((dev != NULL) && (dev->spi != NULL)) {
        spi_device_select(dev->spi);
    }
}

static void matrix_led_cs_high(matrix_led_t *dev)
{
    if ((dev != NULL) && (dev->spi != NULL)) {
        spi_device_deselect(dev->spi);
    }
}

static int matrix_led_write_reg(matrix_led_t *dev, uint8_t reg, uint8_t value)
{
    uint8_t tx[2] = { reg, value };
    uint8_t rx[2] = { 0 };
    int ret;

    matrix_led_cs_low(dev);
    ret = matrix_led_transfer_checked(dev, tx, rx, sizeof(tx));
    matrix_led_cs_high(dev);

    return ret;
}

static int matrix_led_read_reg(matrix_led_t *dev, uint8_t reg, uint8_t *value)
{
    uint8_t cmd = reg | MATRIX_LED_SPI_READ;
    uint8_t dummy_tx = 0xFFU;
    uint8_t dummy_rx = 0U;
    int ret;

    if (value == NULL) {
        return -1;
    }

    matrix_led_cs_low(dev);
    ret = matrix_led_transfer_checked(dev, &cmd, &dummy_rx, 1U);
    if (ret == 0) {
        ret = matrix_led_transfer_checked(dev, &dummy_tx, value, 1U);
    }
    matrix_led_cs_high(dev);

    return ret;
}

int matrix_led_init(matrix_led_t *dev, spi_device_t *spi)
{
    if ((dev == NULL) || (spi == NULL)) {
        return -1;
    }

    dev->spi = spi;
    return 0;
}

int matrix_led_read_device_id(matrix_led_t *dev, uint8_t *device_id)
{
    return matrix_led_read_reg(dev, MATRIX_LED_REG_DEVICE_ID, device_id);
}

int matrix_led_enable_output(matrix_led_t *dev, uint8_t enable)
{
    return matrix_led_write_reg(dev, MATRIX_LED_REG_OUTPUT_ENABLE, (uint8_t)(enable != 0U));
}

int matrix_led_set_global_brightness(matrix_led_t *dev, uint8_t brightness)
{
    return matrix_led_write_reg(dev, MATRIX_LED_REG_GLOBAL_BRIGHTNESS, brightness);
}

int matrix_led_set_zone_brightness(matrix_led_t *dev, uint8_t zone, uint8_t brightness)
{
    if (zone >= MATRIX_LED_ZONE_COUNT) {
        return -1;
    }

    return matrix_led_write_reg(dev, (uint8_t)(MATRIX_LED_REG_ZONE_BASE + zone), brightness);
}

int matrix_led_apply_zone_pattern(matrix_led_t *dev, const uint8_t *zones, size_t zone_count)
{
    size_t i;
    int ret;

    if ((zones == NULL) || (zone_count != MATRIX_LED_ZONE_COUNT)) {
        return -1;
    }

    for (i = 0; i < zone_count; ++i) {
        ret = matrix_led_set_zone_brightness(dev, (uint8_t)i, zones[i]);
        if (ret != 0) {
            return ret;
        }
    }

    return 0;
}
