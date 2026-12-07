/* Host test cho man hinh trang thai OLED (ham thuan: view -> framebuffer).
 * So sanh tung hang voi chuoi ky vong ve bang chinh ssd1306_line() tren
 * mot thiet bi doi chung, nen test khong phu thuoc bang font.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "safety_monitor.h"
#include "ssd1306.h"
#include "status_screen.h"

static status_t nop_write(void *ctx, const uint8_t *d, size_t n, bool is_data)
{ (void)ctx; (void)d; (void)n; (void)is_data; return STATUS_OK; }
static void nop_reset(void *ctx, bool high) { (void)ctx; (void)high; }
static const ssd1306_io_t IO = { .write = nop_write, .reset = nop_reset, .ctx = NULL };

static ssd1306_t scr, ref;

static status_view_t base_view(void)
{
    status_view_t v;
    memset(&v, 0, sizeof v);
    v.state = CAR_FORWARD;
    v.range_status = SAMPLE_OK; v.range_mm = 235U;
    v.imu_status = SAMPLE_OK; v.imu_valid = true; v.gyro_z_dps = 12;
    return v;
}

static void render(const status_view_t *v)
{
    assert(ssd1306_init(&scr, &IO) == STATUS_OK);
    status_screen_render(&scr, v);
}

static void expect_row(uint8_t row, const char *text)
{
    assert(ssd1306_init(&ref, &IO) == STATUS_OK);
    ssd1306_line(&ref, row, text);
    const uint8_t *a = ssd1306_framebuffer(&scr) + (size_t)row * SSD1306_WIDTH;
    const uint8_t *b = ssd1306_framebuffer(&ref) + (size_t)row * SSD1306_WIDTH;
    if (memcmp(a, b, SSD1306_WIDTH) != 0) { printf("row %u != \"%s\"\n", row, text); }
    assert(memcmp(a, b, SSD1306_WIDTH) == 0);
}

static void test_normal_running(void)
{
    status_view_t v = base_view();
    render(&v);
    expect_row(0U, "STATE: FORWARD");
    expect_row(1U, "RANGE: 235 MM");
    expect_row(2U, "IMU: OK");
    expect_row(3U, "GZ: +12 DPS");
    expect_row(4U, "SAFETY OK");
}

static void test_all_state_names(void)
{
    static const struct { car_state_t s; const char *name; } T[] = {
        { CAR_IDLE, "STATE: IDLE" }, { CAR_FORWARD, "STATE: FORWARD" }, { CAR_STOP, "STATE: STOP" },
        { CAR_TURN_LEFT, "STATE: TURN LEFT" }, { CAR_TURN_RIGHT, "STATE: TURN RIGHT" },
        { CAR_CHECK, "STATE: CHECK" }, { CAR_FAULT, "STATE: FAULT" },
    };
    for (size_t i = 0; i < sizeof T / sizeof T[0]; i++) {
        status_view_t v = base_view();
        v.state = T[i].s;
        render(&v);
        expect_row(0U, T[i].name);
    }
    status_view_t v = base_view();
    v.state = (car_state_t)99;                          /* gia tri la khong duoc lam hong man hinh */
    render(&v);
    expect_row(0U, "STATE: ?");
}

static void test_range_not_ok_never_shows_a_number(void)
{
    static const struct { sample_status_t st; const char *text; } T[] = {
        { SAMPLE_STALE, "RANGE: --- STALE" }, { SAMPLE_TIMEOUT, "RANGE: --- TIMEOUT" },
        { SAMPLE_ERROR, "RANGE: --- ERROR" }, { SAMPLE_NOT_READY, "RANGE: --- WAIT" },
    };
    for (size_t i = 0; i < sizeof T / sizeof T[0]; i++) {
        status_view_t v = base_view();
        v.range_status = T[i].st; v.range_mm = 1234U;   /* so cu phai bi bo qua */
        render(&v);
        expect_row(1U, T[i].text);
    }
}

static void test_number_formatting_edges(void)
{
    status_view_t v = base_view();
    v.range_mm = 0U;          render(&v); expect_row(1U, "RANGE: 0 MM");
    v.range_mm = 4000U;       render(&v); expect_row(1U, "RANGE: 4000 MM");
    v.range_mm = UINT32_MAX;  render(&v); expect_row(1U, "RANGE: 4294967295 MM");
    v.gyro_z_dps = 0;         render(&v); expect_row(3U, "GZ: +0 DPS");
    v.gyro_z_dps = -7;        render(&v); expect_row(3U, "GZ: -7 DPS");
    v.gyro_z_dps = INT16_MIN; render(&v); expect_row(3U, "GZ: -32768 DPS");
    v.gyro_z_dps = INT16_MAX; render(&v); expect_row(3U, "GZ: +32767 DPS");
}

static void test_imu_row(void)
{
    status_view_t v = base_view();
    v.imu_status = SAMPLE_NOT_READY; v.imu_valid = false;
    render(&v);
    expect_row(2U, "IMU: WAIT");
    expect_row(3U, "GZ: ---");                          /* khong in so khi mau khong hop le */
    v.imu_status = SAMPLE_TIMEOUT;   render(&v); expect_row(2U, "IMU: TIMEOUT");
    v.imu_status = SAMPLE_ERROR;     render(&v); expect_row(2U, "IMU: ERROR");
    v.imu_status = SAMPLE_STALE;     render(&v); expect_row(2U, "IMU: STALE");
    v.imu_status = SAMPLE_OK; v.imu_valid = true; v.tilt = true;
    render(&v);
    expect_row(2U, "IMU: OK TILT");
}

static void test_safety_row(void)
{
    status_view_t v = base_view();
    v.safety_bits = SAFETY_BIT_STOP;                                   render(&v); expect_row(4U, "STOP");
    v.safety_bits = SAFETY_BIT_SENSOR_FAULT;                           render(&v); expect_row(4U, "SENS");
    v.safety_bits = SAFETY_BIT_TILT_FAULT;                             render(&v); expect_row(4U, "TILT");
    v.safety_bits = SAFETY_BIT_TASK_FAULT;                             render(&v); expect_row(4U, "TASK");
    v.safety_bits = SAFETY_INHIBIT_MASK;                               render(&v); expect_row(4U, "STOP SENS TILT TASK");
    v.safety_bits = SAFETY_BIT_STOP | SAFETY_BIT_TILT_FAULT;           render(&v); expect_row(4U, "STOP TILT");
    v.safety_bits = 0xFFFFFFF0U;                                       render(&v); expect_row(4U, "SAFETY OK");   /* bit khac khong phai inhibit */
}

static void test_render_overwrites_previous_content(void)
{
    status_view_t v = base_view();
    v.state = CAR_TURN_RIGHT; v.range_mm = 4294967295U;
    render(&v);
    v.state = CAR_IDLE; v.range_mm = 5U;
    status_screen_render(&scr, &v);                    /* ve de len, khong ve tren thiet bi moi */
    expect_row(0U, "STATE: IDLE");
    expect_row(1U, "RANGE: 5 MM");
    /* cac hang ngoai man hinh (5..7) phai trong */
    const uint8_t *fb = ssd1306_framebuffer(&scr);
    for (size_t i = 5U * SSD1306_WIDTH; i < 8U * SSD1306_WIDTH; i++) { assert(fb[i] == 0U); }
}

static void test_null_arguments(void)
{
    status_view_t v = base_view();
    assert(ssd1306_init(&scr, &IO) == STATUS_OK);
    status_screen_render(NULL, &v);
    status_screen_render(&scr, NULL);
}

int main(void)
{
    test_normal_running();
    test_all_state_names();
    test_range_not_ok_never_shows_a_number();
    test_number_formatting_edges();
    test_imu_row();
    test_safety_row();
    test_render_overwrites_previous_content();
    test_null_arguments();
    puts("Host test passed: OLED status screen.");
    return 0;
}
