#ifndef ECHO_CAPTURE_H
#define ECHO_CAPTURE_H
#include "project_types.h"

/* Logic thuan C cua mot phep do Echo (khong HAL, khong thanh ghi) de test duoc
 * tren may tinh. timebase.c chi doc thanh ghi TIM2, doi thanh bit su kien roi
 * goi cac ham o day.
 *
 * Phan vai (khong can critical section khi doc):
 *   - Tien canh (tSensor): echo_capture_arm(), echo_capture_poll().
 *   - ISR: chi echo_capture_on_irq(), chuyen ARMED -> DONE hoac OVERRUN.
 */
typedef enum {
    ECHO_IDLE = 0,   /* chua arm, hoac ket qua da duoc lay */
    ECHO_ARMED,      /* dang cho canh xuong */
    ECHO_DONE,       /* width_us la do rong xung hop le */
    ECHO_OVERRUN     /* bo dem tran truoc khi co canh xuong */
} echo_state_t;

/* Bit su kien do ISR dich tu TIM_SR. */
#define ECHO_EVT_UPDATE  0x1U  /* bo dem tran (URS = 1 nen khong tu canh len) */
#define ECHO_EVT_RISING  0x2U  /* IC1: canh len cua Echo (CC1IF) */
#define ECHO_EVT_FALLING 0x4U  /* IC2: canh xuong, CCR2 la do rong xung */

typedef struct {
    volatile echo_state_t state;
    volatile uint32_t width_us;
    volatile bool rising_seen;   /* da thay canh len ke tu lan arm */
} echo_capture_t;

void echo_capture_arm(echo_capture_t *capture);
void echo_capture_on_irq(echo_capture_t *capture, uint32_t events, uint32_t ccr2);
/* STATUS_OK: *width_us hop le. STATUS_TIMEOUT: tran bo dem hoac het han.
 * STATUS_NOT_READY: dang do hoac chua arm. elapsed_ms tinh tu luc arm. */
status_t echo_capture_poll(echo_capture_t *capture, uint32_t elapsed_ms,
                           uint32_t timeout_ms, uint32_t *width_us);
#endif
