#include "lis3dh.h"

#include <stddef.h>

#define LIS3DH_REG_WHO_AM_I  0x0FU
#define LIS3DH_REG_CTRL1     0x20U
#define LIS3DH_REG_CTRL4     0x23U
#define LIS3DH_REG_OUT_X_L   0x28U

#define LIS3DH_SPI_READ      0x80U
#define LIS3DH_SPI_AUTO_INC  0x40U

#define LIS3DH_CTRL1_100HZ_XYZ_ENABLE 0x57U
#define LIS3DH_CTRL4_BDU_HR_2G        0x88U

static int lis3dh_transfer_checked(lis3dh_t *dev, const uint8_t *tx, uint8_t *rx, size_t len)
{
    if ((dev == NULL) || (dev->spi == NULL)) {
        return -1;
    }

    return spi_device_transfer(dev->spi, tx, rx, len);
}

static void lis3dh_cs_low(lis3dh_t *dev)
{
    if ((dev != NULL) && (dev->spi != NULL)) {
        spi_device_select(dev->spi);
    }
}

static void lis3dh_cs_high(lis3dh_t *dev)
{
    if ((dev != NULL) && (dev->spi != NULL)) {
        spi_device_deselect(dev->spi);
    }
}

static int lis3dh_write_reg(lis3dh_t *dev, uint8_t reg, uint8_t value)
{
    uint8_t tx[2] = { reg, value };
    uint8_t rx[2] = { 0 };
    int ret;

    lis3dh_cs_low(dev);
    ret = lis3dh_transfer_checked(dev, tx, rx, sizeof(tx));
    lis3dh_cs_high(dev);

    return ret;
}

static int lis3dh_read_reg(lis3dh_t *dev, uint8_t reg, uint8_t *value)
{
    uint8_t cmd = reg | LIS3DH_SPI_READ;
    uint8_t dummy_tx = 0xFFU;
    uint8_t dummy_rx = 0U;
    int ret;

    if (value == NULL) {
        return -1;
    }

    lis3dh_cs_low(dev);

    ret = lis3dh_transfer_checked(dev, &cmd, &dummy_rx, 1U);
    if (ret == 0) {
        ret = lis3dh_transfer_checked(dev, &dummy_tx, value, 1U);
    }

    lis3dh_cs_high(dev);
    return ret;
}

static int lis3dh_read_regs(lis3dh_t *dev, uint8_t start_reg, uint8_t *buffer, size_t len)
{
    uint8_t cmd = start_reg | LIS3DH_SPI_READ;
    int ret;
    size_t i;

    if ((buffer == NULL) || (len == 0U)) {
        return -1;
    }

    if (len > 1U) {
        cmd |= LIS3DH_SPI_AUTO_INC;
    }

    lis3dh_cs_low(dev);

    ret = lis3dh_transfer_checked(dev, &cmd, NULL, 1U);
    if (ret != 0) {
        lis3dh_cs_high(dev);
        return ret;
    }

    for (i = 0; i < len; ++i) {
        uint8_t dummy_tx = 0xFFU;
        ret = lis3dh_transfer_checked(dev, &dummy_tx, &buffer[i], 1U);
        if (ret != 0) {
            lis3dh_cs_high(dev);
            return ret;
        }
    }

    lis3dh_cs_high(dev);
    return 0;
}

int lis3dh_init(lis3dh_t *dev, spi_device_t *spi)
{
    if ((dev == NULL) || (spi == NULL)) {
        return -1;
    }

    dev->spi = spi;
    return 0;
}

int lis3dh_read_who_am_i(lis3dh_t *dev, uint8_t *who_am_i)
{
    return lis3dh_read_reg(dev, LIS3DH_REG_WHO_AM_I, who_am_i);
}

int lis3dh_config_default(lis3dh_t *dev)
{
    int ret;

    ret = lis3dh_write_reg(dev, LIS3DH_REG_CTRL1, LIS3DH_CTRL1_100HZ_XYZ_ENABLE);
    if (ret != 0) {
        return ret;
    }

    ret = lis3dh_write_reg(dev, LIS3DH_REG_CTRL4, LIS3DH_CTRL4_BDU_HR_2G);
    if (ret != 0) {
        return ret;
    }

    if ((dev->spi != NULL) && (dev->spi->bus != NULL)) {
        spi_device_delay_ms(dev->spi, 10U);
    }

    return 0;
}

int lis3dh_read_xyz(lis3dh_t *dev, lis3dh_sample_t *sample)
{
    uint8_t raw[6];
    int16_t x;
    int16_t y;
    int16_t z;
    int ret;

    if (sample == NULL) {
        return -1;
    }

    ret = lis3dh_read_regs(dev, LIS3DH_REG_OUT_X_L, raw, sizeof(raw));
    if (ret != 0) {
        return ret;
    }

    x = (int16_t)((((uint16_t)raw[1]) << 8U) | raw[0]);
    y = (int16_t)((((uint16_t)raw[3]) << 8U) | raw[2]);
    z = (int16_t)((((uint16_t)raw[5]) << 8U) | raw[4]);

    /* LIS3DH high-resolution mode uses the upper 12 bits of each 16-bit pair. */
    sample->raw_x = (int16_t)(x >> 4U);
    sample->raw_y = (int16_t)(y >> 4U);
    sample->raw_z = (int16_t)(z >> 4U);

    /* In +-2g high-resolution mode, 1 digit is approximately 1 mg. */
    sample->x_g = sample->raw_x * 0.001f;
    sample->y_g = sample->raw_y * 0.001f;
    sample->z_g = sample->raw_z * 0.001f;

    return 0;
}
