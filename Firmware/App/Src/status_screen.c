#include "status_screen.h"
#include "safety_monitor.h"
#include <string.h>

#define LINE_CAP (SSD1306_COLUMNS + 1U)               /* + ky tu ket thuc */

/* Bo dem hang co gioi han cung: moi ham them vao khong bao gio ghi qua LINE_CAP. */
typedef struct { char text[LINE_CAP]; size_t length; } line_t;

static void put_str(line_t *line, const char *s)
{
    while (*s != '\0' && line->length < SSD1306_COLUMNS) { line->text[line->length++] = *s++; }
    line->text[line->length] = '\0';
}

static void put_u32(line_t *line, uint32_t value)
{
    char digits[10];
    size_t count = 0U;

    do { digits[count++] = (char)('0' + (value % 10U)); value /= 10U; } while (value != 0U);
    while (count != 0U && line->length < SSD1306_COLUMNS) { line->text[line->length++] = digits[--count]; }
    line->text[line->length] = '\0';
}

static void put_i32_signed(line_t *line, int32_t value)
{
    /* Gia tri tuyet doi tinh bang uint32 de INT32_MIN khong tran. */
    const uint32_t magnitude = (value < 0) ? (0U - (uint32_t)value) : (uint32_t)value;
    put_str(line, (value < 0) ? "-" : "+");
    put_u32(line, magnitude);
}

static const char *state_name(car_state_t state)
{
    switch (state) {
    case CAR_IDLE: return "IDLE";
    case CAR_FORWARD: return "FORWARD";
    case CAR_STOP: return "STOP";
    case CAR_TURN_LEFT: return "TURN LEFT";
    case CAR_TURN_RIGHT: return "TURN RIGHT";
    case CAR_CHECK: return "CHECK";
    case CAR_FAULT: return "FAULT";
    default: return "?";
    }
}

static const char *status_name(sample_status_t status)
{
    switch (status) {
    case SAMPLE_OK: return "OK";
    case SAMPLE_STALE: return "STALE";
    case SAMPLE_TIMEOUT: return "TIMEOUT";
    case SAMPLE_ERROR: return "ERROR";
    case SAMPLE_NOT_READY: return "WAIT";
    default: return "?";
    }
}

static void show(ssd1306_t *screen, uint8_t row, const line_t *line)
{
    ssd1306_line(screen, row, line->text);
}

void status_screen_render(ssd1306_t *screen, const status_view_t *view)
{
    line_t line;

    if (screen == NULL || view == NULL) { return; }

    line.length = 0U; line.text[0] = '\0';
    put_str(&line, "STATE: "); put_str(&line, state_name(view->state));
    show(screen, 0U, &line);

    line.length = 0U; line.text[0] = '\0';
    put_str(&line, "RANGE: ");
    if (view->range_status == SAMPLE_OK) {
        put_u32(&line, view->range_mm); put_str(&line, " MM");
    } else {
        put_str(&line, "--- "); put_str(&line, status_name(view->range_status));
    }
    show(screen, 1U, &line);

    line.length = 0U; line.text[0] = '\0';
    put_str(&line, "IMU: "); put_str(&line, status_name(view->imu_status));
    if (view->tilt) { put_str(&line, " TILT"); }
    show(screen, 2U, &line);

    line.length = 0U; line.text[0] = '\0';
    put_str(&line, "GZ: ");
    if (view->imu_valid) {
        put_i32_signed(&line, (int32_t)view->gyro_z_dps); put_str(&line, " DPS");
    } else {
        put_str(&line, "---");
    }
    show(screen, 3U, &line);

    line.length = 0U; line.text[0] = '\0';
    if ((view->safety_bits & SAFETY_INHIBIT_MASK) == 0U) {
        put_str(&line, "SAFETY OK");
    } else {
        bool first = true;
        static const struct { uint32_t bit; const char *name; } FLAGS[] = {
            { (uint32_t)SAFETY_BIT_STOP, "STOP" }, { (uint32_t)SAFETY_BIT_SENSOR_FAULT, "SENS" },
            { (uint32_t)SAFETY_BIT_TILT_FAULT, "TILT" }, { (uint32_t)SAFETY_BIT_TASK_FAULT, "TASK" },
        };
        for (size_t i = 0U; i < sizeof FLAGS / sizeof FLAGS[0]; ++i) {
            if ((view->safety_bits & FLAGS[i].bit) != 0U) {
                if (!first) { put_str(&line, " "); }
                put_str(&line, FLAGS[i].name);
                first = false;
            }
        }
    }
    show(screen, 4U, &line);
}
