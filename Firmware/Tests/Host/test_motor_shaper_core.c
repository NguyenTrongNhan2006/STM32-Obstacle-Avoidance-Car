/* Test truc tiep motor_shaper (thuan C), khong qua driver/GPIO. */
#include <assert.h>
#include <stdio.h>
#include "app_config.h"
#include "motor_shaper.h"

static motor_shaper_t s;

static shaper_plan_t go(motor_cmd_t c, uint8_t speed, uint32_t now)
{
    const shaper_plan_t p = motor_shaper_plan(&s, c, speed, now);
    motor_shaper_commit(&s, &p, now);
    return p;
}

static void test_slew_up_is_bounded_and_reaches_target(void)
{
    motor_shaper_init(&s);
    uint32_t now = 1000U;
    uint16_t prev = go(MOTOR_FORWARD, 100U, now).duty_per_mille;
    assert(prev > 0U && prev < 1000U);
    for (int i = 0; i < 200 && prev < 1000U; i++) {
        now += 10U;
        const uint16_t d = go(MOTOR_FORWARD, 100U, now).duty_per_mille;
        assert(d >= prev && (uint32_t)(d - prev) <= 10U * MOTOR_RAMP_RATE_PER_MS);
        prev = d;
    }
    assert(prev == 1000U);
}

static void test_long_gap_does_not_jump_to_target(void)
{
    motor_shaper_init(&s);
    (void)go(MOTOR_FORWARD, 100U, 1000U);
    const uint16_t before = s.duty_per_mille;
    const uint16_t d = go(MOTOR_FORWARD, 100U, 1500U).duty_per_mille; /* khoang tre 500 ms */
    assert((uint32_t)(d - before) <= 100U * MOTOR_RAMP_RATE_PER_MS); /* dt bi kep o 100 ms */
    assert(d < 1000U);
}

static void test_decel_is_twice_as_fast(void)
{
    motor_shaper_init(&s);
    uint32_t now = 1000U;
    for (int i = 0; i < 200; i++) { now += 10U; (void)go(MOTOR_FORWARD, 100U, now); }
    assert(s.duty_per_mille == 1000U);
    now += 10U;
    const uint16_t d = go(MOTOR_FORWARD, 0U, now).duty_per_mille;
    assert(d == 1000U - 2U * 10U * MOTOR_RAMP_RATE_PER_MS);
}

static void test_reverse_is_blocked_inside_window_and_released_after(void)
{
    motor_shaper_init(&s);
    uint32_t now = 1000U;
    (void)go(MOTOR_FORWARD, 50U, now);
    shaper_plan_t p = go(MOTOR_BACKWARD, 50U, now + MOTOR_DIRECTION_BRAKE_MS - 1U);
    assert(p.left == WHEEL_BRAKE && p.right == WHEEL_BRAKE && p.duty_per_mille == 0U);
    assert(s.applied_left == WHEEL_BRAKE && s.duty_per_mille == 0U);
    p = go(MOTOR_BACKWARD, 50U, now + MOTOR_DIRECTION_BRAKE_MS);
    assert(p.left == WHEEL_REVERSE && p.right == WHEEL_REVERSE && p.duty_per_mille > 0U);
}

static void test_guard_survives_stop_in_between(void)
{
    motor_shaper_init(&s);
    (void)go(MOTOR_FORWARD, 50U, 1000U);
    (void)go(MOTOR_STOP, 0U, 1010U);
    const shaper_plan_t p = go(MOTOR_BACKWARD, 50U, 1020U);
    assert(p.duty_per_mille == 0U && p.left == WHEEL_BRAKE);
}

static void test_guard_survives_safe_state(void)
{
    motor_shaper_init(&s);
    (void)go(MOTOR_FORWARD, 50U, 1000U);
    motor_shaper_safe_state(&s, 1005U);
    assert(s.applied_left == WHEEL_COAST && s.duty_per_mille == 0U);
    /* tung banh rieng le deu giu guard (lenh luon dieu khien ca hai banh) */
    assert(s.last_dir_left == WHEEL_FORWARD && s.last_drive_ms_left == 1005U);
    assert(s.last_dir_right == WHEEL_FORWARD && s.last_drive_ms_right == 1005U);
    const shaper_plan_t p = motor_shaper_plan(&s, MOTOR_BACKWARD, 50U, 1030U);
    assert(p.duty_per_mille == 0U && p.left == WHEEL_BRAKE);
    /* goi lap lai khi da o safe state khong keo dai guard */
    motor_shaper_safe_state(&s, 1060U);
    assert(motor_shaper_plan(&s, MOTOR_BACKWARD, 50U, 1070U).left == WHEEL_REVERSE);
}

static void test_uncommitted_plan_changes_nothing(void)
{
    motor_shaper_init(&s);
    (void)motor_shaper_plan(&s, MOTOR_FORWARD, 100U, 1000U);
    assert(s.duty_per_mille == 0U && s.applied_left == WHEEL_COAST &&
           s.last_dir_left == WHEEL_COAST);
}

static void test_stop_resets_ramp_to_zero(void)
{
    motor_shaper_init(&s);
    uint32_t now = 1000U;
    for (int i = 0; i < 50; i++) { now += 10U; (void)go(MOTOR_FORWARD, 100U, now); }
    (void)go(MOTOR_STOP, 0U, now + 10U);
    assert(s.duty_per_mille == 0U);
    const uint16_t d = go(MOTOR_FORWARD, 100U, now + 200U).duty_per_mille;
    assert(d <= 10U); /* khoi dong mem lai tu 0, khong tu duty cu */
}

static void test_turn_commands_use_opposite_wheel_dirs(void)
{
    motor_shaper_init(&s);
    shaper_plan_t p = go(MOTOR_TURN_LEFT, 30U, 1000U);
    assert(p.left == WHEEL_REVERSE && p.right == WHEEL_FORWARD);
    motor_shaper_init(&s);
    p = go(MOTOR_TURN_RIGHT, 30U, 1000U);
    assert(p.left == WHEEL_FORWARD && p.right == WHEEL_REVERSE);
}

static void test_zero_speed_move_reports_brake(void)
{
    motor_shaper_init(&s);
    const shaper_plan_t p = go(MOTOR_FORWARD, 0U, 1000U);
    assert(p.duty_per_mille == 0U && s.applied_left == WHEEL_BRAKE);
    assert(s.last_dir_left == WHEEL_COAST); /* chua cap duty thi chua tinh la da quay */
}

static void test_null_is_safe(void)
{
    motor_shaper_init(NULL);
    const shaper_plan_t p = motor_shaper_plan(NULL, MOTOR_FORWARD, 50U, 1U);
    assert(p.duty_per_mille == 0U && p.left == WHEEL_BRAKE);
    motor_shaper_commit(NULL, &p, 1U);
    motor_shaper_commit(&s, NULL, 1U);
    motor_shaper_safe_state(NULL, 1U);
}

int main(void)
{
    test_slew_up_is_bounded_and_reaches_target();
    test_long_gap_does_not_jump_to_target();
    test_decel_is_twice_as_fast();
    test_reverse_is_blocked_inside_window_and_released_after();
    test_guard_survives_stop_in_between();
    test_guard_survives_safe_state();
    test_uncommitted_plan_changes_nothing();
    test_stop_resets_ramp_to_zero();
    test_turn_commands_use_opposite_wheel_dirs();
    test_zero_speed_move_reports_brake();
    test_null_is_safe();
    puts("Host test passed: motor_shaper core (pure).");
    return 0;
}
