#include "plant.h"
#include "mpu6050_scale.h"

void plant_init(plant_t *p, int32_t wall_x_mm)
{
    *p = (plant_t){ .wall_x_mm = wall_x_mm, .cruise_mmps = 200, .decel_mmps2 = 1000,
                    .turn_dps = 120, .noise_mm = 8, .rng = 0x1234ABCDu,
                    .min_gap_mm = INT32_MAX };
}

static int32_t jitter(plant_t *p)
{
    p->rng = p->rng * 1664525u + 1013904223u;          /* LCG, seed co dinh */
    if (p->noise_mm == 0) { return 0; }
    return (int32_t)((p->rng >> 16) % (uint32_t)(2 * p->noise_mm + 1)) - p->noise_mm;
}

void plant_step(plant_t *p, motor_cmd_t cmd, uint32_t dt_ms)
{
    const int32_t dt = (int32_t)dt_ms;
    int32_t target = 0;
    if (cmd == MOTOR_FORWARD) { target = p->cruise_mmps; }
    if (target > p->speed_mmps) { p->speed_mmps = target; }                 /* tang toc tuc thoi */
    else {
        p->speed_mmps -= (p->decel_mmps2 * dt) / 1000;
        if (p->speed_mmps < target) { p->speed_mmps = target; }
    }
    if (p->heading_mdeg > -45000 && p->heading_mdeg < 45000) {              /* chi dich chuyen ve phia tuong khi huong ve no */
        p->x_mm += (p->speed_mmps * dt) / 1000;
    }
    if (cmd == MOTOR_TURN_LEFT)  { p->heading_mdeg += p->turn_dps * dt; }
    if (cmd == MOTOR_TURN_RIGHT) { p->heading_mdeg -= p->turn_dps * dt; }
    {
        const int32_t gap = p->wall_x_mm - p->x_mm;
        if (gap < p->min_gap_mm) { p->min_gap_mm = gap; }
    }
}

uint32_t plant_range_mm(plant_t *p)
{
    int32_t mm;
    if (p->blocked_everywhere) { mm = 150; }
    else if (p->heading_mdeg > -45000 && p->heading_mdeg < 45000) { mm = p->wall_x_mm - p->x_mm; }
    else { mm = 2000; }                                  /* huong ra khoang trong */
    mm += jitter(p);
    if (mm < 20) { mm = 20; }
    if (mm > 4000) { mm = 4000; }
    return (uint32_t)mm;
}

int16_t plant_gyro_z_raw(const plant_t *p, motor_cmd_t cmd)
{
    int32_t dps = 0;
    if (cmd == MOTOR_TURN_LEFT)  { dps = p->turn_dps; }
    if (cmd == MOTOR_TURN_RIGHT) { dps = -p->turn_dps; }
    return (int16_t)(dps * MPU6050_GYRO_LSB_PER_DPS);
}
