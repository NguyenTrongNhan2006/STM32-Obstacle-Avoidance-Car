#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "range_filter.h"

#define NEAR_BELOW 350U
#define CONFIRM 3U

static range_filter_t f;
static uint32_t t;

static sample_t mk(uint32_t mm, sample_status_t st)
{
    t += 60U;
    return (sample_t){ .value = mm, .unit = SAMPLE_UNIT_MM, .timestamp_ms = t, .status = st };
}
static sample_t feed(uint32_t mm)
{
    const sample_t in = mk(mm, SAMPLE_OK);
    return range_filter_apply(&f, &in);
}
static void reset(void) { t = 0U; range_filter_init(&f, NEAR_BELOW, CONFIRM); }

static void test_near_is_accepted_immediately(void)
{
    reset();
    for (int i = 0; i < 3; i++) { (void)feed(1000U); }
    const sample_t out = feed(200U);
    assert(out.status == SAMPLE_OK && out.value == 200U);
}

static void test_single_far_glitch_does_not_clear(void)
{
    reset();
    (void)feed(200U);
    const sample_t g = feed(3000U);
    assert(g.status == SAMPLE_OK && g.value < NEAR_BELOW);
    const sample_t back = feed(210U);
    assert(back.value == 210U);
}

static void test_clear_needs_confirm_consecutive_samples(void)
{
    reset();
    (void)feed(200U);
    assert(feed(900U).value < NEAR_BELOW);
    assert(feed(800U).value < NEAR_BELOW);
    const sample_t ok = feed(700U);
    assert(ok.status == SAMPLE_OK && ok.value == 700U); /* min cua 3 mau xac nhan */
}

static void test_confirmed_value_is_min_of_confirming_samples(void)
{
    reset();
    (void)feed(100U);
    (void)feed(900U);
    (void)feed(400U);
    assert(feed(800U).value == 400U);
}

static void test_near_in_middle_restarts_streak(void)
{
    reset();
    (void)feed(100U);
    (void)feed(900U);
    (void)feed(900U);
    (void)feed(300U);
    assert(feed(900U).value < NEAR_BELOW);
    assert(feed(900U).value < NEAR_BELOW);
    assert(feed(900U).value == 900U);
}

static void test_threshold_boundary(void)
{
    reset();
    assert(feed(349U).value == 349U);
    assert(feed(350U).value == 349U); /* 350 la 'thoang': phai cho xac nhan */
    (void)feed(350U);
    assert(feed(350U).value == 350U);
}

static void test_clear_stays_clear_without_reconfirm(void)
{
    reset();
    (void)feed(900U); (void)feed(900U); (void)feed(900U);
    assert(feed(1200U).value == 1200U);
}

static void test_non_ok_passes_through_and_breaks_streak(void)
{
    reset();
    (void)feed(200U);
    (void)feed(900U); (void)feed(900U);
    const sample_t bad_in = mk(0U, SAMPLE_TIMEOUT);
    const sample_t bad = range_filter_apply(&f, &bad_in);
    assert(bad.status == SAMPLE_TIMEOUT && bad.timestamp_ms == bad_in.timestamp_ms);
    assert(feed(900U).value < NEAR_BELOW);
}

static void test_timestamp_and_unit_come_from_current_sample(void)
{
    reset();
    (void)feed(200U);
    const sample_t in = mk(900U, SAMPLE_OK);
    const sample_t out = range_filter_apply(&f, &in);
    assert(out.timestamp_ms == in.timestamp_ms && out.unit == SAMPLE_UNIT_MM);
}

static void test_confirm_one_disables_filtering(void)
{
    t = 0U; range_filter_init(&f, NEAR_BELOW, 1U);
    (void)feed(100U);
    assert(feed(900U).value == 900U);
}

static void test_confirm_zero_is_treated_as_one(void)
{
    t = 0U; range_filter_init(&f, NEAR_BELOW, 0U);
    assert(feed(900U).value == 900U);
}

static void test_startup_is_conservative_until_confirmed(void)
{
    reset();
    assert(feed(900U).value < NEAR_BELOW);
    assert(feed(900U).value < NEAR_BELOW);
    assert(feed(900U).value == 900U);
}

static void test_null_args_are_safe(void)
{
    sample_t s = {0};
    range_filter_init(NULL, 1U, 1U);
    const sample_t out = range_filter_apply(NULL, &s);
    assert(out.status == SAMPLE_ERROR);
    const sample_t out2 = range_filter_apply(&f, NULL);
    assert(out2.status == SAMPLE_ERROR);
}

int main(void)
{
    test_near_is_accepted_immediately();
    test_single_far_glitch_does_not_clear();
    test_clear_needs_confirm_consecutive_samples();
    test_confirmed_value_is_min_of_confirming_samples();
    test_near_in_middle_restarts_streak();
    test_threshold_boundary();
    test_clear_stays_clear_without_reconfirm();
    test_non_ok_passes_through_and_breaks_streak();
    test_timestamp_and_unit_come_from_current_sample();
    test_confirm_one_disables_filtering();
    test_confirm_zero_is_treated_as_one();
    test_startup_is_conservative_until_confirmed();
    test_null_args_are_safe();
    puts("Host test passed: asymmetric range filter.");
    return 0;
}
