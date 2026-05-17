cmake_minimum_required(VERSION 3.16)

project(spi_sensor_demo C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(
    spi_hal
    src/spi_hal.c
)

target_include_directories(
    spi_hal
    PUBLIC
        include
)

add_library(
    lis3dh_driver
    src/lis3dh.c
)

target_include_directories(
    lis3dh_driver
    PUBLIC
        include
)

target_link_libraries(
    lis3dh_driver
    PUBLIC
        spi_hal
)

add_library(
    matrix_led_driver
    src/matrix_led.c
)

target_include_directories(
    matrix_led_driver
    PUBLIC
        include
)

target_link_libraries(
    matrix_led_driver
    PUBLIC
        spi_hal
)

add_executable(
    spi_sensor_demo
    src/main.c
)

target_include_directories(
    spi_sensor_demo
    PRIVATE
        include
)

target_link_libraries(
    spi_sensor_demo
    PRIVATE
        lis3dh_driver
        matrix_led_driver
)
