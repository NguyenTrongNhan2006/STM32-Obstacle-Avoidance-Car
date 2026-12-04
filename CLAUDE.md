# Hướng dẫn làm việc trong repo

Dự án STM32F103C8T6 + FreeRTOS của Nhân và Hưng, deadline 20/12/2026. Đọc [About/README.md](About/README.md), [FIRMWARE_GUIDE](About/FIRMWARE_GUIDE.md) và [timeline](About/TEAM_TIMELINE.md) trước khi phát triển.

Trạng thái hiện tại: đã có đường sensor, motor, FSM, safety và 5 Task build được; host tests kiểm tra một phần hành vi. Chưa xác nhận xe chạy hoặc thời gian đáp ứng trên board. Xem `About/CURRENT_STATUS.md` trước khi thay đổi code hoặc tài liệu.

## Ràng buộc

- Static allocation; không thêm malloc/free/pvPortMalloc hoặc heap_*.c.
- Không printf/sprintf/snprintf/vsnprintf, không HAL_Delay trong source dự án. UART có formatter giới hạn riêng, chỉ một writer.
- SysTick wrapper tăng HAL tick trước/sau scheduler; tick hook tắt. SVC/PendSV alias trực tiếp vào handler của port, không bọc C.
- Priority CMSIS dùng số 5..15 cho ISR gọi API RTOS FromISR; FreeRTOS raw priority dịch lên 4 bit.
- Core → App → Devices → MCAL → Config; không driver include App. Motor lấy safety predicate qua callback.
- robot_car là caller bình thường duy nhất của motor_apply. Emergency path chỉ kéo STBY thấp; phải chứng minh thời gian shutdown trước khi có motor thật.
- tSensor là producer duy nhất cho mailbox bản copy; consumer peek, không drain. Mẫu luôn có timestamp/status; IMU raw signed có kiểu riêng.
- Mỗi timer/bus có một owner. Nhân giữ Core/config/CMake; Hưng giữ sensor/I2C/UART/buzzer. Shared API thay đổi qua review chung.
- Không có IR trái/phải, Zephyr hoặc điều khiển từ xa trong scope ba tháng.
- [DO] là giả định cần đo; [CO DINH] là ràng buộc đã có nguồn. Không đổi giả định thành số đo trong tài liệu.
- Giữ TODO cho việc chưa được đo hoặc chưa chốt; không báo OK giả cho phép đo/actuation. TB6612 hiện đã có code nhưng linh kiện chưa được tác giả chốt.

## Build và review

Trong Firmware: build cả preset debug/release, chạy `tools/check_constraints.sh` với ELF và `tools/test_host.sh`, xem size/map và warning source dự án. HAL I2C/TIM/IWDG đã bật. Thêm kết quả kiểm thử phần cứng và cập nhật `About/CURRENT_STATUS.md` khi chốt một mốc.

Yêu cầu của tác giả cho lần áp dụng skeleton đã cho phép tạo API/plumbing và thêm source vào CMake. Những công việc sau đó làm theo yêu cầu hiện hành, không suy ra cần xin lại quyền cho thao tác đã được giao. Thay đổi hành vi phải có kiểm thử phù hợp và cập nhật About cùng config.

## Đợt nâng cấp Safety-Aware + SIL (từ audit 03/12/2026)

Mục tiêu: logic điều khiển chạy được trên PC (host SIL) và trên STM32 từ cùng một bộ file `.c`; mọi hành vi mới có test host. Không đổi tên cây thư mục (Core/App/Drivers/Config/Tests giữ nguyên); không đưa thêm hạ tầng ngoài phạm vi.

### Quy tắc riêng cho đợt này

- Làm đúng thứ tự M1 → M2 → M3. Mỗi bug sửa trước bằng một test host **fail**, rồi mới sửa (AT-6 property test đảo chiều/slew phải fail trước khi sửa `motor_tb6612.c`).
- STBY chỉ được nâng qua một hàm do safety owner cung cấp (critical section + kiểm tra lại predicate ngay trước khi ghi). `motor_tb6612.c` không tự ghi STBY=HIGH sau một lần kiểm tra cũ.
- `applied_*` và duty trong motor driver phải phản ánh **đầu ra vật lý**; guard đảo chiều 60 ms và slew-rate tính từ trạng thái đó, kể cả sau STOP/brake.
- FSM nhận input tường minh (range, imu, safety_clear, now_ms); không gọi `safety_is_clear_to_run()` hay API RTOS bên trong. Hằng 131 LSB/dps chỉ có một nguồn (driver mpu6050).
- Turn timeout là lần thử thất bại, không phải thành công. Không giữ nhánh quay open-loop mâu thuẫn với SENSOR_FAULT.
- Lọc range bất đối xứng: "gần" nhận ngay, "thoáng" cần xác nhận nhiều mẫu. Ngưỡng là [DO].
- Host test biên dịch với `-std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined`; seed cố định; plant simulator nằm trong `Firmware/Tests/Host/`, không include HAL.
- Thời gian thực thi, latency, stack, RAM trong tài liệu là ước lượng cho tới khi có số đo (logic analyzer, `uxTaskGetStackHighWaterMark`, `.map`/`.su`). Không ghi "đã đo" nếu chưa đo; số của host sim ghi rõ là mô phỏng.
- Sau khi gộp tLog+tBuzzer thành tHmi và tắt timer task: sửa `APP_TASK_COUNT`, static assert RAM trong `main.c` (đếm đủ 2 event group), `CURRENT_STATUS.md` và `docs/diagrams/`.
- Shared API (motor_config_t, safety_monitor.h) đổi qua review chung của Nhân và Hưng; `i2c.c`/range filter thuộc Hưng, Core/config/CMake thuộc Nhân.
- Không commit/push/tạo PR nếu chưa được yêu cầu. Nhánh làm việc: `claude/fervent-dijkstra-sas64d`.

### Việc cần làm

M1 (03–07/12): sửa TOCTOU STBY · motor shaper thuần C (guard + slew theo đầu ra thật) · FSM input struct · turn timeout → lần thử thất bại · range filter · sửa comment `i2c.c` (HAL chờ BUSY 25 ms, bus 100 kHz) · sửa static assert RAM.
M2 (07–12/12): `test_fsm`, `test_motor_shaper`, `test_range_filter` · `sil/plant` + `sil_runner` · 6 acceptance test · `test_host.sh` bật sanitizer và chạy mọi test.
M3 (12–18/12): gộp tHmi, `configUSE_TIMERS 0` · build debug + release, `check_constraints.sh` với ELF · đo stack HWM và latency STOP→STBY trên board · cập nhật `CURRENT_STATUS.md` chỉ bằng số đo thật.
