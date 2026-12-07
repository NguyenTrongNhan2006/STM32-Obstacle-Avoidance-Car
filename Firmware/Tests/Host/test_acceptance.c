/* 6 acceptance test SIL: FSM that (obstacle_avoidance.c) + plant mo phong.
 * Ket qua la MO PHONG voi tham so gia dinh (xem plant.h), khong phai so do tren xe. */
#include <assert.h>
#include <stdio.h>
#include "obstacle_avoidance.h"
#include "app_config.h"
#include "sil/plant.h"

#define DT_MS 20U

typedef struct {
    plant_t plant;
    avoidance_context_t ctx;
    motor_cmd_t cmd;            /* lenh o tick truoc, ap vao plant */
    uint32_t now;
    bool safe;
    bool range_ok;              /* false = HC-SR04 mat tin hieu */
    bool imu_ok;
    int turn_timeouts;
} sim_t;

static void sim_init(sim_t *s, int32_t wall_mm)
{
    *s = (sim_t){ .now = 1000U, .safe = true, .range_ok = true, .imu_ok = true, .cmd = MOTOR_STOP };
    plant_init(&s->plant, wall_mm);
    assert(obstacle_avoidance_init(&s->ctx) == STATUS_OK);
}

static void sim_tick(sim_t *s)
{
    sample_t r;
    imu_sample_t i;
    avoidance_input_t in;
    car_state_t before = s->ctx.state;
    plant_step(&s->plant, s->cmd, DT_MS);
    s->now += DT_MS;
    r = (sample_t){ plant_range_mm(&s->plant), SAMPLE_UNIT_MM, s->now,
                    s->range_ok ? SAMPLE_OK : SAMPLE_TIMEOUT };
    i = (imu_sample_t){ .gyro_raw = { 0, 0, plant_gyro_z_raw(&s->plant, s->cmd) },
                        .timestamp_ms = s->now, .status = s->imu_ok ? SAMPLE_OK : SAMPLE_TIMEOUT };
    in = (avoidance_input_t){ .range = &r, .imu = &i, .safety_clear = s->safe, .now_ms = s->now };
    assert(obstacle_avoidance_update(&s->ctx, &in, &s->cmd) == STATUS_OK);
    if ((before == CAR_TURN_LEFT || before == CAR_TURN_RIGHT) && s->ctx.state == CAR_STOP) {
        s->turn_timeouts++;
    }
}

static bool run_until(sim_t *s, car_state_t want, uint32_t max_ms)
{
    for (uint32_t t = 0; t < max_ms; t += DT_MS) {
        sim_tick(s);
        if (s->ctx.state == want) { return true; }
    }
    return false;
}

/* AT-1: tien toi tuong, dung truoc khi cham (co quan tinh phanh + nhieu range). */
static void at1_stops_before_wall(void)
{
    sim_t s; sim_init(&s, 1500);
    assert(run_until(&s, CAR_STOP, 20000U));
    for (int k = 0; k < 20; k++) { sim_tick(&s); if (s.ctx.state != CAR_STOP) { break; } }
    assert(s.plant.min_gap_mm > 0);                    /* khong dam tuong */
    assert(s.plant.min_gap_mm >= 100);                 /* con du khoang tru phanh (mo phong) */
}

/* AT-2: gap vat -> quay ~90 do -> huong thoang -> di tiep, bo dem retry xoa. */
static void at2_turns_and_resumes(void)
{
    sim_t s; sim_init(&s, 1500);
    assert(run_until(&s, CAR_TURN_LEFT, 20000U));
    assert(run_until(&s, CAR_CHECK, 3000U));
    assert(s.plant.heading_mdeg >= 85000 && s.plant.heading_mdeg <= 130000);
    assert(run_until(&s, CAR_FORWARD, 1000U));
    assert(s.ctx.attempts == 0U);
}

/* AT-3: banh ket (khong quay duoc) -> timeout = that bai, het ngan sach -> FAULT, motor STOP. */
static void at3_stuck_wheels_end_in_fault(void)
{
    sim_t s; sim_init(&s, 1500);
    s.plant.turn_dps = 0;
    assert(run_until(&s, CAR_FAULT, 60000U));
    assert(s.turn_timeouts == (int)MAX_AVOIDANCE_ATTEMPTS);
    assert(s.cmd == MOTOR_STOP);
    for (int k = 0; k < 100; k++) { sim_tick(&s); assert(s.ctx.state == CAR_FAULT && s.cmd == MOTOR_STOP); }
}

/* AT-4: mat tin hieu sieu am khi dang chay -> FAULT ngay o tick do, khong chay mu. */
static void at4_range_dropout_faults(void)
{
    sim_t s; sim_init(&s, 4000);
    assert(run_until(&s, CAR_FORWARD, 200U));
    s.range_ok = false;
    sim_tick(&s);
    assert(s.ctx.state == CAR_FAULT && s.cmd == MOTOR_STOP);
}

/* AT-5: safety cat khi dang chay -> IDLE + STOP cung tick; khong chay lai khi con inhibit. */
static void at5_safety_trip_stops_same_tick(void)
{
    sim_t s; sim_init(&s, 4000);
    assert(run_until(&s, CAR_FORWARD, 200U));
    s.safe = false;
    sim_tick(&s);
    assert(s.ctx.state == CAR_IDLE && s.cmd == MOTOR_STOP);
    for (int k = 0; k < 50; k++) { sim_tick(&s); assert(s.ctx.state == CAR_IDLE && s.cmd == MOTOR_STOP); }
    s.safe = true;
    assert(run_until(&s, CAR_FORWARD, 200U));
}

/* AT-6: mat IMU giua luc quay -> FAULT; FAULT chot du moi thu phuc hoi (can rearm). */
static void at6_imu_loss_during_turn_latches_fault(void)
{
    sim_t s; sim_init(&s, 1500);
    assert(run_until(&s, CAR_TURN_LEFT, 20000U));
    s.imu_ok = false;
    sim_tick(&s);
    assert(s.ctx.state == CAR_FAULT && s.cmd == MOTOR_STOP);
    s.imu_ok = true;
    for (int k = 0; k < 100; k++) { sim_tick(&s); assert(s.ctx.state == CAR_FAULT && s.cmd == MOTOR_STOP); }
}

int main(void)
{
    at1_stops_before_wall();
    at2_turns_and_resumes();
    at3_stuck_wheels_end_in_fault();
    at4_range_dropout_faults();
    at5_safety_trip_stops_same_tick();
    at6_imu_loss_during_turn_latches_fault();
    puts("Host test passed: SIL acceptance AT-1..AT-6 (mo phong, tham so gia dinh).");
    return 0;
}
