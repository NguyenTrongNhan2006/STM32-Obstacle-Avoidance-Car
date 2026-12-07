#include "ultrasonic_convert.h"

uint32_t ultrasonic_pulse_to_mm(uint32_t pulse_us)
{
    uint32_t mm;

    /* Bao hoa truoc khi nhan: pulse_us * 1715 tran uint32 khi pulse_us > ~2,5 trieu.
     * Bo dem 16 bit khong bao gio sinh ra gia tri nay, nhung ham khong tin vao nguoi goi. */
    if (pulse_us > ULTRASONIC_MAX_PULSE_US) { return ULTRASONIC_MAX_VALID_MM; }
    mm = (pulse_us * ULTRASONIC_MM_NUM) / ULTRASONIC_MM_DEN;

    if (mm < ULTRASONIC_MIN_VALID_MM) {
        mm = ULTRASONIC_MIN_VALID_MM;
    } else if (mm > ULTRASONIC_MAX_VALID_MM) {
        mm = ULTRASONIC_MAX_VALID_MM;
    } else {
        /* trong dai tin cay, giu nguyen */
    }
    return mm;
}
