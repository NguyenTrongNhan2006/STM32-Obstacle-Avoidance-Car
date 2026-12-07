/* FSM tranh vat can: ham thuan, dau vao tuong minh, khong HAL/RTOS. */
#include <assert.h>
#include <stdio.h>
#include "obstacle_avoidance.h"
#include "app_config.h"

static uint32_t now;
static avoidance_context_t ctx;
static motor_cmd_t req;

static imu_sample_t imu_ok(int16_t gz)
{
    imu_sample_t i = { .gyro_raw = { 0, 0, gz }, .timestamp_ms = now, .status = SAMPLE_OK };
    return i;
}
static void step(const sample_t *r, const imu_sample_t *i, bool safe, uint32_t dt)
{
    const avoidance_input_t in = { .range = r, .imu = i, .safety_clear = safe, .now_ms = now += dt };
    assert(obstacle_avoidance_update(&ctx, &in, &req) == STATUS_OK);
}
/* Mot buoc voi range moi (timestamp = now) va imu ok. */
static void tick(uint32_t mm, int16_t gz, bool safe, uint32_t dt)
{
    sample_t r; imu_sample_t i;
    r = (sample_t){ mm, SAMPLE_UNIT_MM, now + dt, SAMPLE_OK };
    i = imu_ok(gz);
    i.timestamp_ms = now + dt;
    step(&r, &i, safe, dt);
}
static void reset(void) { now = 1000U; assert(obstacle_avoidance_init(&ctx) == STATUS_OK); }

static void test_idle_to_forward_needs_clear_range_and_safety(void)
{
    reset();
    tick(D_CLEAR_MM - 1U, 0, true, 20U);   assert(ctx.state == CAR_IDLE && req == MOTOR_STOP);
    tick(D_CLEAR_MM, 0, false, 20U);       assert(ctx.state == CAR_IDLE && req == MOTOR_STOP);
    tick(D_CLEAR_MM, 0, true, 20U);        assert(ctx.state == CAR_FORWARD && req == MOTOR_FORWARD);
}

static void test_hysteresis_between_stop_and_clear(void)
{
    reset();
    tick(1000U, 0, true, 20U);             assert(ctx.state == CAR_FORWARD);
    tick(D_STOP_MM + 1U, 0, true, 20U);    assert(ctx.state == CAR_FORWARD && req == MOTOR_FORWARD);
    tick(D_STOP_MM, 0, true, 20U);         assert(ctx.state == CAR_STOP && req == MOTOR_STOP);
}

static void test_stale_range_is_fault_when_moving_but_not_when_idle(void)
{
    sample_t old; imu_sample_t i;
    reset();
    old = (sample_t){ 1000U, SAMPLE_UNIT_MM, now, SAMPLE_OK };
    i = imu_ok(0);
    step(&old, &i, true, SENSOR_STALE_MS + 1U);
    assert(ctx.state == CAR_IDLE);          /* khong co bang chung de bat dau, khong phai fault */
    tick(1000U, 0, true, 20U);
    assert(ctx.state == CAR_FORWARD);
    old = (sample_t){ 1000U, SAMPLE_UNIT_MM, now, SAMPLE_OK };
    step(&old, &i, true, SENSOR_STALE_MS + 1U);
    assert(ctx.state == CAR_FAULT && req == MOTOR_STOP);
    tick(1000U, 0, true, 20U);              /* FAULT chot, khong tu chay lai */
    assert(ctx.state == CAR_FAULT && req == MOTOR_STOP);
}

static void test_unsafe_returns_to_idle(void)
{
    reset();
    tick(1000U, 0, true, 20U);              assert(ctx.state == CAR_FORWARD);
    tick(1000U, 0, false, 20U);             assert(ctx.state == CAR_IDLE && req == MOTOR_STOP);
}

/* Dua FSM toi CAR_TURN_LEFT (attempt 1). */
static void go_to_first_turn(void)
{
    reset();
    tick(1000U, 0, true, 20U);
    tick(D_STOP_MM, 0, true, 20U);          assert(ctx.state == CAR_STOP);
    tick(D_STOP_MM, 0, true, 20U);          assert(ctx.state == CAR_TURN_LEFT);
}

static void test_turn_completes_on_yaw_target(void)
{
    int guard = 0;
    go_to_first_turn();
    while (ctx.state == CAR_TURN_LEFT && guard++ < 200) {
        tick(D_STOP_MM, 30000, true, 10U);  /* ~229 deg/s, vuot dead-band */
    }
    assert(ctx.state == CAR_CHECK && guard < 100);
}

static void test_check_accepts_only_sample_taken_after_entering_check(void)
{
    sample_t stale; imu_sample_t i = imu_ok(0);
    int guard = 0;
    go_to_first_turn();
    while (ctx.state == CAR_TURN_LEFT && guard++ < 200) { tick(D_STOP_MM, 30000, true, 10U); }
    assert(ctx.state == CAR_CHECK);
    stale = (sample_t){ 1000U, SAMPLE_UNIT_MM, now - 5U, SAMPLE_OK };   /* lay truoc khi vao CHECK */
    i.timestamp_ms = now + 10U;
    step(&stale, &i, true, 10U);
    assert(ctx.state == CAR_CHECK);
    tick(1000U, 0, true, 10U);              /* mau moi, thoang */
    assert(ctx.state == CAR_FORWARD && req == MOTOR_FORWARD);
}

static void test_exhausted_attempts_end_in_fault(void)
{
    int guard = 0;
    reset();
    tick(1000U, 0, true, 20U);
    tick(D_STOP_MM, 0, true, 20U);          assert(ctx.state == CAR_STOP);
    while (ctx.state != CAR_FAULT && guard++ < 4000) {
        if (ctx.state == CAR_TURN_LEFT || ctx.state == CAR_TURN_RIGHT) {
            tick(D_STOP_MM, 30000, true, 10U);
        } else {
            tick(D_STOP_MM, 0, true, 10U);  /* van bi chan */
        }
    }
    assert(ctx.state == CAR_FAULT && req == MOTOR_STOP);
}

/* Turn het gio ma chua dat goc muc tieu la lan thu THAT BAI: khong duoc coi nhu
 * da quay xong. Truoc day timeout nhay sang CHECK, mot mau thoang la di thang. */
static void test_turn_timeout_is_a_failed_attempt(void)
{
    int guard = 0;
    go_to_first_turn();
    while (ctx.state == CAR_TURN_LEFT && guard++ < 300) {
        tick(1000U, 0, true, 10U);          /* khong quay (gyro 0), phia truoc thoang */
    }
    assert(ctx.state == CAR_STOP);
    assert(ctx.state != CAR_CHECK && ctx.state != CAR_FORWARD);
    assert(guard * 10 >= (int)T_TURN_TIMEOUT_MS);
}

static void test_repeated_turn_timeouts_end_in_fault(void)
{
    int guard = 0;
    reset();
    tick(1000U, 0, true, 20U);
    tick(D_STOP_MM, 0, true, 20U);
    while (ctx.state != CAR_FAULT && guard++ < 6000) {
        tick(1000U, 0, true, 10U);          /* khong bao gio quay duoc */
        assert(ctx.state != CAR_FORWARD || guard < 2);
    }
    assert(ctx.state == CAR_FAULT);
}

/* IMU mat luc dang quay: khong co nhanh quay open-loop. safety_monitor cung chot
 * SENSOR_FAULT trong truong hop nay, nen FSM phai di thang toi FAULT. */
static void test_imu_loss_during_turn_is_fault(void)
{
    sample_t r; imu_sample_t i;
    go_to_first_turn();
    r = (sample_t){ D_STOP_MM, SAMPLE_UNIT_MM, now + 10U, SAMPLE_OK };
    i = (imu_sample_t){ .timestamp_ms = now + 10U, .status = SAMPLE_TIMEOUT };
    step(&r, &i, true, 10U);
    assert(ctx.state == CAR_FAULT && req == MOTOR_STOP);
}

int main(void)
{
    test_idle_to_forward_needs_clear_range_and_safety();
    test_hysteresis_between_stop_and_clear();
    test_stale_range_is_fault_when_moving_but_not_when_idle();
    test_unsafe_returns_to_idle();
    test_turn_completes_on_yaw_target();
    test_check_accepts_only_sample_taken_after_entering_check();
    test_exhausted_attempts_end_in_fault();
    test_turn_timeout_is_a_failed_attempt();
    test_repeated_turn_timeouts_end_in_fault();
    test_imu_loss_during_turn_is_fault();
    puts("Host test passed: FSM characterization.");
    return 0;
}
