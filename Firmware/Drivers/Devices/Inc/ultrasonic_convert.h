#ifndef ULTRASONIC_CONVERT_H
#define ULTRASONIC_CONVERT_H
#include "project_types.h"

/* Quy doi do rong xung Echo (us) sang mm, thuan C de test tren host.
 * mm = us * 343 / 2000 = us * 1715 / 10000 (toc do am thanh 343 m/s o 20 C,
 * song di va ve nen chia doi). Ket qua kep vao [ULTRASONIC_MIN_VALID_MM,
 * ULTRASONIC_MAX_VALID_MM] — ca hai huong lech ve phia an toan (xem
 * ultrasonic_hcsr04.c). Khong tran so voi moi pulse_us. */
#define ULTRASONIC_MM_NUM        1715U
#define ULTRASONIC_MM_DEN        10000U
#define ULTRASONIC_MIN_VALID_MM  20U
#define ULTRASONIC_MAX_VALID_MM  4000U
/* Gioi han tren cua pulse_us de phep nhan khong tran uint32 (UINT32_MAX / 1715). */
#define ULTRASONIC_MAX_PULSE_US  (0xFFFFFFFFU / ULTRASONIC_MM_NUM)
uint32_t ultrasonic_pulse_to_mm(uint32_t pulse_us);
#endif
