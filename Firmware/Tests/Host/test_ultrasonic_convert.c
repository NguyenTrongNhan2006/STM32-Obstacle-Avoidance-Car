/* Bien quy doi us -> mm. Gia tri tinh tay: 1 us = 0,1715 mm. */
#include <assert.h>
#include <stdio.h>
#include "ultrasonic_convert.h"

static void test_boundaries(void)
{
    assert(ultrasonic_pulse_to_mm(0U) == 20U);        /* kep duoi */
    assert(ultrasonic_pulse_to_mm(116U) == 20U);      /* 19,89 mm -> kep len 20 */
    assert(ultrasonic_pulse_to_mm(117U) == 20U);      /* 20,06 mm */
    assert(ultrasonic_pulse_to_mm(2332U) == 399U);    /* 399,9 mm, cat xuong */
    assert(ultrasonic_pulse_to_mm(5831U) == 1000U);   /* 1000,02 mm */
    assert(ultrasonic_pulse_to_mm(23323U) == 3999U);  /* 3999,89 mm */
    assert(ultrasonic_pulse_to_mm(23324U) == 4000U);  /* 4000,06 mm */
    assert(ultrasonic_pulse_to_mm(23325U) == 4000U);
    assert(ultrasonic_pulse_to_mm(65535U) == 4000U);  /* bo dem 16 bit day, kep tren */
}

static void test_monotonic_and_in_range_over_counter_range(void)
{
    uint32_t prev = 0U;
    for (uint32_t us = 0U; us <= 65535U; ++us) {
        const uint32_t mm = ultrasonic_pulse_to_mm(us);
        assert(mm >= ULTRASONIC_MIN_VALID_MM && mm <= ULTRASONIC_MAX_VALID_MM);
        assert(mm >= prev);
        prev = mm;
    }
}

/* Gia tri vuot bo dem 16 bit (loi thanh ghi/giao dien): khong duoc tran uint32
 * roi tra mot khoang cach nho gia. vi du 2506687 us tran uint32 va cho ra 400 mm. */
static void test_huge_pulse_saturates_instead_of_wrapping(void)
{
    assert(ultrasonic_pulse_to_mm(0xFFFFFFFFU) == 4000U);
    assert(ultrasonic_pulse_to_mm(2506687U) == 4000U);   /* 2506687 * 1715 mod 2^32 / 10000 = 400 */
}

int main(void)
{
    test_boundaries();
    test_monotonic_and_in_range_over_counter_range();
    test_huge_pulse_saturates_instead_of_wrapping();
    puts("Host test passed: ultrasonic us->mm conversion.");
    return 0;
}
