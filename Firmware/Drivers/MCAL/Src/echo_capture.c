#include "echo_capture.h"

void echo_capture_arm(echo_capture_t *capture)
{
    capture->state = ECHO_ARMED;
    capture->width_us = 0U;
    capture->rising_seen = false;
}

void echo_capture_on_irq(echo_capture_t *capture, uint32_t events, uint32_t ccr2)
{
    if ((events & ECHO_EVT_UPDATE) != 0U) {
        /* Nho URS = 1, update chi den tu tran bo dem that: xung Echo dai hon
         * 65_536 us, tuc khong co canh xuong hop le trong tam do. */
        if (capture->state == ECHO_ARMED) { capture->state = ECHO_OVERRUN; }
    }

    /* Canh len xu ly TRUOC canh xuong de mot lan ngat mang ca hai (xung rat
     * ngan) van duoc tinh la da co canh len. */
    if ((events & ECHO_EVT_RISING) != 0U) { capture->rising_seen = true; }

    if ((events & ECHO_EVT_FALLING) != 0U) {
        /* Neu ca update lan canh xuong den cung luc, nhanh tren da dat OVERRUN
         * va gia tri nay bi bo qua: nghieng ve phia bao timeout, an toan hon
         * bao mot khoang cach sai. */
        /* Chi nhan canh xuong khi da thay canh len ke tu arm: bo dem chi duoc
         * reset ve 0 boi canh len, nen neu khong co thi CCR2 la thoi gian tu luc
         * arm (Echo da cao truoc arm, hoac nhieu), khong phai do rong xung. Bo
         * qua va de deadline bao timeout — khong tao khoang cach gia. */
        if (capture->state == ECHO_ARMED && capture->rising_seen) {
            capture->width_us = ccr2;
            capture->state = ECHO_DONE;
        }
    }
}

status_t echo_capture_poll(echo_capture_t *capture, uint32_t elapsed_ms,
                           uint32_t timeout_ms, uint32_t *width_us)
{
    switch (capture->state) {
    case ECHO_DONE:
        *width_us = capture->width_us;
        capture->state = ECHO_IDLE;
        return STATUS_OK;
    case ECHO_OVERRUN:
        capture->state = ECHO_IDLE;
        return STATUS_TIMEOUT;
    case ECHO_ARMED:
        if (elapsed_ms >= timeout_ms) {
            capture->state = ECHO_IDLE;
            return STATUS_TIMEOUT;
        }
        return STATUS_NOT_READY;
    case ECHO_IDLE:
    default:
        return STATUS_NOT_READY;
    }
}
