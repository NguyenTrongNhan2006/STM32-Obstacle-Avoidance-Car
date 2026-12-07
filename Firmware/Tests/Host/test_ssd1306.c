/* Host test cho driver SSD1306 thuan C (khung hinh + may trang thai khoi tao/flush).
 * Khong HAL, khong RTOS: moi I/O di qua ssd1306_io_t gia lap. Thoi gian la tham so.
 * Day lenh khoi tao trong test la ban sao doc lap (SSD1306 128x64, charge pump noi,
 * page addressing) — [GIA DINH] module chuan; chua do tren man hinh that.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "ssd1306.h"

#define MAX_LOG 64
typedef struct {
    bool is_data;
    size_t len;
    uint8_t bytes[SSD1306_WIDTH];
} write_rec_t;

static struct {
    write_rec_t writes[MAX_LOG];
    int n_writes;
    int resets[MAX_LOG];   /* 0 = keo thap, 1 = keo cao */
    int n_resets;
    int fail_after;        /* -1: khong loi; k: write thu k (tinh tu 0) tra loi */
    int write_calls;
} io_log;

static status_t fake_write(void *ctx, const uint8_t *data, size_t len, bool is_data)
{
    (void)ctx;
    const int idx = io_log.write_calls++;
    if (io_log.fail_after >= 0 && idx >= io_log.fail_after) { return STATUS_ERROR; }
    assert(io_log.n_writes < MAX_LOG && len <= SSD1306_WIDTH);
    io_log.writes[io_log.n_writes].is_data = is_data;
    io_log.writes[io_log.n_writes].len = len;
    memcpy(io_log.writes[io_log.n_writes].bytes, data, len);
    io_log.n_writes++;
    return STATUS_OK;
}
static void fake_reset(void *ctx, bool high)
{
    (void)ctx;
    assert(io_log.n_resets < MAX_LOG);
    io_log.resets[io_log.n_resets++] = high ? 1 : 0;
}

static const ssd1306_io_t IO = { .write = fake_write, .reset = fake_reset, .ctx = NULL };
static ssd1306_t dev;

static const uint8_t EXPECT_INIT[] = {
    0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40, 0x8D, 0x14, 0x20, 0x02,
    0xA1, 0xC8, 0xDA, 0x12, 0x81, 0xCF, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0xAF
};

static void fresh(void)
{
    memset(&io_log, 0, sizeof io_log);
    io_log.fail_after = -1;
    assert(ssd1306_init(&dev, &IO) == STATUS_OK);
}

/* Dua thiet bi toi trang thai san sang tai t=0..; tra ve thoi diem hien tai. */
static uint32_t bring_up(uint32_t t0)
{
    assert(ssd1306_step(&dev, t0, 0U) == STATUS_NOT_READY);
    assert(ssd1306_step(&dev, t0 + SSD1306_RESET_LOW_MS, 0U) == STATUS_NOT_READY);
    assert(ssd1306_step(&dev, t0 + SSD1306_RESET_LOW_MS + SSD1306_RESET_HIGH_MS, 0U) == STATUS_OK);
    assert(ssd1306_ready(&dev));
    io_log.n_writes = 0; io_log.write_calls = 0;
    return t0 + SSD1306_RESET_LOW_MS + SSD1306_RESET_HIGH_MS;
}

static void test_init_validates_arguments(void)
{
    ssd1306_io_t bad = IO;
    assert(ssd1306_init(NULL, &IO) == STATUS_ERROR);
    assert(ssd1306_init(&dev, NULL) == STATUS_ERROR);
    bad.write = NULL;  assert(ssd1306_init(&dev, &bad) == STATUS_ERROR);
    bad = IO; bad.reset = NULL; assert(ssd1306_init(&dev, &bad) == STATUS_ERROR);
    fresh();
    assert(!ssd1306_ready(&dev));
    assert(ssd1306_step(NULL, 0U, 1U) == STATUS_ERROR);
}

static void test_init_sequence_and_timing(void)
{
    fresh();
    /* Lan goi dau: keo RES thap, chua ghi gi. */
    assert(ssd1306_step(&dev, 1000U, 0U) == STATUS_NOT_READY);
    assert(io_log.n_resets == 1 && io_log.resets[0] == 0 && io_log.n_writes == 0);
    /* Chua du thoi gian RES thap -> van thap, khong ghi. */
    assert(ssd1306_step(&dev, 1000U + SSD1306_RESET_LOW_MS - 1U, 0U) == STATUS_NOT_READY);
    assert(io_log.n_resets == 1);
    /* Du thoi gian -> nha RES len cao, van chua ghi lenh. */
    assert(ssd1306_step(&dev, 1000U + SSD1306_RESET_LOW_MS, 0U) == STATUS_NOT_READY);
    assert(io_log.n_resets == 2 && io_log.resets[1] == 1 && io_log.n_writes == 0);
    /* Chua du thoi gian sau RES cao -> chua ghi. */
    assert(ssd1306_step(&dev, 1000U + SSD1306_RESET_LOW_MS + SSD1306_RESET_HIGH_MS - 1U, 0U)
           == STATUS_NOT_READY);
    assert(io_log.n_writes == 0 && !ssd1306_ready(&dev));
    /* Du thoi gian -> day lenh khoi tao ra dung thu tu, DC = lenh, AF (display on) cuoi. */
    assert(ssd1306_step(&dev, 1000U + SSD1306_RESET_LOW_MS + SSD1306_RESET_HIGH_MS, 0U) == STATUS_OK);
    size_t total = 0U;
    uint8_t seen[64];
    for (int i = 0; i < io_log.n_writes; i++) {
        assert(!io_log.writes[i].is_data);
        assert(total + io_log.writes[i].len <= sizeof seen);
        memcpy(seen + total, io_log.writes[i].bytes, io_log.writes[i].len);
        total += io_log.writes[i].len;
    }
    assert(total == sizeof EXPECT_INIT && memcmp(seen, EXPECT_INIT, total) == 0);
    assert(seen[total - 1U] == 0xAF);
    assert(ssd1306_ready(&dev));
}

static void test_no_pixel_data_before_ready(void)
{
    fresh();
    (void)ssd1306_step(&dev, 0U, 8U);
    (void)ssd1306_step(&dev, 5U, 8U);
    for (int i = 0; i < io_log.n_writes; i++) { assert(!io_log.writes[i].is_data); }
    assert(!ssd1306_ready(&dev));
}

static void test_page_flush_pages_and_wrap(void)
{
    fresh();
    uint32_t t = bring_up(0U);
    ssd1306_print(&dev, 3U, 0U, "A");              /* ghi vao trang 3 */
    for (uint8_t p = 0U; p < 10U; p++) {
        io_log.n_writes = 0;
        t += 100U;
        assert(ssd1306_step(&dev, t, 1U) == STATUS_OK);
        const uint8_t page = (uint8_t)(p % 8U);
        assert(io_log.n_writes == 2);
        assert(!io_log.writes[0].is_data && io_log.writes[0].len == 3U);
        assert(io_log.writes[0].bytes[0] == (uint8_t)(0xB0U | page));
        assert(io_log.writes[0].bytes[1] == 0x00U && io_log.writes[0].bytes[2] == 0x10U);
        assert(io_log.writes[1].is_data && io_log.writes[1].len == SSD1306_WIDTH);
        if (page == 3U) { assert(io_log.writes[1].bytes[0] == 0x7E && io_log.writes[1].bytes[1] == 0x11); }
        else { assert(io_log.writes[1].bytes[0] == 0x00); }
    }
}

static void test_multi_page_step_and_clamp(void)
{
    fresh();
    uint32_t t = bring_up(0U);
    io_log.n_writes = 0;
    assert(ssd1306_step(&dev, t + 1U, 4U) == STATUS_OK);
    assert(io_log.n_writes == 8);                     /* 4 trang x (cmd + data) */
    io_log.n_writes = 0;
    assert(ssd1306_step(&dev, t + 2U, 200U) == STATUS_OK);   /* bi chan o 8 trang/khung */
    assert(io_log.n_writes == 16);
    io_log.n_writes = 0;
    assert(ssd1306_step(&dev, t + 3U, 0U) == STATUS_OK);     /* 0 trang = khong ghi */
    assert(io_log.n_writes == 0);
}

static void test_glyphs_and_clipping(void)
{
    fresh();
    ssd1306_print(&dev, 1U, 2U, "A");
    const uint8_t *row = ssd1306_framebuffer(&dev) + SSD1306_WIDTH * 1U;
    static const uint8_t A[5] = { 0x7E, 0x11, 0x11, 0x11, 0x7E };
    assert(memcmp(row + 12, A, 5) == 0 && row[17] == 0x00);
    /* chu thuong -> chu hoa */
    ssd1306_print(&dev, 2U, 0U, "a");
    assert(memcmp(ssd1306_framebuffer(&dev) + SSD1306_WIDTH * 2U, A, 5) == 0);
    /* ky tu ngoai bang -> '?' */
    ssd1306_print(&dev, 0U, 0U, "~");
    static const uint8_t Q[5] = { 0x02, 0x01, 0x51, 0x09, 0x06 };
    assert(memcmp(ssd1306_framebuffer(&dev), Q, 5) == 0);
    /* '0' va khoang trang */
    ssd1306_print(&dev, 4U, 0U, "0 ");
    static const uint8_t ZERO[5] = { 0x3E, 0x51, 0x49, 0x45, 0x3E };
    assert(memcmp(ssd1306_framebuffer(&dev) + SSD1306_WIDTH * 4U, ZERO, 5) == 0);
    assert(ssd1306_framebuffer(&dev)[SSD1306_WIDTH * 4U + 6U] == 0x00);
    /* ngoai bien: khong ghi, khong tran (ASan bat neu tran) */
    memset(&dev, 0, sizeof dev);
    fresh();
    ssd1306_print(&dev, 8U, 0U, "X");
    ssd1306_print(&dev, 0U, SSD1306_COLUMNS, "X");
    ssd1306_print(&dev, 7U, 0U, "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789ABCDEFGHIJ");
    const uint8_t *fb = ssd1306_framebuffer(&dev);
    for (size_t i = 0; i < SSD1306_WIDTH * 7U; i++) { assert(fb[i] == 0x00); }
    ssd1306_print(&dev, 0U, 0U, NULL);
}

static void test_line_clears_rest_of_row(void)
{
    fresh();
    ssd1306_line(&dev, 5U, "STATE: TURN RIGHT");
    ssd1306_line(&dev, 5U, "IDLE");
    const uint8_t *row = ssd1306_framebuffer(&dev) + SSD1306_WIDTH * 5U;
    for (size_t x = 4U * SSD1306_CELL_W; x < SSD1306_WIDTH; x++) { assert(row[x] == 0x00); }
    assert(row[2] == 0x7F);                            /* cot giua cua "I" con do */
}

static void test_write_failure_enters_retry_and_recovers(void)
{
    fresh();
    uint32_t t = bring_up(0U);
    io_log.write_calls = 0;
    io_log.fail_after = 1;                             /* lenh trang ok, du lieu trang loi */
    t += 100U;
    assert(ssd1306_step(&dev, t, 2U) == STATUS_ERROR);
    assert(!ssd1306_ready(&dev) && ssd1306_error_count(&dev) == 1U);
    io_log.fail_after = -1; io_log.write_calls = 0; io_log.n_writes = 0; io_log.n_resets = 0;
    /* Truoc thoi han thu lai: khong cham I/O. */
    assert(ssd1306_step(&dev, t + SSD1306_RETRY_MS - 1U, 8U) == STATUS_NOT_READY);
    assert(io_log.write_calls == 0 && io_log.n_resets == 0);
    /* Den han: khoi tao lai tu RES thap. */
    t += SSD1306_RETRY_MS;
    assert(ssd1306_step(&dev, t, 0U) == STATUS_NOT_READY);
    assert(io_log.n_resets == 1 && io_log.resets[0] == 0);
    t += SSD1306_RESET_LOW_MS;
    (void)ssd1306_step(&dev, t, 0U);
    t += SSD1306_RESET_HIGH_MS;
    assert(ssd1306_step(&dev, t, 0U) == STATUS_OK && ssd1306_ready(&dev));
}

static void test_init_command_failure_retries(void)
{
    fresh();
    io_log.fail_after = 0;                             /* moi write deu loi */
    assert(ssd1306_step(&dev, 0U, 0U) == STATUS_NOT_READY);
    (void)ssd1306_step(&dev, SSD1306_RESET_LOW_MS, 0U);
    const uint32_t t = SSD1306_RESET_LOW_MS + SSD1306_RESET_HIGH_MS;
    assert(ssd1306_step(&dev, t, 0U) == STATUS_ERROR);
    assert(!ssd1306_ready(&dev) && ssd1306_error_count(&dev) == 1U);
}

static void test_uint32_time_wraparound(void)
{
    fresh();
    const uint32_t t0 = UINT32_MAX - 5U;
    assert(ssd1306_step(&dev, t0, 0U) == STATUS_NOT_READY);
    /* Moi troi 5 ms: now = UINT32_MAX chua wrap nhung t0 + span da wrap -> chua duoc coi la du han. */
    assert(ssd1306_step(&dev, UINT32_MAX, 0U) == STATUS_NOT_READY && io_log.n_resets == 1);
    assert(ssd1306_step(&dev, t0 + SSD1306_RESET_LOW_MS, 0U) == STATUS_NOT_READY);     /* wrap sang so nho */
    assert(io_log.n_resets == 2 && io_log.resets[1] == 1);
    assert(ssd1306_step(&dev, t0 + SSD1306_RESET_LOW_MS + SSD1306_RESET_HIGH_MS, 0U) == STATUS_OK);
}

int main(void)
{
    test_init_validates_arguments();
    test_init_sequence_and_timing();
    test_no_pixel_data_before_ready();
    test_page_flush_pages_and_wrap();
    test_multi_page_step_and_clamp();
    test_glyphs_and_clipping();
    test_line_clears_rest_of_row();
    test_write_failure_enters_retry_and_recovers();
    test_init_command_failure_retries();
    test_uint32_time_wraparound();
    puts("Host test passed: SSD1306 framebuffer + init/flush state machine.");
    return 0;
}
