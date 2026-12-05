# Measurement — số đo thật trên board

Thư mục này chứa **kết quả đo trên phần cứng thật**. Luật chung (theo `CLAUDE.md`):

- Chỉ ghi số đã đo. Ô chưa đo để `TBD`, không điền ước lượng vào bảng kết quả.
- Mỗi lần đo ghi đủ: ngày, phần cứng (board, module, nguồn), commit SHA của firmware, dụng cụ đo.
- Số từ host sim phải ghi rõ là mô phỏng và không đặt trong thư mục này.
- Log thô (UART, ảnh logic analyzer, ảnh bố trí) để trong `raw/`, đặt tên `YYYY-MM-DD_<hạng-mục>.<ext>`.
- Khi một hạng mục có số đo, cập nhật `About/CURRENT_STATUS.md` và các ngưỡng `[DO]` trong `Firmware/Config/`.

| File | Hạng mục | Dụng cụ | Trạng thái |
| --- | --- | --- | --- |
| [hcsr04.md](hcsr04.md) | Độ chính xác, timeout, bề mặt, che cảm biến, xác nhận `CC1IF` | Thước, log UART | Chưa đo |
| [mpu6050.md](mpu6050.md) | Offset gyro, drift yaw, góc nghiêng, hướng trục | Log UART | Chưa đo |
| [safety_latency.md](safety_latency.md) | STOP/lỗi → STBY thấp, thử Decision treo, rearm | Logic analyzer/oscilloscope | Chưa đo |
| [rtos_stack.md](rtos_stack.md) | Stack HWM từng task, độ trễ vòng tHmi khi UART kẹt | `uxTaskGetStackHighWaterMark`, GPIO toggle | Chưa đo |

Log UART của firmware (115200): `safety=`, `range_st=`, `range_mm=`, `range_age_ms=`, `imu_st=`, `yaw_dps=`, `tilt_fault=`, `motor_st=`.
`range_st`/`imu_st`: 0 OK, 1 STALE, 2 TIMEOUT, 3 ERROR, 4 NOT_READY. `motor_st`: 0 OK, 3 đường safety đã cắt. `safety=` là mask egSafety (bit0 STOP, bit1 SENSOR_FAULT, bit2 TILT_FAULT, bit3 TASK_FAULT).
