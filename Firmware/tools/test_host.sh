#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/host-tests
CFLAGS=(-std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined
        -fno-sanitize-recover=undefined -g
        -ITests/Host/Inc -IConfig -IApp/Inc -IDrivers/Devices/Inc -IDrivers/MCAL/Inc)

"${CC:-cc}" "${CFLAGS[@]}" \
  Tests/Host/test_safety_imu_buzzer.c \
  App/Src/safety_monitor.c Drivers/Devices/Src/mpu6050.c \
  Drivers/Devices/Src/buzzer.c Drivers/MCAL/Src/uart_debug.c \
  -o build/host-tests/safety_imu_buzzer
./build/host-tests/safety_imu_buzzer

"${CC:-cc}" "${CFLAGS[@]}" \
  Tests/Host/test_motor_stby_race.c Drivers/Devices/Src/motor_tb6612.c Drivers/Devices/Src/motor_shaper.c \
  -o build/host-tests/motor_stby_race
./build/host-tests/motor_stby_race

"${CC:-cc}" "${CFLAGS[@]}" \
  Tests/Host/test_motor_shaper.c Drivers/Devices/Src/motor_tb6612.c Drivers/Devices/Src/motor_shaper.c \
  -o build/host-tests/motor_shaper
./build/host-tests/motor_shaper

"${CC:-cc}" "${CFLAGS[@]}" \
  Tests/Host/test_echo_capture.c Drivers/MCAL/Src/echo_capture.c \
  -o build/host-tests/echo_capture
./build/host-tests/echo_capture

"${CC:-cc}" "${CFLAGS[@]}" \
  Tests/Host/test_ultrasonic_convert.c Drivers/Devices/Src/ultrasonic_convert.c \
  -o build/host-tests/ultrasonic_convert
./build/host-tests/ultrasonic_convert

"${CC:-cc}" "${CFLAGS[@]}" \
  Tests/Host/test_fsm.c App/Src/obstacle_avoidance.c \
  -o build/host-tests/fsm
./build/host-tests/fsm

"${CC:-cc}" "${CFLAGS[@]}" \
  Tests/Host/test_range_filter.c App/Src/range_filter.c \
  -o build/host-tests/range_filter
./build/host-tests/range_filter

"${CC:-cc}" "${CFLAGS[@]}" \
  Tests/Host/test_motor_shaper_core.c Drivers/Devices/Src/motor_shaper.c \
  -o build/host-tests/motor_shaper_core
./build/host-tests/motor_shaper_core

"${CC:-cc}" "${CFLAGS[@]}" \
  Tests/Host/test_ssd1306.c Drivers/Devices/Src/ssd1306.c \
  -o build/host-tests/ssd1306
./build/host-tests/ssd1306

"${CC:-cc}" "${CFLAGS[@]}" \
  Tests/Host/test_status_screen.c App/Src/status_screen.c Drivers/Devices/Src/ssd1306.c \
  -o build/host-tests/status_screen
./build/host-tests/status_screen

"${CC:-cc}" "${CFLAGS[@]}" -ITests/Host \
  Tests/Host/test_acceptance.c Tests/Host/sil/plant.c App/Src/obstacle_avoidance.c \
  -o build/host-tests/acceptance
./build/host-tests/acceptance
