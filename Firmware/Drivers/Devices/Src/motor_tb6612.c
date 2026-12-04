#include "motor_tb6612.h"
#include "motor_shaper.h"
#include "app_config.h"
#include "board_config.h"
#include "gpio.h"
#include "pwm.h"
#include "timebase.h"

/* ============================================================================
 * BANG CHAN LY TB6612FNG — mot kenh (A hoac B)
 * ----------------------------------------------------------------------------
 *  STBY  IN1  IN2  PWM     Che do
 *  ----  ---  ---  ---     ------------------------------------------------
 *   L     x    x    x      Standby: ca hai dau ra HIGH-Z, motor tu quay theo
 *                          quan tinh. Day la trang thai sau reset va la duong
 *                          cat khan cap.
 *   H     H    H    x      Short brake: noi tat hai dau motor -> ham dien tu.
 *   H     H    L    H      Quay chieu thuan, toc do theo duty
 *   H     H    L    L      Short brake (PWM thap tu ham trong chu ky)
 *   H     L    H    H      Quay chieu nguoc, toc do theo duty
 *   H     L    H    L      Short brake
 *   H     L    L    x      Stop: HIGH-Z, motor tu quay theo quan tinh
 *
 * DIEU CAN NHO: o che do quay, nua chu ky PWM thap la SHORT BRAKE chu khong
 * phai coast. Do la ly do 20 kHz — duoi nguong nghe va du nhanh de dong co
 * khong bi giat theo tung chu ky ham.
 *
 * Chieu "thuan" phu thuoc cach noi day motor. Neu mot banh quay nguoc so voi
 * mong doi, DAO HAI DAY cua banh do; khong sua thuat toan ne vat can va cung
 * khong them co dao chieu trong file nay.
 * ============================================================================ */

static bool (*safety_check)(void);
static bool (*raise_stby)(void);
static bool initialized;
/* Guard dao chieu va slew nam trong motor_shaper (logic thuan, co test host);
 * file nay chi dich ket qua ra GPIO/PWM. */
static motor_shaper_t shaper;

static gpio_pin_t pin_of(GPIO_TypeDef *port, uint16_t pin)
{
    const gpio_pin_t handle = { .port = port, .pin = pin };
    return handle;
}

static void set_wheel(wheel_dir_t direction, gpio_pin_t in1, gpio_pin_t in2,
                      uint8_t channel, uint16_t duty_per_mille)
{
    bool level_in1;
    bool level_in2;
    uint16_t duty = duty_per_mille;

    switch (direction) {
    case WHEEL_FORWARD: level_in1 = true;  level_in2 = false; break;
    case WHEEL_REVERSE: level_in1 = false; level_in2 = true;  break;
    case WHEEL_BRAKE:   level_in1 = true;  level_in2 = true;  duty = 0U; break;
    case WHEEL_COAST:
    default:            level_in1 = false; level_in2 = false; duty = 0U; break;
    }
    (void)pwm_write(channel, duty);
    (void)gpio_write(in1, level_in1);
    (void)gpio_write(in2, level_in2);
}

/* Trang thai an toan. Thu tu quan trong:
 *   1. Ha STBY TRUOC — day la duong cat nhanh nhat va khong phu thuoc gi khac.
 *   2. Roi moi don dep duty va cac chan huong.
 * Lam nguoc lai se co mot khoang ngan bridge van bat trong luc cac chan huong
 * dang doi trang thai.
 */
static void enter_safe_state(void)
{
    const uint32_t now_ms = timebase_now_ms();

    gpio_emergency_stop();
    /* Banh dang quay luc cat van tinh la dang quay: shaper giu guard dao chieu. */
    motor_shaper_safe_state(&shaper, now_ms);
    (void)pwm_stop();
    (void)gpio_write(pin_of(MOTOR_AIN1_PORT, MOTOR_AIN1_PIN), false);
    (void)gpio_write(pin_of(MOTOR_AIN2_PORT, MOTOR_AIN2_PIN), false);
    (void)gpio_write(pin_of(MOTOR_BIN1_PORT, MOTOR_BIN1_PIN), false);
    (void)gpio_write(pin_of(MOTOR_BIN2_PORT, MOTOR_BIN2_PIN), false);
}

/* Dat chieu va duty cho ca hai banh roi MOI bat bridge. Nguoc lai se co mot
 * khoang ngan motor chay theo chieu cu.
 */
static bool drive(wheel_dir_t left, wheel_dir_t right, uint16_t duty_per_mille)
{
    set_wheel(left, pin_of(MOTOR_AIN1_PORT, MOTOR_AIN1_PIN),
              pin_of(MOTOR_AIN2_PORT, MOTOR_AIN2_PIN),
              MOTOR_LEFT_PWM_CHANNEL, duty_per_mille);
    set_wheel(right, pin_of(MOTOR_BIN1_PORT, MOTOR_BIN1_PIN),
              pin_of(MOTOR_BIN2_PORT, MOTOR_BIN2_PIN),
              MOTOR_RIGHT_PWM_CHANNEL, duty_per_mille);
    /* STBY chi duoc nang qua ham cua safety owner: ham do kiem tra LAI predicate
     * trong critical section ngay truoc khi ghi, nen khong con khe giua "da
     * kiem tra" va "da ghi" de tSafety chot STOP roi bi ghi de. */
    return raise_stby != NULL && raise_stby();
}

status_t motor_init(const motor_config_t *config)
{
    const pwm_config_t pwm_settings = { .frequency_hz = MOTOR_PWM_HZ };

    gpio_emergency_stop();
    safety_check = NULL;
    raise_stby = NULL;
    initialized = false;
    motor_shaper_init(&shaper);
    if (config == NULL || config->is_safe == NULL || config->raise_stby == NULL) { return STATUS_ERROR; }

    /* pwm_init() dat ca hai CCR ve 0 truoc khi giao chan cho timer, nen bridge
     * khong bao gio thay mot duty rac trong luc khoi tao. STBY van dang thap. */
    if (pwm_init(&pwm_settings) != STATUS_OK) { return STATUS_NOT_READY; }

    safety_check = config->is_safe;
    raise_stby = config->raise_stby;
    initialized = true;
    enter_safe_state();
    return STATUS_OK;
}

/* Ranh gioi lenh motor duy nhat. robot_car la nguoi goi binh thuong duy nhat.
 *
 * MOI duong thoat som deu di qua enter_safe_state(): khong co nhanh nao roi ra
 * khoi ham nay ma de bridge bat trong khi dieu kien chua du. Predicate an toan
 * duoc kiem tra LAI o day chu khong tin vao viec App da kiem tra truoc do.
 */
status_t motor_apply(motor_cmd_t command, uint8_t speed)
{
    shaper_plan_t plan;
    uint32_t now_ms;

    if ((unsigned)command > MOTOR_TURN_RIGHT || speed > 100U) {
        enter_safe_state();
        return STATUS_ERROR;
    }
    if (!initialized) {
        enter_safe_state();
        return STATUS_NOT_READY;
    }
    /* Fault-dominant: bat ky ly do nao khien safety khong clear deu ep ve trang
     * thai an toan, bat ke FSM dang yeu cau gi. */
    if (safety_check == NULL || !safety_check()) {
        enter_safe_state();
        return STATUS_NOT_READY;
    }

    now_ms = timebase_now_ms();
    plan = motor_shaper_plan(&shaper, command, speed, now_ms);
    if (!drive(plan.left, plan.right, plan.duty_per_mille)) {
        enter_safe_state();
        return STATUS_NOT_READY;
    }
    motor_shaper_commit(&shaper, &plan, now_ms);
    return STATUS_OK;
}
