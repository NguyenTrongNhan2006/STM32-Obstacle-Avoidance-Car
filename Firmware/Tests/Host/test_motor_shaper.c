/* AT-6: guard dao chieu 60 ms va slew-rate phai tinh tu DAU RA VAT LY cua tung
 * banh, ke ca sau STOP/brake/safe-state. Mo hinh dau ra vat ly tu chan thuc te:
 * STBY thap -> 0; IN1=H,IN2=L -> +duty; IN1=L,IN2=H -> -duty; con lai -> 0.
 * Seed co dinh de tai lap duoc.
 */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "motor_tb6612.h"
#include "app_config.h"
#include "gpio.h"
#include "pwm.h"
#include "timebase.h"

static bool safe, stby_high;
static bool l_in1, l_in2, r_in1, r_in2;
static uint16_t l_pwm, r_pwm;
static uint32_t now_ms;

void gpio_emergency_stop(void) { stby_high = false; }
status_t gpio_write(gpio_pin_t pin, bool high)
{
    if (pin.pin == MOTOR_AIN1_PIN) { l_in1 = high; }
    else if (pin.pin == MOTOR_AIN2_PIN) { l_in2 = high; }
    else if (pin.pin == MOTOR_BIN1_PIN) { r_in1 = high; }
    else if (pin.pin == MOTOR_BIN2_PIN) { r_in2 = high; }
    return STATUS_OK;
}
status_t pwm_init(const pwm_config_t *c) { (void)c; return STATUS_OK; }
status_t pwm_write(uint8_t ch, uint16_t d)
{
    if (ch == MOTOR_LEFT_PWM_CHANNEL) { l_pwm = d; } else { r_pwm = d; }
    return STATUS_OK;
}
status_t pwm_stop(void) { l_pwm = 0U; r_pwm = 0U; return STATUS_OK; }
uint32_t timebase_now_ms(void) { return now_ms; }
static bool is_safe(void) { return safe; }
static bool raise_stby(void) { if (!safe) { return false; } stby_high = true; return true; }

static int phys(bool in1, bool in2, uint16_t pwm)
{
    if (!stby_high) { return 0; }
    if (in1 && !in2) { return (int)pwm; }
    if (!in1 && in2) { return -(int)pwm; }
    return 0;
}
static int phys_l(void) { return phys(l_in1, l_in2, l_pwm); }
static int phys_r(void) { return phys(r_in1, r_in2, r_pwm); }

#define STEP_MS 10U
typedef struct { int prev; int64_t last_pos_ms, last_neg_ms; } wheel_mon_t;

/* Bat bien tren dau ra vat ly cua mot banh sau moi buoc. */
static void check_wheel(wheel_mon_t *w, int now_phys, const char *name)
{
    const int max_accel = (int)(STEP_MS * MOTOR_RAMP_RATE_PER_MS); /* 30 */
    if (now_phys < 0 && w->last_pos_ms >= 0 &&
        (int64_t)now_ms - w->last_pos_ms < (int64_t)MOTOR_DIRECTION_BRAKE_MS) {
        printf("FAIL %s: dao chieu sau %lld ms (< %u ms) tai t=%u\n", name,
               (long long)((int64_t)now_ms - w->last_pos_ms), MOTOR_DIRECTION_BRAKE_MS, now_ms);
        assert(0);
    }
    if (now_phys > 0 && w->last_neg_ms >= 0 &&
        (int64_t)now_ms - w->last_neg_ms < (int64_t)MOTOR_DIRECTION_BRAKE_MS) {
        printf("FAIL %s: dao chieu sau %lld ms (< %u ms) tai t=%u\n", name,
               (long long)((int64_t)now_ms - w->last_neg_ms), MOTOR_DIRECTION_BRAKE_MS, now_ms);
        assert(0);
    }
    if (w->prev == 0 && now_phys != 0 && (now_phys > max_accel || now_phys < -max_accel)) {
        printf("FAIL %s: nhay tu 0 len %d (> %d) tai t=%u\n", name, now_phys, max_accel, now_ms);
        assert(0);
    }
    if (now_phys > 0) { w->last_pos_ms = now_ms; }
    if (now_phys < 0) { w->last_neg_ms = now_ms; }
    w->prev = now_phys;
}

static void run_script(const motor_cmd_t *cmds, const uint8_t *speeds, const bool *safes, unsigned n)
{
    wheel_mon_t l = { 0, -1, -1 }, r = { 0, -1, -1 };
    const motor_config_t cfg = { .is_safe = is_safe, .raise_stby = raise_stby };
    safe = true; now_ms = 1000U;
    assert(motor_init(&cfg) == STATUS_OK);
    for (unsigned i = 0; i < n; ++i) {
        now_ms += STEP_MS;
        safe = safes[i];
        (void)motor_apply(cmds[i], speeds[i]);
        check_wheel(&l, phys_l(), "left");
        check_wheel(&r, phys_r(), "right");
    }
}

static void test_stop_then_reverse_is_guarded(void)
{
    /* Chay toi toc do, STOP 1 buoc roi lui ngay: truoc day nhay 0 -> ~170 permille. */
    motor_cmd_t c[60]; uint8_t s[60]; bool sf[60]; unsigned i = 0;
    for (; i < 30; ++i) { c[i] = MOTOR_FORWARD; s[i] = 100U; sf[i] = true; }
    c[i] = MOTOR_STOP; s[i] = 0U; sf[i] = true; ++i;
    for (; i < 60; ++i) { c[i] = MOTOR_BACKWARD; s[i] = 100U; sf[i] = true; }
    run_script(c, s, sf, 60U);
}

static void test_safe_state_then_reverse_is_guarded(void)
{
    motor_cmd_t c[60]; uint8_t s[60]; bool sf[60]; unsigned i = 0;
    for (; i < 30; ++i) { c[i] = MOTOR_FORWARD; s[i] = 100U; sf[i] = true; }
    for (; i < 32; ++i) { c[i] = MOTOR_FORWARD; s[i] = 100U; sf[i] = false; } /* safety cat */
    for (; i < 60; ++i) { c[i] = MOTOR_BACKWARD; s[i] = 100U; sf[i] = true; }
    run_script(c, s, sf, 60U);
}

static void test_random_property(void)
{
    enum { N = 4000 };
    static motor_cmd_t c[N]; static uint8_t s[N]; static bool sf[N];
    uint32_t seed = 12345U;
    for (unsigned i = 0; i < N; ++i) {
        seed = seed * 1664525U + 1013904223U;
        c[i] = (motor_cmd_t)((seed >> 16) % 7U);
        s[i] = (uint8_t)((seed >> 8) % 101U);
        sf[i] = ((seed >> 4) % 16U) != 0U;
    }
    run_script(c, s, sf, N);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
    test_stop_then_reverse_is_guarded();
    test_safe_state_then_reverse_is_guarded();
    test_random_property();
    puts("Host test passed: motor shaper guard + slew (AT-6).");
    return 0;
}
