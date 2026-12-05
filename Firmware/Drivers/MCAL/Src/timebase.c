#include "timebase.h"
#include "board_config.h"
#include "echo_capture.h"
#include "stm32f1xx_hal.h"

/* timebase la chu so huu duy nhat cua TIM2 (xem bang owners trong
 * board_config.h). Khong module nao khac duoc cau hinh lai timer nay.
 *
 * CACH DO: PWM Input Mode.
 * TI1 (chan PA0) duoc noi noi bo toi CA HAI kenh capture:
 *   IC1 — canh len, dong thoi la trigger cua slave mode Reset -> bo dem ve 0
 *   IC2 — canh xuong -> CCR2 chua san do rong xung, tinh bang tick 1 us
 * Phan cung do va chot gia tri, nen do tre cua ISR hay jitter cua scheduler
 * KHONG the lam sai phep do. Day la ly do chon PWM Input Mode thay vi EXTI:
 * EXTI chi bao co canh, thoi diem doc bo dem lai phu thuoc luc ISR chay.
 *
 * CANH BAO PHAN CUNG: PA0 KHONG phai chan 5V-tolerant. Echo cua HC-SR04 xuat
 * 5V nen BAT BUOC ha ap ngoai (chia ap 1k/2k hoac level shifter) truoc khi cam.
 */

_Static_assert(RANGE_CAPTURE_CHANNEL == 1U,
               "PWM Input Mode gan TI1 vao ca IC1 va IC2; chan vat ly phai la CH1");

/* Bo dem 16 bit chay o 1 us/tick -> tran sau 65_536 us. Day la gioi han cung
 * cua mot phep do, doc lap voi deadline mem theo ms ben duoi. */
#define CAPTURE_PERIOD_TICKS 0xFFFFU

/* Trang thai mot phep do nam trong echo_capture_t (logic thuan C, test tren host).
 * File nay chi doc/ghi thanh ghi TIM2 va dich co SR thanh bit su kien. */
static TIM_HandleTypeDef capture_timer;
static bool initialized;
static uint32_t armed_ms;
static echo_capture_t echo;

status_t timebase_init(const timebase_config_t *config)
{
    GPIO_InitTypeDef pins = {0};
    TIM_IC_InitTypeDef channel = {0};
    TIM_SlaveConfigTypeDef slave = {0};
    uint32_t timer_hz;
    uint32_t prescaler;

    if (config == NULL || config->capture_tick_hz == 0U) { return STATUS_ERROR; }

    /* TIM2 nam tren APB1. RM0008: khi APB1 prescaler khac 1, clock cap cho
     * timer duoc NHAN DOI so voi PCLK1. Voi SYSCLK 72 MHz -> PCLK1 36 MHz ->
     * clock timer 72 MHz. Tinh tu thanh ghi thay vi hard-code de doi clock
     * tree se lo ra ngay o day chu khong lam sai am tham phep do. */
    timer_hz = HAL_RCC_GetPCLK1Freq();
    if ((RCC->CFGR & RCC_CFGR_PPRE1) != RCC_CFGR_PPRE1_DIV1) { timer_hz *= 2U; }
    if ((timer_hz % config->capture_tick_hz) != 0U) { return STATUS_ERROR; }
    prescaler = timer_hz / config->capture_tick_hz;
    if (prescaler == 0U || prescaler > 0x10000U) { return STATUS_ERROR; }

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_TIM2_CLK_ENABLE();

    /* Trig (PA1) da do gpio_init() cau hinh. Echo (PA0) thuoc TI1 cua TIM2 nen
     * timebase cau hinh o day — mot chan, mot chu so huu. */
    pins.Pin = RANGE_ECHO_PIN;
    pins.Mode = GPIO_MODE_INPUT;
    pins.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(RANGE_ECHO_PORT, &pins);

    capture_timer.Instance = RANGE_CAPTURE_TIMER;
    capture_timer.Init.Prescaler = prescaler - 1U;
    capture_timer.Init.CounterMode = TIM_COUNTERMODE_UP;
    capture_timer.Init.Period = CAPTURE_PERIOD_TICKS;
    capture_timer.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    capture_timer.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_IC_Init(&capture_timer) != HAL_OK) { return STATUS_ERROR; }

    channel.ICPolarity = TIM_INPUTCHANNELPOLARITY_RISING;
    channel.ICSelection = TIM_ICSELECTION_DIRECTTI;     /* IC1 <- TI1 */
    channel.ICPrescaler = TIM_ICPSC_DIV1;
    channel.ICFilter = 0U;
    if (HAL_TIM_IC_ConfigChannel(&capture_timer, &channel, TIM_CHANNEL_1) != HAL_OK) {
        return STATUS_ERROR;
    }

    channel.ICPolarity = TIM_INPUTCHANNELPOLARITY_FALLING;
    channel.ICSelection = TIM_ICSELECTION_INDIRECTTI;   /* IC2 <- cung TI1 */
    if (HAL_TIM_IC_ConfigChannel(&capture_timer, &channel, TIM_CHANNEL_2) != HAL_OK) {
        return STATUS_ERROR;
    }

    /* Canh len cua Echo reset bo dem ve 0, nen CCR2 doc duoc chinh la do rong
     * xung chu khong phai mot moc thoi gian tuyet doi can tru di. */
    slave.SlaveMode = TIM_SLAVEMODE_RESET;
    slave.InputTrigger = TIM_TS_TI1FP1;
    slave.TriggerPolarity = TIM_TRIGGERPOLARITY_RISING;
    slave.TriggerPrescaler = TIM_TRIGGERPRESCALER_DIV1;
    slave.TriggerFilter = 0U;
    if (HAL_TIM_SlaveConfigSynchro(&capture_timer, &slave) != HAL_OK) { return STATUS_ERROR; }

    /* URS = 1: CHI tran bo dem moi sinh ngat update.
     * BAT BUOC phai co. Slave mode Reset cung sinh update event moi lan no reset
     * bo dem — tuc moi canh len cua Echo. Khong dat URS thi ISR se hieu nham
     * moi canh len thanh mot lan tran bo dem va bao OVERRUN cho phep do dang
     * chay. Loi nay khong lam treo may, no chi lam moi phep do deu that bai. */
    RANGE_CAPTURE_TIMER->CR1 |= TIM_CR1_URS;

    if (HAL_TIM_IC_Start(&capture_timer, TIM_CHANNEL_1) != HAL_OK) { return STATUS_ERROR; }
    if (HAL_TIM_IC_Start_IT(&capture_timer, TIM_CHANNEL_2) != HAL_OK) { return STATUS_ERROR; }
    __HAL_TIM_ENABLE_IT(&capture_timer, TIM_IT_UPDATE);

    /* IRQ_PRIO_ECHO = 5 >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY.
     * ISR duoi day khong goi API FreeRTOS nao, nhung van giu trong dai hop le
     * de sau nay them notify FromISR khong phai chinh lai bang priority. */
    HAL_NVIC_SetPriority(TIM2_IRQn, IRQ_PRIO_ECHO, 0U);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);

    echo = (echo_capture_t){ .state = ECHO_IDLE };
    initialized = true;
    return STATUS_OK;
}

uint32_t timebase_now_ms(void) { return HAL_GetTick(); }

status_t timebase_capture_arm(void)
{
    if (!initialized) { return STATUS_NOT_READY; }

    /* Tat rieng hai nguon ngat cua TIM2 thay vi __disable_irq(): chi chan dung
     * ISR co the ghi vao echo.state, khong lam tre bat ky ngat nao khac. */
    __HAL_TIM_DISABLE_IT(&capture_timer, TIM_IT_CC2 | TIM_IT_UPDATE);

    echo_capture_arm(&echo);
    armed_ms = HAL_GetTick();

    __HAL_TIM_CLEAR_FLAG(&capture_timer,
                         TIM_FLAG_CC1 | TIM_FLAG_CC2 | TIM_FLAG_CC2OF | TIM_FLAG_UPDATE);
    __HAL_TIM_SET_COUNTER(&capture_timer, 0U);   /* ghi CNT khong sinh update event */

    __HAL_TIM_ENABLE_IT(&capture_timer, TIM_IT_CC2 | TIM_IT_UPDATE);
    return STATUS_OK;
}

/* Khong block. Moi lan goi chi bao cao trang thai hien tai:
 *   STATUS_OK        — *pulse_us chua do rong xung do duoc
 *   STATUS_TIMEOUT   — het han hoac bo dem tran ma khong co canh xuong
 *   STATUS_NOT_READY — dang do, chua co ket qua (hoac chua arm)
 * Nguoi goi phai truyen cung mot timeout_us qua cac lan goi cua mot phep do.
 */
status_t timebase_capture_us(uint32_t *pulse_us, uint32_t timeout_us)
{
    uint32_t timeout_ms;

    if (pulse_us == NULL || timeout_us == 0U) { return STATUS_ERROR; }
    *pulse_us = 0U;
    if (!initialized) { return STATUS_NOT_READY; }

    /* Deadline mem, do phan giai 1 ms cua HAL tick — lam tron len de khong bao
     * timeout som hon yeu cau. Hai lop timeout doc lap: mat canh xuong thi lop
     * cung (tran bo dem, ISR phat hien) bat, treo ca ISR thi lop mem van bat. */
    timeout_ms = (timeout_us + 999U) / 1000U;
    return echo_capture_poll(&echo, (uint32_t)(HAL_GetTick() - armed_ms), timeout_ms, pulse_us);
}

void timebase_irq_capture(void)
{
    TIM_TypeDef *const timer = RANGE_CAPTURE_TIMER;
    const uint32_t flags = timer->SR;

    /* Doc thanh ghi truc tiep thay vi goi HAL_TIM_IRQHandler: ISR nay chi chot
     * mot gia tri va dat mot co. Khong thuat toan, khong cho bus, khong log,
     * khong goi API RTOS. Bit trong TIM_SR la rc_w0 nen ghi ~FLAG chi xoa dung
     * co do va giu nguyen cac co khac.
     */
    uint32_t events = 0U;
    uint32_t ccr2 = 0U;

    if ((flags & TIM_SR_UIF) != 0U) {
        timer->SR = ~TIM_SR_UIF;
        events |= ECHO_EVT_UPDATE;
    }
    /* CC1IF khong bat ngat nhung van duoc phan cung dat khi co canh len; timebase_
     * capture_arm() xoa no, nen neu dang set o day thi canh len xay ra SAU arm. */
    if ((flags & TIM_SR_CC1IF) != 0U) { events |= ECHO_EVT_RISING; }
    if ((flags & TIM_SR_CC2IF) != 0U) {
        ccr2 = timer->CCR2;   /* doc CCR2 tu xoa CC2IF */
        events |= ECHO_EVT_FALLING;
    }
    echo_capture_on_irq(&echo, events, ccr2);

    if ((flags & TIM_SR_CC2OF) != 0U) {
        timer->SR = ~TIM_SR_CC2OF;
    }
}
