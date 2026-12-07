# RTOS — stack và độ trễ vòng

**Ngày:** TBD · **Commit SHA:** TBD · **Board/module:** TBD · **Nguồn:** TBD · **Người đo:** Nhân

Cách đo: gọi `uxTaskGetStackHighWaterMark()` cho từng task sau ≥ 10 phút chạy có ép lỗi (rút cảm biến, UART kẹt, bấm nút liên tục). Cần thêm code đo tạm hoặc debugger; **không commit code đo lẫn vào đường điều khiển**.

## 1. Stack HWM (đơn vị word, mỗi task cấp 256 word)

| Task | HWM còn lại (word) | Kịch bản xấu nhất đã thử |
| --- | --- | --- |
| tSafety | TBD | TBD |
| tSensor | TBD | TBD |
| tDecision | TBD | TBD |
| tHmi | TBD | TBD |
| Idle (128 word) | TBD | TBD |

MSP/ISR stack: TBD.

## 2. Độ trễ vòng

| Đại lượng | Min | TB | Max | Cách đo |
| --- | --- | --- | --- | --- |
| Chu kỳ tSafety (đặt 10 ms) | TBD | TBD | TBD | GPIO toggle + logic analyzer |
| Chu kỳ tDecision (đặt 20 ms) | TBD | TBD | TBD | như trên |
| Thời gian một vòng tHmi khi in log | TBD | TBD | TBD | GPIO toggle |
| Thời gian một vòng tHmi khi UART kẹt (rút dây TX / chặn) | TBD | TBD | TBD | như trên |
| Thời gian transaction I2C khi MPU6050 lỗi (timeout 10 ms) | TBD | TBD | TBD | như trên |

## 3. Kích thước build (số linker, không phải số đo lúc chạy)

Điền từ `arm-none-eabi-size`/`--print-memory-usage` kèm commit SHA khi chốt mốc: TBD.
