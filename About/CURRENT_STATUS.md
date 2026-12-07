# Trạng thái triển khai và việc tiếp theo — 04/12/2026

**Nhân · làm một mình, không deadline cố định.** Tài liệu này ghi trạng thái code hiện tại; [timeline](TEAM_TIMELINE.md) là danh sách cổng kiểm tra, không phải lịch. Số liệu từ build và kiểm thử trên máy chưa thay cho đo trên board.

## Đã có trong code

- 4 task FreeRTOS tĩnh: Safety 10 ms, Sensor 10 ms, Decision 20 ms, Hmi (log UART + buzzer) 100 ms. `configUSE_TIMERS 0`: không có timer task; `xEventGroup*BitsFromISR` và `xTimer*` bị cấm (`check_constraints.sh`).
- HC-SR04 qua TIM2 PWM Input; MPU6050 qua I2C1 100 kHz; TIM3 PWM và driver TB6612; FSM tránh vật cản với quay dựa trên gyro Z.
- Safety chốt STOP, lỗi cảm biến, nghiêng và lỗi heartbeat. Khi có inhibit, `tSafety` hạ STBY trực tiếp. Chỉ refresh IWDG nếu Sensor và Decision cùng check-in; lỗi heartbeat đòi hỏi nhấn rearm khi cả hai task đã khỏe lại.
- MPU6050 hiệu chuẩn gyro từng mẫu mới theo `INT_STATUS.DATA_RDY_INT`; không publish `SAMPLE_OK` trước khi đủ 64 mẫu. Mất bus hoặc khởi tạo lại đều cần hiệu chuẩn lại. Nếu phát hiện chuyển động, hủy cửa sổ mẫu và đợi xe đứng yên. Vì vậy IMU có thể cần ít nhất khoảng 0,64 s để sẵn sàng sau boot/recovery.
- Buzzer giữ sự kiện vật cản ngắn đến khi task bắt đầu phát trọn mẫu; Fault/Silent có thể ngắt mẫu. UART in yaw có dấu.
- CI build Release, kiểm tra constraints và chạy host tests. Chạy `bash Firmware/tools/test_host.sh` từ root trên Git Bash/Linux; script cần C compiler cho máy.
- Đợt Safety-Aware (host SIL), tất cả có test host (ASan/UBSan, `-Werror`):
  - STBY chỉ nâng qua `safety_raise_stby_if_clear()` (critical section + kiểm tra lại predicate): sửa TOCTOU. Test `motor_stby_race`.
  - `motor_shaper.c` (logic thuần, plan/commit) giữ guard đảo chiều 60 ms và slew tính từ đầu ra vật lý, kể cả sau STOP/brake/safe state; `motor_tb6612.c` chỉ dịch ra GPIO/PWM. Test `motor_shaper` (qua driver) và `motor_shaper_core` (trực tiếp).
  - Echo capture tách thành logic thuần (`echo_capture.c`): cạnh xuống không kèm cạnh lên bị loại, tràn counter = timeout. `ultrasonic_pulse_to_mm` có biên 20/4000 mm và saturate chống tràn uint32.
  - FSM nhận input tường minh (`avoidance_input_t`), không gọi safety/RTOS; hệ số 131 LSB/dps có một nguồn (`mpu6050_scale.h`). Timeout quay = lần thử thất bại (STOP, tiêu ngân sách retry); mất IMU khi đang quay → FAULT (không còn nhánh quay open-loop). Test `fsm`.
  - Lọc range bất đối xứng (`range_filter.c`): "gần" nhận ngay, "thoáng" cần `RANGE_FILTER_CONFIRM_SAMPLES` = 3 mẫu OK liên tiếp `[DO]`. Test `range_filter`.
- SIL: `Tests/Host/sil/plant.c` (xe 1-D + tường, tham số là giả định, seed cố định) và `test_acceptance.c` với 6 kịch bản FSM: dừng trước tường, quay rồi đi tiếp, bánh kẹt → FAULT sau `MAX_AVOIDANCE_ATTEMPTS`, mất range → FAULT, safety cắt → IDLE+STOP cùng tick, mất IMU khi quay → FAULT chốt. Đã kiểm tra 5 mutant của FSM đều bị bắt. Kết quả là mô phỏng, không phải số đo trên xe.
- Buzzer MH-FMD kích mức thấp (nhãn PCB): `BUZZER_ACTIVE_HIGH false` trong `board_config.h`, `gpio_init` đặt PB12 = HIGH (tắt) ngay từ đầu; test host cho nhánh active-low. Driver vốn đã hỗ trợ; lỗi là cấu hình. Cần xác nhận bằng đồng hồ/thực tế.
- tHmi log `hwm_*_w=` (stack high-water mark mỗi task, đơn vị word) trong heartbeat UART; chỉ là số đo khi chạy trên board, chưa có số nào.
- OLED SSD1306 128x64 qua SPI2 (PB13 SCK, PB15 MOSI, PB14 DC, PB9 RES, CS nối GND): `ssd1306.c` (state machine reset/init/flush, không chặn, nhận `now_ms`), `spi_oled.c` (MCAL), `status_screen.c` (hàm thuần view → framebuffer). tHmi làm mới 4 trang/100 ms. Lỗi OLED chỉ được đếm, không đi vào safety/FSM/motor. Test host `ssd1306`, `status_screen`. `robot_car_state()` là API đọc cho HMI (thêm vào shared API).
- Build trên máy (log `tools/flash.bat` của tác giả, GCC 14.2.1) và container Linux: Release FLASH 26908 B (41,06%), Debug FLASH 31868 B, RAM tĩnh 8272 B (40,39%) sau OLED + handle task (trước OLED: 23840 B / 7112 B; trước khi gộp tHmi: 9008 B) — số linker, không phải RAM đo lúc chạy. `tools/check_constraints.sh` qua. Đã nạp thử qua OpenOCD, `Verified OK` (chỉ chứng minh nạp flash thành công).

## Chưa được chứng minh

| Hạng mục | Trạng thái / bằng chứng cần có |
| --- | --- |
| Cầu H, motor, nguồn | Đã chọn trên giấy **2 motor TT 1:48 kèm bánh, không encoder** và **4 pin AA kiềm Philips LR6P4B/97 nối tiếp** cho bản thử đầu; xem [BOM và đường nguồn](PROJECT_PLAN.md). TB6612FNG là phương án driver đang có trong code. Chưa xác nhận đã mua pin, module cầu H, ổn áp 5 V và chassis, hoặc dòng motor thật; giữ motor tắt đến khi đo dòng, kiểm tra nguồn, cực tính và STBY pull-down ngoài. |
| Encoder | Chưa có driver, pinout hay điều khiển tốc độ dùng encoder. PWM hiện là hở vòng; quay theo góc dùng gyro MPU6050. Encoder để sau phiên bản 1. |
| HC-SR04 Echo | PA0 cần hạ mức 5 V xuống 3,3 V. Đo xung Trigger/Echo, timeout và khoảng cách với vật ở nhiều bề mặt. Đã có lọc bất đối xứng (logic thuần, chạy host); chưa thử trên cảm biến thật. Chưa xác nhận cờ `CC1IF` đặt ở cạnh lên trên phần cứng (bản sửa echo phụ thuộc điều này). |
| Hiệu chuẩn IMU | Xác nhận module/AD0, data-ready, thời gian ổn định sau wake, hướng trục và bias qua nhiều lần khởi động. Host test chỉ mô phỏng thanh ghi, chưa chứng minh cảm biến thật. |
| STOP/heartbeat | Đo từ khi nút/lỗi cảm biến/mất check-in đến lúc STBY thấp. Thử Decision treo trong khi PWM đang chạy trên giá đỡ, rồi thử rearm sau khi phục hồi. |
| Quay 90° | Đo góc thực và drift. Timeout quay đã là lần thử thất bại (host test); chưa có số đo `YAW_TURN_TARGET_DEG`/`T_TURN_TIMEOUT_MS` trên xe. |
| OLED | Chuỗi init, SPI mode 0 @ 4,5 MHz `[DO]`, CS nối GND, dải VDD của module chưa kiểm chứng trên panel thật. Chưa đo thời gian một tick tHmi khi SPI lỗi (timeout 5 ms mỗi lần ghi). WIR-01 (`wiring-diagram.*`) chưa có OLED; WIR-02 có. |
| RAM/RTOS | Linker báo RAM tĩnh, chưa đo stack high-water mark, MSP hay độ trễ task khi I2C/UART timeout. |

## Việc tiếp theo (cổng kiểm tra, không có ngày)

| Cổng | Việc | Bằng chứng để đóng |
| --- | --- | --- |
| Bench HC-SR04 | Đo 20/50/100/200 cm, tỉ lệ timeout, thử che cảm biến; xác nhận chia áp PA0 | Log UART (`range_mm`, `range_st`) + ảnh/ghi chú bố trí |
| Bench MPU6050 | Offset gyro, tilt, drift yaw nhiều lần boot | Log UART (`yaw_dps`, `imu_st`, `tilt_fault`) |
| Safety trên board | Đo STOP→STBY thấp bằng logic analyzer; stack HWM từng task | Số đo kèm ngày, phần cứng, commit SHA |
| Tính năng còn lại | SIL plant + acceptance test | Test host + cập nhật `APP_TASK_COUNT`, static assert RAM, `docs/diagrams/` |

Giữ motor tắt đến khi đo dòng, kiểm tra nguồn, cực tính và STBY pull-down ngoài. Chỉ ghi "đã đo" khi có số; số từ host sim ghi rõ là mô phỏng.
