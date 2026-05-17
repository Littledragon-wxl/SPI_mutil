#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "lis3dh.h"
#include "matrix_led.h"

typedef enum {
    BOARD_SPI_TARGET_NONE = 0,
    BOARD_SPI_TARGET_LIS3DH,
    BOARD_SPI_TARGET_MATRIX_LED
} board_spi_target_t;

typedef struct {
    uint8_t regs[256];
    uint8_t current_reg;
    uint8_t read_mode;
    uint8_t auto_increment;
    uint8_t expecting_command;
    uint32_t sample_index;
} board_mock_lis3dh_t;

typedef struct {
    uint8_t regs[256];
    uint8_t current_reg;
    uint8_t read_mode;
    uint8_t auto_increment;
    uint8_t expecting_command;
} board_mock_matrix_led_t;

typedef struct {
    int spi_port_id;
    board_spi_target_t active_target;
    board_mock_lis3dh_t lis3dh;
    board_mock_matrix_led_t matrix_led;
} board_spi_bus_ctx_t;

typedef struct {
    board_spi_bus_ctx_t *bus;
    int cs_pin_id;
    board_spi_target_t target;
    const char *name;
} board_spi_device_ctx_t;

static void board_mock_lis3dh_init(board_mock_lis3dh_t *dev)
{
    size_t i;

    for (i = 0; i < sizeof(dev->regs); ++i) {
        dev->regs[i] = 0U;
    }

    dev->regs[0x0F] = LIS3DH_WHO_AM_I_VALUE;
    dev->expecting_command = 1U;
}

static void board_mock_lis3dh_update_xyz(board_mock_lis3dh_t *dev)
{
    static const int16_t pattern[][3] = {
        { 16, 0, 1000 },
        { 96, 4, 998 },
        { 144, 8, 996 },
        { -64, -4, 1002 },
        { -128, -8, 1004 }
    };
    const size_t pattern_len = sizeof(pattern) / sizeof(pattern[0]);
    const int16_t *xyz = pattern[dev->sample_index % pattern_len];
    int16_t x = (int16_t)(xyz[0] << 4U);
    int16_t y = (int16_t)(xyz[1] << 4U);
    int16_t z = (int16_t)(xyz[2] << 4U);

    dev->regs[0x28] = (uint8_t)(x & 0xFF);
    dev->regs[0x29] = (uint8_t)((uint16_t)x >> 8U);
    dev->regs[0x2A] = (uint8_t)(y & 0xFF);
    dev->regs[0x2B] = (uint8_t)((uint16_t)y >> 8U);
    dev->regs[0x2C] = (uint8_t)(z & 0xFF);
    dev->regs[0x2D] = (uint8_t)((uint16_t)z >> 8U);

    dev->sample_index++;
}

static void board_mock_matrix_led_init(board_mock_matrix_led_t *dev)
{
    size_t i;

    for (i = 0; i < sizeof(dev->regs); ++i) {
        dev->regs[i] = 0U;
    }

    dev->regs[0x00] = MATRIX_LED_DEVICE_ID_VALUE;
    dev->expecting_command = 1U;
}

static int board_mock_lis3dh_transfer(board_mock_lis3dh_t *dev, const uint8_t *tx, uint8_t *rx, size_t len)
{
    size_t i;

    for (i = 0; i < len; ++i) {
        uint8_t tx_byte = 0xFFU;

        if (tx != NULL) {
            tx_byte = tx[i];
        }

        if (dev->expecting_command != 0U) {
            dev->read_mode = (uint8_t)((tx_byte & 0x80U) != 0U);
            dev->auto_increment = (uint8_t)((tx_byte & 0x40U) != 0U);
            dev->current_reg = (uint8_t)(tx_byte & 0x3FU);
            dev->expecting_command = 0U;

            if ((dev->read_mode != 0U) && (dev->current_reg == 0x28U)) {
                board_mock_lis3dh_update_xyz(dev);
            }

            if (rx != NULL) {
                rx[i] = 0U;
            }
            continue;
        }

        if (dev->read_mode != 0U) {
            if (rx != NULL) {
                rx[i] = dev->regs[dev->current_reg];
            }
        } else {
            dev->regs[dev->current_reg] = tx_byte;
            if (rx != NULL) {
                rx[i] = 0U;
            }
        }

        if (dev->auto_increment != 0U) {
            dev->current_reg++;
        }
    }

    return 0;
}

static int board_mock_matrix_led_transfer(board_mock_matrix_led_t *dev, const uint8_t *tx, uint8_t *rx, size_t len)
{
    size_t i;

    for (i = 0; i < len; ++i) {
        uint8_t tx_byte = 0xFFU;

        if (tx != NULL) {
            tx_byte = tx[i];
        }

        if (dev->expecting_command != 0U) {
            dev->read_mode = (uint8_t)((tx_byte & 0x80U) != 0U);
            dev->auto_increment = (uint8_t)((tx_byte & 0x40U) != 0U);
            dev->current_reg = (uint8_t)(tx_byte & 0x3FU);
            dev->expecting_command = 0U;

            if (rx != NULL) {
                rx[i] = 0U;
            }
            continue;
        }

        if (dev->read_mode != 0U) {
            if (rx != NULL) {
                rx[i] = dev->regs[dev->current_reg];
            }
        } else {
            dev->regs[dev->current_reg] = tx_byte;
            if (rx != NULL) {
                rx[i] = 0U;
            }
        }

        if (dev->auto_increment != 0U) {
            dev->current_reg++;
        }
    }

    return 0;
}

static int board_spi_transfer(void *bus_ctx, const uint8_t *tx, uint8_t *rx, size_t len)
{
    board_spi_bus_ctx_t *ctx = (board_spi_bus_ctx_t *)bus_ctx;

    switch (ctx->active_target) {
    case BOARD_SPI_TARGET_LIS3DH:
        return board_mock_lis3dh_transfer(&ctx->lis3dh, tx, rx, len);
    case BOARD_SPI_TARGET_MATRIX_LED:
        return board_mock_matrix_led_transfer(&ctx->matrix_led, tx, rx, len);
    default:
        return -1;
    }
}

static void board_prepare_target_for_transaction(board_spi_bus_ctx_t *bus, board_spi_target_t target)
{
    switch (target) {
    case BOARD_SPI_TARGET_LIS3DH:
        bus->lis3dh.expecting_command = 1U;
        break;
    case BOARD_SPI_TARGET_MATRIX_LED:
        bus->matrix_led.expecting_command = 1U;
        break;
    default:
        break;
    }
}

static void board_cs_low(void *device_ctx)
{
    board_spi_device_ctx_t *ctx = (board_spi_device_ctx_t *)device_ctx;

    ctx->bus->active_target = ctx->target;
    board_prepare_target_for_transaction(ctx->bus, ctx->target);
}

static void board_cs_high(void *device_ctx)
{
    board_spi_device_ctx_t *ctx = (board_spi_device_ctx_t *)device_ctx;

    board_prepare_target_for_transaction(ctx->bus, ctx->target);
    ctx->bus->active_target = BOARD_SPI_TARGET_NONE;
}

static void board_delay_ms(void *bus_ctx, uint32_t ms)
{
    board_spi_bus_ctx_t *ctx = (board_spi_bus_ctx_t *)bus_ctx;
    (void)ctx;
    (void)ms;

    /*
     * TODO:
     * Replace with your board delay implementation.
     * Example:
     * HAL_Delay(ms);
     */
}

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
     * if the body acceleration indicates a rightward tendency, brighten the
     * right-side zones; if it indicates a leftward tendency, brighten the
     * left-side zones. Real matrix headlamp logic is far more complex and must
     * satisfy vehicle safety requirements.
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

static void app_print_matrix_pattern(const uint8_t zones[MATRIX_LED_ZONE_COUNT])
{
    size_t i;

    printf("Matrix zones=");
    for (i = 0; i < MATRIX_LED_ZONE_COUNT; ++i) {
        printf("%u", zones[i]);
        if ((i + 1U) != MATRIX_LED_ZONE_COUNT) {
            printf(",");
        }
    }
    printf("\r\n");
}

int main(void)
{
    board_spi_bus_ctx_t shared_bus_ctx = {
        .spi_port_id = 1,
        .active_target = BOARD_SPI_TARGET_NONE
    };
    board_spi_device_ctx_t sensor_ctx = {
        .bus = &shared_bus_ctx,
        .cs_pin_id = 10,
        .target = BOARD_SPI_TARGET_LIS3DH,
        .name = "LIS3DH"
    };
    board_spi_device_ctx_t matrix_ctx = {
        .bus = &shared_bus_ctx,
        .cs_pin_id = 11,
        .target = BOARD_SPI_TARGET_MATRIX_LED,
        .name = "MatrixLED"
    };
    spi_bus_t shared_bus = {
        .bus_ctx = &shared_bus_ctx,
        .transfer = board_spi_transfer,
        .delay_ms = board_delay_ms
    };
    spi_device_t sensor_spi = {
        .bus = &shared_bus,
        .device_ctx = &sensor_ctx,
        .cs_low = board_cs_low,
        .cs_high = board_cs_high
    };
    spi_device_t matrix_spi = {
        .bus = &shared_bus,
        .device_ctx = &matrix_ctx,
        .cs_low = board_cs_low,
        .cs_high = board_cs_high
    };

    lis3dh_t sensor;
    matrix_led_t matrix_led;
    lis3dh_sample_t sample;
    uint8_t sensor_id = 0U;
    uint8_t matrix_id = 0U;
    uint8_t zones[MATRIX_LED_ZONE_COUNT];
    int ret;
    int loop_count;

    board_mock_lis3dh_init(&shared_bus_ctx.lis3dh);
    board_mock_matrix_led_init(&shared_bus_ctx.matrix_led);

    ret = lis3dh_init(&sensor, &sensor_spi);
    if (ret != 0) {
        printf("LIS3DH init wrapper failed\r\n");
        return -1;
    }

    ret = matrix_led_init(&matrix_led, &matrix_spi);
    if (ret != 0) {
        printf("Matrix LED init wrapper failed\r\n");
        return -1;
    }

    ret = lis3dh_read_who_am_i(&sensor, &sensor_id);
    if (ret != 0) {
        printf("SPI read WHO_AM_I failed\r\n");
        return -1;
    }

    ret = matrix_led_read_device_id(&matrix_led, &matrix_id);
    if (ret != 0) {
        printf("SPI read matrix LED device ID failed\r\n");
        return -1;
    }

    printf("Shared SPI port=%d, sensor CS=%d (%s), matrix CS=%d (%s)\r\n",
        shared_bus_ctx.spi_port_id,
        sensor_ctx.cs_pin_id,
        sensor_ctx.name,
        matrix_ctx.cs_pin_id,
        matrix_ctx.name);
    printf("LIS3DH WHO_AM_I = 0x%02X\r\n", sensor_id);
    printf("Matrix LED ID = 0x%02X\r\n", matrix_id);

    if (sensor_id != LIS3DH_WHO_AM_I_VALUE) {
        printf("Unexpected LIS3DH ID, check shared bus wiring and sensor CS\r\n");
        return -1;
    }

    if (matrix_id != MATRIX_LED_DEVICE_ID_VALUE) {
        printf("Unexpected matrix LED ID, check shared bus wiring and lamp-driver CS\r\n");
        return -1;
    }

    ret = lis3dh_config_default(&sensor);
    if (ret != 0) {
        printf("LIS3DH config failed\r\n");
        return -1;
    }

    ret = matrix_led_set_global_brightness(&matrix_led, 160U);
    if (ret != 0) {
        printf("Matrix LED global brightness config failed\r\n");
        return -1;
    }

    ret = matrix_led_enable_output(&matrix_led, 1U);
    if (ret != 0) {
        printf("Matrix LED enable failed\r\n");
        return -1;
    }

    for (loop_count = 0; loop_count < 5; ++loop_count) {
        ret = lis3dh_read_xyz(&sensor, &sample);
        if (ret != 0) {
            printf("Read XYZ failed\r\n");
            return -1;
        }

        app_build_matrix_pattern(&sample, zones);

        ret = matrix_led_apply_zone_pattern(&matrix_led, zones, MATRIX_LED_ZONE_COUNT);
        if (ret != 0) {
            printf("Apply matrix pattern failed\r\n");
            return -1;
        }

        printf(
            "ACC raw=(%d, %d, %d), g=(%.3f, %.3f, %.3f)\r\n",
            sample.raw_x,
            sample.raw_y,
            sample.raw_z,
            sample.x_g,
            sample.y_g,
            sample.z_g
        );
        app_print_matrix_pattern(zones);

        board_delay_ms(&shared_bus_ctx, 20U);
    }

    return 0;
}
