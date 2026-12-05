/* Logic Echo thuan C (echo_capture.c). Seed khong can: kich ban co dinh. */
#include <assert.h>
#include <stdio.h>
#include "echo_capture.h"

#define ARMED_T() ((echo_capture_t){ 0 })

static echo_capture_t armed(void)
{
    echo_capture_t c = ARMED_T();
    echo_capture_arm(&c);
    return c;
}

static void test_normal_measurement(void)
{
    echo_capture_t c = armed();
    uint32_t w = 0U;
    assert(echo_capture_poll(&c, 0U, 30U, &w) == STATUS_NOT_READY);
    echo_capture_on_irq(&c, ECHO_EVT_RISING, 0U);        /* canh len khong ket thuc phep do */
    assert(echo_capture_poll(&c, 1U, 30U, &w) == STATUS_NOT_READY);
    echo_capture_on_irq(&c, ECHO_EVT_FALLING, 2332U);
    assert(echo_capture_poll(&c, 2U, 30U, &w) == STATUS_OK && w == 2332U);
    assert(echo_capture_poll(&c, 3U, 30U, &w) == STATUS_NOT_READY); /* ket qua chi lay mot lan */
}

static void test_counter_overrun_is_timeout(void)
{
    echo_capture_t c = armed();
    uint32_t w = 0U;
    echo_capture_on_irq(&c, ECHO_EVT_RISING, 0U);
    echo_capture_on_irq(&c, ECHO_EVT_UPDATE, 0U);
    assert(echo_capture_poll(&c, 1U, 30U, &w) == STATUS_TIMEOUT);
    assert(echo_capture_poll(&c, 2U, 30U, &w) == STATUS_NOT_READY);
}

static void test_update_and_falling_together_prefers_timeout(void)
{
    echo_capture_t c = armed();
    uint32_t w = 0U;
    echo_capture_on_irq(&c, ECHO_EVT_RISING | ECHO_EVT_UPDATE | ECHO_EVT_FALLING, 5000U);
    assert(echo_capture_poll(&c, 1U, 30U, &w) == STATUS_TIMEOUT);
}

static void test_soft_deadline(void)
{
    echo_capture_t c = armed();
    uint32_t w = 0U;
    assert(echo_capture_poll(&c, 29U, 30U, &w) == STATUS_NOT_READY);
    assert(echo_capture_poll(&c, 30U, 30U, &w) == STATUS_TIMEOUT);
}

static void test_events_ignored_when_not_armed(void)
{
    echo_capture_t c = ARMED_T();
    uint32_t w = 0U;
    echo_capture_on_irq(&c, ECHO_EVT_RISING | ECHO_EVT_FALLING | ECHO_EVT_UPDATE, 100U);
    assert(echo_capture_poll(&c, 0U, 30U, &w) == STATUS_NOT_READY);
}

/* Loi AT-3: canh xuong den khi CHUA co canh len nao ke tu arm (Echo dang cao
 * truoc luc arm, hoac nhieu). CCR2 luc nay la thoi gian tu luc arm chu khong phai
 * do rong xung Echo, nen khong duoc coi la mau hop le. */
static void test_falling_without_rising_is_not_a_measurement(void)
{
    echo_capture_t c = armed();
    uint32_t w = 0U;
    echo_capture_on_irq(&c, ECHO_EVT_FALLING, 7777U);
    assert(echo_capture_poll(&c, 1U, 30U, &w) == STATUS_NOT_READY); /* van dang cho */
    assert(echo_capture_poll(&c, 30U, 30U, &w) == STATUS_TIMEOUT);  /* roi het han, khong co mau */
}

static void test_valid_pulse_after_spurious_falling_still_measured(void)
{
    echo_capture_t c = armed();
    uint32_t w = 0U;
    echo_capture_on_irq(&c, ECHO_EVT_FALLING, 7777U);               /* bi bo qua */
    echo_capture_on_irq(&c, ECHO_EVT_RISING, 0U);
    echo_capture_on_irq(&c, ECHO_EVT_FALLING, 1500U);
    assert(echo_capture_poll(&c, 2U, 30U, &w) == STATUS_OK && w == 1500U);
}

static void test_rising_and_falling_in_one_irq_is_measured(void)
{
    echo_capture_t c = armed();
    uint32_t w = 0U;
    echo_capture_on_irq(&c, ECHO_EVT_RISING | ECHO_EVT_FALLING, 400U);
    assert(echo_capture_poll(&c, 1U, 30U, &w) == STATUS_OK && w == 400U);
}

static void test_rearm_forgets_previous_rising(void)
{
    echo_capture_t c = armed();
    uint32_t w = 0U;
    echo_capture_on_irq(&c, ECHO_EVT_RISING, 0U);
    echo_capture_arm(&c);                                            /* phep do moi */
    echo_capture_on_irq(&c, ECHO_EVT_FALLING, 999U);
    assert(echo_capture_poll(&c, 1U, 30U, &w) == STATUS_NOT_READY);
}

int main(void)
{
    test_normal_measurement();
    test_counter_overrun_is_timeout();
    test_update_and_falling_together_prefers_timeout();
    test_soft_deadline();
    test_events_ignored_when_not_armed();
    test_falling_without_rising_is_not_a_measurement();
    test_valid_pulse_after_spurious_falling_still_measured();
    test_rising_and_falling_in_one_irq_is_measured();
    test_rearm_forgets_previous_rising();
    puts("Host test passed: echo capture logic.");
    return 0;
}
