#include "motor_shaper.h"
#include "app_config.h"

static bool is_moving(wheel_dir_t dir)
{
    return dir == WHEEL_FORWARD || dir == WHEEL_REVERSE;
}

static void decode(motor_cmd_t command, wheel_dir_t *left, wheel_dir_t *right)
{
    switch (command) {
    case MOTOR_FORWARD:    *left = WHEEL_FORWARD; *right = WHEEL_FORWARD; break;
    case MOTOR_BACKWARD:   *left = WHEEL_REVERSE; *right = WHEEL_REVERSE; break;
    case MOTOR_TURN_LEFT:  *left = WHEEL_REVERSE; *right = WHEEL_FORWARD; break;
    case MOTOR_TURN_RIGHT: *left = WHEEL_FORWARD; *right = WHEEL_REVERSE; break;
    case MOTOR_COAST:      *left = WHEEL_COAST;   *right = WHEEL_COAST;   break;
    case MOTOR_STOP:
    case MOTOR_BRAKE:
    default:
        /* STOP va BRAKE cho ra cung mot to hop chan; chon short brake chu khong
         * phai coast de xe khong troi tiep sau khi FSM da quyet dinh dung. */
        *left = WHEEL_BRAKE;
        *right = WHEEL_BRAKE;
        break;
    }
}

static bool reverse_blocked(wheel_dir_t last_dir, uint32_t last_ms,
                            wheel_dir_t want, uint32_t now_ms)
{
    const bool opposite = (last_dir == WHEEL_FORWARD && want == WHEEL_REVERSE) ||
                          (last_dir == WHEEL_REVERSE && want == WHEEL_FORWARD);
    return opposite && (uint32_t)(now_ms - last_ms) < MOTOR_DIRECTION_BRAKE_MS;
}

/* Slew-rate tu duty vat ly hien tai. Giam toc nhanh gap doi tang toc. */
static uint16_t slew(const motor_shaper_t *s, uint16_t target, uint32_t now_ms)
{
    uint32_t dt_ms = (s->last_ramp_ms == 0U) ? 0U : (uint32_t)(now_ms - s->last_ramp_ms);
    uint32_t max_delta;
    uint16_t duty = s->duty_per_mille;

    if (dt_ms > 100U) { dt_ms = 100U; }
    max_delta = dt_ms * MOTOR_RAMP_RATE_PER_MS;
    if (max_delta < 10U) { max_delta = 10U; }

    if (target > duty) {
        duty = ((uint32_t)(target - duty) > max_delta) ? (uint16_t)(duty + max_delta) : target;
    } else {
        const uint32_t max_decel = max_delta * 2U;
        duty = ((uint32_t)(duty - target) > max_decel) ? (uint16_t)(duty - max_decel) : target;
    }
    return duty;
}

static void reset_physical_duty(motor_shaper_t *s)
{
    s->duty_per_mille = 0U;
    s->last_ramp_ms = 0U;
}

void motor_shaper_init(motor_shaper_t *s)
{
    if (s == NULL) { return; }
    *s = (motor_shaper_t){ .applied_left = WHEEL_COAST, .applied_right = WHEEL_COAST,
                           .last_dir_left = WHEEL_COAST, .last_dir_right = WHEEL_COAST };
}

shaper_plan_t motor_shaper_plan(const motor_shaper_t *s, motor_cmd_t command,
                                uint8_t speed_percent, uint32_t now_ms)
{
    shaper_plan_t plan = { WHEEL_BRAKE, WHEEL_BRAKE, 0U };
    wheel_dir_t left;
    wheel_dir_t right;

    if (s == NULL) { return plan; }
    decode(command, &left, &right);

    /* Dao chieu qua nhanh: giu short brake CA HAI banh (duty vat ly 0). Lenh
     * khong bi mat, chi den muon; STOP/safe-state chen giua khong xoa guard. */
    if (reverse_blocked(s->last_dir_left, s->last_drive_ms_left, left, now_ms) ||
        reverse_blocked(s->last_dir_right, s->last_drive_ms_right, right, now_ms)) {
        return plan;
    }

    plan.left = left;
    plan.right = right;
    if (is_moving(left) || is_moving(right)) {
        const uint16_t target = (uint16_t)((uint32_t)speed_percent * 10U);
        plan.duty_per_mille = slew(s, target, now_ms);
    }
    return plan;
}

void motor_shaper_commit(motor_shaper_t *s, const shaper_plan_t *plan, uint32_t now_ms)
{
    if (s == NULL || plan == NULL) { return; }

    if (!is_moving(plan->left) && !is_moving(plan->right)) {
        /* BRAKE/COAST/STOP/guard: dau ra vat ly 0 ngay, ramp bat dau lai tu 0. */
        reset_physical_duty(s);
        s->applied_left = plan->left;
        s->applied_right = plan->right;
        return;
    }
    s->duty_per_mille = plan->duty_per_mille;
    s->last_ramp_ms = now_ms;
    if (plan->duty_per_mille > 0U) {
        if (is_moving(plan->left)) { s->last_dir_left = plan->left; s->last_drive_ms_left = now_ms; }
        if (is_moving(plan->right)) { s->last_dir_right = plan->right; s->last_drive_ms_right = now_ms; }
    }
    /* applied_* phan anh dau ra vat ly: duty 0 voi IN1/IN2 la short brake. */
    s->applied_left = (is_moving(plan->left) && plan->duty_per_mille == 0U) ? WHEEL_BRAKE : plan->left;
    s->applied_right = (is_moving(plan->right) && plan->duty_per_mille == 0U) ? WHEEL_BRAKE : plan->right;
}

void motor_shaper_safe_state(motor_shaper_t *s, uint32_t now_ms)
{
    if (s == NULL) { return; }
    if (is_moving(s->applied_left)) { s->last_dir_left = s->applied_left; s->last_drive_ms_left = now_ms; }
    if (is_moving(s->applied_right)) { s->last_dir_right = s->applied_right; s->last_drive_ms_right = now_ms; }
    s->applied_left = WHEEL_COAST;
    s->applied_right = WHEEL_COAST;
    reset_physical_duty(s);
}
