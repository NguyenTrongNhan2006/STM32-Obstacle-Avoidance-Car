#ifndef SSD1306_H
#define SSD1306_H
#include "project_types.h"

/* Driver SSD1306 128x64 thuan C, khong HAL, khong RTOS, khong block.
 * Moi I/O di qua ssd1306_io_t (ghi byte co/khong DC, dieu khien chan RES), thoi
 * gian la tham so now_ms -> chay duoc tren may tinh bang I/O gia lap.
 *
 * Khung hinh 1 KiB tinh nam trong ssd1306_t (nguoi goi cap bo nho). Ve chu chi
 * ghi vao khung hinh; ssd1306_step() moi day khung hinh ra man hinh (toi da vai
 * trang moi lan goi) va tu khoi tao lai khi loi.
 *
 * AN TOAN: man hinh chi la HMI. Loi OLED chi tra status/dem loi, khong duoc phep
 * anh huong safety, FSM hay motor.
 * [GIA DINH] module SSD1306 128x64, charge pump noi, dia chi page addressing;
 * chua do tren man hinh that.
 */
#define SSD1306_WIDTH 128U
#define SSD1306_HEIGHT 64U
#define SSD1306_PAGES (SSD1306_HEIGHT / 8U)
#define SSD1306_CELL_W 6U                           /* 5 cot ky tu + 1 cot trong */
#define SSD1306_COLUMNS 21U                         /* so o ky tu moi hang (21*6 = 126 px) */
#define SSD1306_RESET_LOW_MS 10U                    /* [DO] giu RES thap */
#define SSD1306_RESET_HIGH_MS 10U                   /* [DO] cho sau khi nha RES */
#define SSD1306_RETRY_MS 1000U                      /* [DO] cho truoc khi khoi tao lai sau loi */

typedef struct {
    /* is_data = false: byte lenh (DC thap); true: du lieu hien thi (DC cao). */
    status_t (*write)(void *ctx, const uint8_t *data, size_t length, bool is_data);
    void (*reset)(void *ctx, bool level_high);
    void *ctx;
} ssd1306_io_t;

typedef enum {
    SSD1306_STATE_START, SSD1306_STATE_RESET_LOW, SSD1306_STATE_RESET_HIGH,
    SSD1306_STATE_RUN, SSD1306_STATE_FAILED
} ssd1306_state_t;

typedef struct {
    ssd1306_io_t io;
    ssd1306_state_t state;
    uint32_t phase_ms;                              /* moc thoi gian cua pha hien tai */
    uint32_t errors;
    uint8_t next_page;
    uint8_t framebuffer[SSD1306_WIDTH * SSD1306_PAGES];
} ssd1306_t;

/* Xoa khung hinh va dat trang thai START. Khong cham I/O. */
status_t ssd1306_init(ssd1306_t *dev, const ssd1306_io_t *io);

/* Tien may trang thai; khong block. Tra ve:
 *   STATUS_NOT_READY: dang khoi tao / dang cho thu lai (chua co du lieu hien thi nao ra),
 *   STATUS_OK:        san sang; da day toi da `max_pages` trang (0 = khong day, toi da 8),
 *   STATUS_ERROR:     I/O loi trong lan goi nay; thiet bi se khoi tao lai sau SSD1306_RETRY_MS.
 */
status_t ssd1306_step(ssd1306_t *dev, uint32_t now_ms, uint8_t max_pages);

bool ssd1306_ready(const ssd1306_t *dev);
uint32_t ssd1306_error_count(const ssd1306_t *dev);
const uint8_t *ssd1306_framebuffer(const ssd1306_t *dev);

void ssd1306_clear(ssd1306_t *dev);
/* Ve chuoi tai hang `row` (0..7, moi hang 8 pixel) o cot ky tu `col` (0..20).
 * Chi ho tro ASCII 32..95; chu thuong doi thanh chu hoa; ky tu khac thanh '?'.
 * Phan vuot man hinh bi cat, khong bao gio ghi ngoai khung hinh.
 */
void ssd1306_print(ssd1306_t *dev, uint8_t row, uint8_t col, const char *text);
/* Xoa ca hang roi ve chuoi tu cot 0 (khong de lai ky tu cu). */
void ssd1306_line(ssd1306_t *dev, uint8_t row, const char *text);
#endif
