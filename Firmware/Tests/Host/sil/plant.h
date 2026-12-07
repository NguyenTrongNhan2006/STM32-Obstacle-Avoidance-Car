/* Plant mo phong 2D cho SIL: xe di thang/quay tai cho truoc mot buc tuong.
 * KHONG phai mo hinh dong luc hoc do duoc — moi tham so la gia dinh de chay
 * duoc FSM tren may tinh. Khong include HAL/RTOS. */
#ifndef SIL_PLANT_H
#define SIL_PLANT_H
#include "project_types.h"
#include "motor_tb6612.h"

typedef struct {
    int32_t x_mm;            /* vi tri doc truc +x; tuong o x = wall_x_mm */
    int32_t wall_x_mm;
    int32_t heading_mdeg;    /* 0 = huong ve phia tuong; +trai */
    int32_t speed_mmps;      /* van toc hien tai (co quan tinh khi phanh) */
    int32_t cruise_mmps;     /* [gia dinh] toc do khi FORWARD */
    int32_t decel_mmps2;     /* [gia dinh] giam toc khi lenh STOP */
    int32_t turn_dps;        /* [gia dinh] toc do quay; 0 = banh ket */
    int32_t noise_mm;        /* bien do nhieu range, seed co dinh */
    bool blocked_everywhere; /* goc cut: huong nao cung thay vat can gan */
    uint32_t rng;
    int32_t min_gap_mm;      /* khoang cach gan nhat toi tuong da dat */
} plant_t;

void plant_init(plant_t *p, int32_t wall_x_mm);
/* Tien mo phong dt_ms voi lenh dong co hien hanh. */
void plant_step(plant_t *p, motor_cmd_t cmd, uint32_t dt_ms);
/* Gia tri range HC-SR04 ly tuong + nhieu (mm). */
uint32_t plant_range_mm(plant_t *p);
/* Gyro Z tho (LSB) tu toc do quay that. */
int16_t plant_gyro_z_raw(const plant_t *p, motor_cmd_t cmd);
#endif
