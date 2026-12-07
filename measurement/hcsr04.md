# HC-SR04 (TIM2 PWM Input, PA0/PA1)

**Ngày:** TBD · **Commit SHA:** TBD · **Board/module:** TBD · **Nguồn:** TBD · **Người đo:** Nhân

Điều kiện trước khi đo: Echo đã qua cầu chia áp 10 kΩ + 20 kΩ xuống ≈ 3,3 V (đo bằng đồng hồ: TBD V). Vật phẳng, vuông góc, đặt trên thước.

## 1. Khoảng cách

Mỗi mốc lấy ≥ 50 mẫu `range_mm` liên tiếp, tắt motor.

| Khoảng thực (mm) | N mẫu | Trung bình (mm) | Min | Max | Sai số trung bình (mm) | Tỉ lệ `range_st` ≠ 0 |
| --- | --- | --- | --- | --- | --- | --- |
| 200 | TBD | TBD | TBD | TBD | TBD | TBD |
| 500 | TBD | TBD | TBD | TBD | TBD | TBD |
| 1000 | TBD | TBD | TBD | TBD | TBD | TBD |
| 2000 | TBD | TBD | TBD | TBD | TBD | TBD |

Mốc 350 mm (`D_CLEAR_MM`) và 250 mm (`D_STOP_MM`) nên đo thêm; độ lệch quanh hai ngưỡng quyết định có cần đổi hysteresis.

## 2. Bề mặt và góc

| Bề mặt / góc | Khoảng (mm) | Kết quả (OK / timeout / sai số) |
| --- | --- | --- |
| Tường phẳng, vuông góc | 500 | TBD |
| Tường nghiêng 30° | 500 | TBD |
| Vải/xốp (hấp thụ âm) | 500 | TBD |
| Vật nhỏ (chân ghế) | 500 | TBD |

## 3. Che cảm biến / mất echo

| Thử | Kết quả `range_st` | Thời gian tới `SENSOR_FAULT` (`safety=` bit1) |
| --- | --- | --- |
| Che kín đầu thu | TBD | TBD |
| Rút dây Echo | TBD | TBD |

## 4. Xác nhận bản sửa echo capture

Bản sửa chỉ nhận cạnh xuống khi đã thấy cạnh lên và dựa vào cờ `CC1IF` ở cạnh lên. Chưa xác nhận trên phần cứng.

- [ ] `CC1IF` được đặt ở cạnh lên: TBD
- [ ] Log `range_st=0` ổn định ở 500 mm: TBD

## 5. Ảnh/ghi chú bố trí

TBD (đặt ảnh trong `raw/`).
