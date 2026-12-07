#ifndef STATUS_SCREEN_H
#define STATUS_SCREEN_H
#include "project_types.h"
#include "obstacle_avoidance.h"
#include "ssd1306.h"

/* Man hinh trang thai OLED: ham thuan (view -> khung hinh), khong RTOS, khong HAL.
 * Chi HIEN THI; khong anh huong safety/FSM/motor.
 *
 * Bo cuc (moi hang toi da 21 ky tu):
 *   0  STATE: <ten state FSM>
 *   1  RANGE: <mm> MM            | RANGE: --- <STALE|TIMEOUT|ERROR|WAIT>
 *   2  IMU: <OK|STALE|TIMEOUT|ERROR|WAIT> [TILT]
 *   3  GZ: <+/-n> DPS            | GZ: ---       (toc do quay quanh Z, KHONG phai goc)
 *   4  SAFETY OK                 | danh sach co inhibit: STOP SENS TILT TASK
 * Khong bao gio in so khi mau khong hop le: mot con so trong duong nhu do duoc la
 * thu can tranh.
 */
typedef struct {
    car_state_t state;
    sample_status_t range_status;
    uint32_t range_mm;              /* chi dung khi range_status == SAMPLE_OK */
    sample_status_t imu_status;
    bool imu_valid;                 /* true khi co mau IMU hop le de in gyro */
    int16_t gyro_z_dps;
    bool tilt;
    uint32_t safety_bits;           /* gia tri egSafety (SAFETY_BIT_*) */
} status_view_t;

void status_screen_render(ssd1306_t *screen, const status_view_t *view);
#endif
