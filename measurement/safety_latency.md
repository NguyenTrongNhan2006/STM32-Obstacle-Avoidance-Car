# Safety — STOP/lỗi → STBY thấp

**Ngày:** TBD · **Commit SHA:** TBD · **Board/module:** TBD · **Nguồn:** TBD · **Người đo:** Nhân

**Dụng cụ:** logic analyzer hoặc oscilloscope. Kênh 1 = nút PA8 (hoặc tín hiệu gây lỗi), kênh 2 = STBY PB5. **Phải đo trước khi cấp nguồn motor** (CLAUDE.md). Chưa có số đo nào; mọi con số thời gian trong tài liệu khác là ước lượng.

## 1. Độ trễ

Mỗi hàng ≥ 20 lần, ghi min / trung bình / max.

| Nguồn STOP / lỗi | Điều kiện | Min (µs) | TB (µs) | Max (µs) |
| --- | --- | --- | --- | --- |
| Nút STOP | Đang CLEAR_TO_RUN, STBY cao | TBD | TBD | TBD |
| Mất mẫu cảm biến (> 200 ms) | | TBD | TBD | TBD |
| Tilt | | TBD | TBD | TBD |
| Task fault (tDecision treo) | Có PWM chạy trên giá đỡ | TBD | TBD | TBD |

Khoảng cách phanh/trôi của xe thật khi STBY thấp: TBD (mm, theo tốc độ `DRIVE_SPEED_PERCENT`). Từ đó tính lại `D_STOP_MM`.

## 2. Thử hành vi

- [ ] Treo tDecision trong khi PWM chạy: STBY thấp, `TASK_FAULT` đặt, IWDG không bị refresh: TBD
- [ ] Rearm sau khi phục hồi (cả hai task check-in): TBD
- [ ] Nhấn nút khi còn lỗi chưa chứng minh hết: không xóa bit: TBD
- [ ] STBY ở mức thấp khi reset/boot (có pull-down ngoài 10 kΩ): TBD
- [ ] Reset do IWDG khi tSafety treo, thời gian thực: TBD ms (dự tính 333 ms, [DO])
