#ifndef SPI_OLED_H
#define SPI_OLED_H
#include "project_types.h"
typedef struct { uint32_t timeout_ms; } spi_oled_config_t;
/* Chu so huu duy nhat cua SPI2 va cac chan OLED (SCK PB13, MOSI PB15, DC PB14, RES PB9).
 * Chi cau hinh ngoai vi; khong co giao dich nao nen khong can man hinh duoc noi.
 */
status_t spi_oled_init(const spi_oled_config_t *config);
/* Ghi `length` byte; is_data = false -> DC thap (lenh), true -> DC cao (du lieu hien thi).
 * Polling co timeout; tra STATUS_NOT_READY neu chua init.
 */
status_t spi_oled_write(const uint8_t *data, size_t length, bool is_data);
/* Dieu khien chan RES cua man hinh (false = keo thap). */
void spi_oled_reset(bool level_high);
#endif
