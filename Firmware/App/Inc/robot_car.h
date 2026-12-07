#ifndef ROBOT_CAR_H
#define ROBOT_CAR_H
#include "project_types.h"
#include "obstacle_avoidance.h"
/* Sole App caller of motor_apply. Single owner tDecision.
 * Init is pre-scheduler. Motor driver is active; keep hardware off until the
 * bridge and pinout have been verified on the bench.
 */
status_t robot_car_init(void);
status_t robot_car_update(uint32_t now_ms);
/* Anh chup read-only cua state FSM cho HMI (OLED). tDecision ghi, tHmi doc: mot word
 * uint32 can hang, doc/ghi khong xe rach tren Cortex-M3. Chi de HIEN THI — khong duoc
 * dung de quyet dinh an toan hay dieu khien.
 */
car_state_t robot_car_state(void);
#endif
