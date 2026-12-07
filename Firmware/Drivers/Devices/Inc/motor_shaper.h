#ifndef MOTOR_SHAPER_H
#define MOTOR_SHAPER_H

#include "motor_tb6612.h"
#include "project_types.h"

/* Logic dinh hinh lenh motor, thuan C: khong HAL, khong RTOS, khong GPIO.
 * Gom guard dao chieu (MOTOR_DIRECTION_BRAKE_MS) va slew-rate, ca hai tinh tu
 * trang thai DAU RA VAT LY (banh nao thuc su duoc cap duty theo chieu nao, duty
 * dang cap la bao nhieu), khong tu "lenh truoc".
 *
 * Hai buoc plan/commit: plan KHONG doi trang thai; chi sau khi driver ghi thanh
 * cong moi commit. Neu STBY khong nang duoc thi driver vao safe_state va trang
 * thai khong bi coi la da cap duty. */
typedef enum {
    WHEEL_COAST = 0,   /* IN1=L IN2=L, high-Z */
    WHEEL_BRAKE,       /* IN1=H IN2=H, ham dien tu */
    WHEEL_FORWARD,     /* IN1=H IN2=L */
    WHEEL_REVERSE      /* IN1=L IN2=H */
} wheel_dir_t;

typedef struct {
    wheel_dir_t left;
    wheel_dir_t right;
    uint16_t duty_per_mille;
} shaper_plan_t;

typedef struct {
    wheel_dir_t applied_left;
    wheel_dir_t applied_right;
    wheel_dir_t last_dir_left;
    wheel_dir_t last_dir_right;
    uint32_t last_drive_ms_left;
    uint32_t last_drive_ms_right;
    uint16_t duty_per_mille;
    uint32_t last_ramp_ms;
} motor_shaper_t;

void motor_shaper_init(motor_shaper_t *shaper);

/* Tinh dau ra cho mot lenh hop le (command/speed da duoc driver kiem tra). */
shaper_plan_t motor_shaper_plan(const motor_shaper_t *shaper, motor_cmd_t command,
                                uint8_t speed_percent, uint32_t now_ms);

/* Ghi nhan plan da duoc ap dung len phan cung. */
void motor_shaper_commit(motor_shaper_t *shaper, const shaper_plan_t *plan, uint32_t now_ms);

/* Bridge da bi cat (STBY thap, duty 0). Banh dang quay luc cat van tinh la dang
 * quay theo chieu cu: guard dao chieu khong bien mat. Goi lap lai khi da o safe
 * state khong keo dai guard. */
void motor_shaper_safe_state(motor_shaper_t *shaper, uint32_t now_ms);

#endif
