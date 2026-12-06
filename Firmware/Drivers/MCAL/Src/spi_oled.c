#include "spi_oled.h"
#include "board_config.h"

static SPI_HandleTypeDef spi;
static uint32_t write_timeout_ms;
static bool initialized;

status_t spi_oled_init(const spi_oled_config_t *config)
{
    GPIO_InitTypeDef pins = {0};

    initialized = false;
    if (config == NULL || config->timeout_ms == 0U) { return STATUS_ERROR; }
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_SPI2_CLK_ENABLE();

    /* DC va RES la GPIO thuan: RES cao (khong reset), DC thap (lenh) truoc khi cau hinh chan. */
    HAL_GPIO_WritePin(OLED_RES_PORT, OLED_RES_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(OLED_DC_PORT, OLED_DC_PIN, GPIO_PIN_RESET);
    pins.Pin = OLED_DC_PIN | OLED_RES_PIN;
    pins.Mode = GPIO_MODE_OUTPUT_PP;
    pins.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(OLED_DC_PORT, &pins);

    pins.Pin = OLED_SCK_PIN | OLED_MOSI_PIN;
    pins.Mode = GPIO_MODE_AF_PP;
    pins.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(OLED_SPI_PORT, &pins);

    spi.Instance = OLED_SPI;
    spi.Init.Mode = SPI_MODE_MASTER;
    spi.Init.Direction = SPI_DIRECTION_2LINES;
    spi.Init.DataSize = SPI_DATASIZE_8BIT;
    spi.Init.CLKPolarity = SPI_POLARITY_LOW;
    spi.Init.CLKPhase = SPI_PHASE_1EDGE;
    spi.Init.NSS = SPI_NSS_SOFT;                      /* PB12 (NSS) la chan buzzer, khong duoc cham */
    spi.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;   /* APB1 36 MHz / 8 = 4.5 MHz [DO] */
    spi.Init.FirstBit = SPI_FIRSTBIT_MSB;
    spi.Init.TIMode = SPI_TIMODE_DISABLE;
    spi.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    spi.Init.CRCPolynomial = 10U;
    if (HAL_SPI_Init(&spi) != HAL_OK) { return STATUS_ERROR; }
    write_timeout_ms = config->timeout_ms;
    initialized = true;
    return STATUS_OK;
}

status_t spi_oled_write(const uint8_t *data, size_t length, bool is_data)
{
    HAL_StatusTypeDef result;

    if (data == NULL || length == 0U || length > UINT16_MAX) { return STATUS_ERROR; }
    if (!initialized) { return STATUS_NOT_READY; }
    HAL_GPIO_WritePin(OLED_DC_PORT, OLED_DC_PIN, is_data ? GPIO_PIN_SET : GPIO_PIN_RESET);
    result = HAL_SPI_Transmit(&spi, (uint8_t *)(uintptr_t)data, (uint16_t)length, write_timeout_ms);
    return result == HAL_OK ? STATUS_OK : (result == HAL_TIMEOUT ? STATUS_TIMEOUT : STATUS_ERROR);
}

void spi_oled_reset(bool level_high)
{
    HAL_GPIO_WritePin(OLED_RES_PORT, OLED_RES_PIN, level_high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
