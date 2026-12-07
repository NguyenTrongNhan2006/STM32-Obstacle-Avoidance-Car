#ifndef MPU6050_SCALE_H
#define MPU6050_SCALE_H
#include <stdint.h>

/* NGUON DUY NHAT cua he so scale gyro. mpu6050.c cau hinh FS_SEL = 0
 * (+-250 dps) nen 131 LSB/(deg/s); doi range thi doi hang so nay va thanh ghi
 * cung luc. Cac noi khac (FSM, telemetry) khong duoc tu viet lai con so 131. */
#define MPU6050_GYRO_LSB_PER_DPS 131

/* raw (LSB) -> mdeg/s. |raw| <= 32768 nen raw * 1000 khong tran int32. */
static inline int32_t mpu6050_gyro_raw_to_mdps(int32_t raw)
{
    return (raw * 1000) / MPU6050_GYRO_LSB_PER_DPS;
}
#endif
