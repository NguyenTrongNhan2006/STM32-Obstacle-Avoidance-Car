/* AT-1: STBY khong duoc nang len sau khi safety da chot STOP (TOCTOU).
 *
 * Kich ban: tDecision (P1) da qua predicate an toan, dang giua motor_apply();
 * tSafety (P4) preempt, chot STOP va keo STBY thap; tDecision chay tiep.
 * Preempt duoc mo phong tai lan ghi chan huong dau tien (hook trong gpio_write).
 * Ket qua dung: STBY van THAP khi motor_apply tra ve.
 */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "motor_tb6612.h"
#include "gpio.h"
#include "pwm.h"
#include "timebase.h"

static bool safe;
static bool stby_high;
static bool preempt_armed;
static uint32_t now_ms;

static void safety_preempts(void)
{
    safe = false;
    gpio_emergency_stop();
}

void gpio_emergency_stop(void) { stby_high = false; }
status_t gpio_write(gpio_pin_t pin, bool high)
{
    if (pin.pin == MOTOR_STBY_PIN) { stby_high = high; }
    else if (preempt_armed) { preempt_armed = false; safety_preempts(); }
    return STATUS_OK;
}
status_t pwm_init(const pwm_config_t *c) { (void)c; return STATUS_OK; }
status_t pwm_write(uint8_t ch, uint16_t duty) { (void)ch; (void)duty; return STATUS_OK; }
status_t pwm_stop(void) { return STATUS_OK; }
uint32_t timebase_now_ms(void) { return now_ms; }

static bool is_safe(void) { return safe; }
/* Mo hinh dung hop dong cua safety_raise_stby_if_clear(): kiem tra lai ngay luc ghi. */
static bool raise_stby(void)
{
    if (!safe) { return false; }
    stby_high = true;
    return true;
}

static void test_stby_stays_low_after_preempting_stop(void)
{
    const motor_config_t config = { .is_safe = is_safe, .raise_stby = raise_stby };
    safe = true;
    now_ms = 1000U;
    assert(motor_init(&config) == STATUS_OK);
    preempt_armed = true;
    (void)motor_apply(MOTOR_FORWARD, 50U);
    assert(!safe);       /* the preemption really happened inside motor_apply */
    assert(!stby_high);  /* ... and the bridge must not be re-enabled after it */
}

static void test_stby_raised_when_safe(void)
{
    const motor_config_t config = { .is_safe = is_safe, .raise_stby = raise_stby };
    safe = true;
    preempt_armed = false;
    now_ms = 2000U;
    assert(motor_init(&config) == STATUS_OK);
    assert(!stby_high);
    assert(motor_apply(MOTOR_FORWARD, 50U) == STATUS_OK);
    assert(stby_high);   /* the fix must not make the bridge permanently dead */
}

int main(void)
{
    test_stby_stays_low_after_preempting_stop();
    test_stby_raised_when_safe();
    puts("Host test passed: motor STBY race (AT-1).");
    return 0;
}
