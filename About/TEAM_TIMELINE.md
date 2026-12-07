# Lộ trình của Nhân — làm một mình, không có deadline cứng

> Lộ trình theo tuần dưới đây chỉ là thứ tự ưu tiên. [Trạng thái hiện tại](CURRENT_STATUS.md) ghi các mục đã có code và phép đo còn thiếu. Code làm sớm không tự động hoàn thành cổng kiểm tra của tuần đó.

**Không có deadline cố định.** Các mốc MVP / feature freeze cũ (07/11, 05/12, 20/12/2026) đã bỏ. Mốc dùng thay thế là **cổng kiểm tra** (có số đo hoặc bằng chứng), không phải ngày. Một người làm toàn bộ: Core/RTOS/config/CMake, motor, FSM, safety, sensor, I2C, UART, buzzer, kiểm thử và tài liệu.

Giả định lập kế hoạch: **8–10 giờ/tuần** (chưa được xác nhận). Khi chưa đạt cổng của một tuần thì không sang tuần sau; thêm tuần thay vì cắt kiểm chứng.

## Công việc theo giai đoạn

| Giai đoạn | Đầu ra cụ thể | Cổng kiểm tra |
| --- | --- | --- |
| Tuần 1 | Chốt board, nguồn, motor/driver, pin/timer và STBY; chốt HC-SR04/MPU/buzzer; đơn vị/status/timestamp, BOM | Review API skeleton, schematic rev A, task list ước lượng giờ |
| Tuần 2 | Bring-up clock/SWD, GPIO, kiểm tra reset tắt motor; uART bench, xác minh mức logic sensor, chuẩn bị test cases | Build + nạp thật; clock/tick và nguồn ổn |
| Tuần 3 | Kiểm tra 5 Task, static RAM/stack, bắt đầu PWM zero-duty; i2C1, identity MPU6050, log signed raw | Waveform PWM trên bench, bus không treo khi lỗi |
| Tuần 4 | TIM2 capture, EXTI/button và debounce; hC-SR04 request/read/timeout, thử khoảng cách chuẩn | Echo có timeout/rollover; STOP event không mất |
| Tuần 5 | Driver motor trên giá đỡ, FSM bằng dữ liệu giả, LED; mPU bias/hướng trục/tilt, mailbox và sensor_manager | Contract test: NOT_READY/TIMEOUT/STALE không thành mẫu tốt |
| Tuần 6 | Nối tDecision/tSafety; fault latch và rearm; nối tSensor/tHmi (log + buzzer), nhiều tốc độ sampling | Ghép bench; chứng minh đường inhibit trước khi xe chạy |
| Tuần 7 | Xe né cơ bản tốc độ thấp, đo STOP/quãng dừng; kiểm tra range/tilt/nhiễu motor, fault injection và log | **MVP gate**: đủ chức năng cơ bản, không lỗi STOP nghiêm trọng |
| Tuần 8 | Nếu MVP đạt: TURN có feedback góc tương đối; hiệu chuẩn gyro, angle estimate ngắn, CSV/plot UART | So sánh góc mục tiêu/thực tế; có timeout và fallback STOP |
| Tuần 9 | Đo độ lặp lại lượt quay, tuning ngưỡng bằng dữ liệu; đo drift/false alarm/overhead log, hoàn thiện đồ thị | **Go/no-go**: giữ cải thiện có bằng chứng; bỏ phần chưa ổn |
| Tuần 10 | Regression FSM/STOP/rearm, thử bế tắc và retry budget; mất Echo/I2C lỗi, rung/tilt, kiểm tra status/stale | Chạy ma trận lỗi, không tự chạy lại ngoài ý muốn |
| Tuần 11 | Review stack/MSP/Flash, tải xấu nhất, release candidate; soak và bảng số đo; hình schematic/ảnh lắp ráp | **Feature freeze (tự đặt khi đủ cổng)**; chỉ sửa lỗi sau mốc này |
| Tuần 12 | Regression bản chốt, hướng dẫn build/nạp/tái lập; video demo, biểu đồ kết quả, báo cáo giới hạn | Demo thử, tự rà soát tài liệu và repo sạch |
| Dự phòng | Xử lý lỗi còn lại, release/tag khi cả hai chấp thuận; chạy lại test bị ảnh hưởng, chuẩn bị bàn giao | **Chốt bản bàn giao**, không thêm hardware/tính năng |

## Điều chỉnh tải

Cuối mỗi tuần ghi giờ thực tế, blocker và việc chuyển sang tuần sau. Nếu chưa đạt cổng xe cơ bản (tuần 7), dùng thêm thời gian để ổn định xe và bỏ gyro-assisted turn hoặc biểu đồ nâng cao. Tính năng mở rộng chưa có kết quả ổn định thì loại khỏi demo chính.

## Bộ bàn giao

- Source build được và SHA/tag bản chốt; hướng dẫn tái lập.
- Schematic/pinout/BOM đã xác nhận, ảnh xe và các thay đổi phần cứng.
- Bảng ngưỡng đo được, log kiểm thử, kết quả STOP, sensor timeout, tilt và stack.
- Video demo thể hiện bình thường + một tình huống lỗi, không chỉ một lần chạy đẹp.
- Giới hạn kỹ thuật trình bày trung thực; số mô phỏng ghi rõ là mô phỏng.
