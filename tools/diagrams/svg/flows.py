import os, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE))
from lib import *
OUT = str(ROOT / "Images" / "Flowchart")
os.makedirs(OUT, exist_ok=True)
SRC = "Nguồn: Firmware/Core/Src/main.c, App/Src/*.c. Chu kỳ là [DO], chưa đo trên board."
def save(name, svg): open(f"{OUT}/{name}.svg", "w").write(svg)

save("boot-flowchart", flow("FLW-01 — Boot và khởi tạo FreeRTOS", "main() trong Core/Src/main.c; thứ tự đúng như trong code", [
 ("start", "Reset"),
 ("proc", "HAL_Init(); NVIC priority grouping 4", "SysTick wrapper: HAL tick tăng trước/sau scheduler"),
 ("proc", "gpio_init()", "STBY kéo thấp NGAY ĐẦU TIÊN:\ntreo trong init vẫn để motor ở standby"),
 ("proc", "SystemClock_Config()", "HSE 8 MHz × 9 → SYSCLK 72 MHz\nconfigASSERT(SystemCoreClock == 72 MHz)"),
 ("proc", "timebase_init() · uart_debug_init()", "TIM2 capture (owner: timebase)\nUSART1 115200, writer duy nhất"),
 ("proc", "i2c_init() · exti_init()", "I2C1 100 kHz chỉ cấu hình ngoại vi + giải phóng bus;\nMPU6050 chưa nối KHÔNG làm assert fail"),
 ("proc", "robot_car_init()", "safety_init (egSafety = STOP|SENSOR_FAULT),\nsensor_manager_init, FSM init, LED, buzzer,\nmotor_init → enter_safe_state"),
 ("proc", "watchdog_init()", "SAU CÙNG trước khi tạo task: chạy rồi không tắt được"),
 ("proc", "uart_log(\"boot…\") · reset_by_wdg="),
 ("proc", "xTaskCreateStatic × 4", "tSafety P4 · tSensor P2 · tDecision P1 · tHmi P0\nconfigUSE_TIMERS 0: không có timer task"),
 ("end", "vTaskStartScheduler()"),
], notes=SRC))

save("task-safety", flow("FLW-02A — tSafety (P4, 10 ms)", "safety_update() trong App/Src/safety_monitor.c", [
 ("start", "tSafety — mỗi 10 ms"),
 ("dec", "Đã qua cửa sổ 100 ms\nkể từ lần giám sát trước?", "supervise_tasks(): đọc VÀ xóa egAlive nguyên tử", "Có"),
 ("dec", "Cả tSensor và tDecision\nđã check-in?", "Có → watchdog_refresh() (chỗ DUY NHẤT refresh IWDG)\nKhông → gpio_emergency_stop() + set TASK_FAULT", "—"),
 ("proc", "Lấy snapshot range + IMU (peek)", "sensor_manager_get_latest()"),
 ("proc", "range_ok / imu_ok = status OK và tuổi ≤ 200 ms", "Thiếu/NOT_READY/stale = bằng chứng LỖI,\nkhông bao giờ là bằng chứng khỏe"),
 ("dec", "range hoặc IMU không ok?", "Có → set SENSOR_FAULT (bit chốt, không tự xóa)\nKhông → không làm gì", "—"),
 ("dec", "IMU ok nhưng không thẳng đứng?", "cos²(tilt) = az²/(ax²+ay²+az²) < 3/4\n(≈ 30°, [DO]) → set TILT_FAULT (bit chốt)", "—"),
 ("dec", "Cạnh lên của nút (debounce 25 ms)?", "Có đang inhibit → rearm: chỉ xóa bit ĐÃ CHỨNG MINH hết lỗi\nKhông inhibit → set STOP", "—"),
 ("dec", "SAFETY_INHIBIT_MASK ≠ 0?", "Có → gpio_emergency_stop() (STBY thấp), không cần\ntDecision nhìn thấy STOP\nKhông → để tDecision điều khiển", "—"),
 ("loop", "xTaskDelayUntil(10 ms)"),
], notes=SRC))

save("task-sensor", flow("FLW-02B — tSensor (P2, 10 ms)", "sensor_manager_update() trong App/Src/sensor_manager.c; producer DUY NHẤT của hai mailbox", [
 ("start", "tSensor — mỗi 10 ms"),
 ("dec", "ultrasonic_read() = STATUS_OK\n(đã có kết luận, kể cả mất echo)?", "Có → lọc rồi publish (cả mẫu TIMEOUT/ERROR:\nmailbox đứng yên sẽ thành STALE)\nKhông → bỏ qua, sang ultrasonic_request()", "Có"),
 ("proc", "range_filter_apply()", "'Gần' (< D_CLEAR 350 mm): nhận ngay\n'Thoáng': cần 3 mẫu OK liên tiếp [DO]\nMẫu không OK đi thẳng qua, cắt chuỗi xác nhận"),
 ("proc", "xQueueOverwrite(qRangeMailbox)", "bản copy: value + unit + timestamp (lúc chụp) + status"),
 ("proc", "ultrasonic_request()", "Trigger đo kế tiếp nếu đã đến hạn (range 60 ms)"),
 ("dec", "Đã qua 10 ms kể từ lần lấy mẫu IMU?", "Không → bỏ qua cả nhánh IMU, sang check-in"),
 ("dec", "MPU6050 đã init nhưng chưa hiệu chuẩn?", "Có → 1 mẫu hiệu chuẩn gyro (64 mẫu, ≥ 0,64 s)\nrồi thoát; chưa publish SAMPLE_OK\nKhông → đọc IMU bên dưới"),
 ("dec", "mpu6050_read() = STATUS_OK?", "Có → xQueueOverwrite(qImuMailbox)\nKhông → mailbox giữ mẫu cũ (sẽ stale → SENSOR_FAULT);\nthử mpu6050_init() lại mỗi 500 ms", "—"),
 ("proc", "safety_check_in(ALIVE_BIT_SENSOR)", "Check-in SAU khi xong việc, không phải khi vào hàm"),
 ("loop", "xTaskDelayUntil(10 ms)"),
], notes=SRC))

save("task-decision", flow("FLW-02C — tDecision (P1, 20 ms)", "robot_car_update() trong App/Src/robot_car.c", [
 ("start", "tDecision — mỗi 20 ms"),
 ("proc", "safe_now = safety_is_clear_to_run()", None),
 ("dec", "Cạnh lên của safe_now\nvà FSM đang FAULT?", "Có → obstacle_avoidance_init()\n(đường DUY NHẤT thoát FAULT: rearm có chủ đích)\nKhông → giữ nguyên"),
 ("dec", "sensor_manager_get_latest() OK?", "Có → chạy FSM bên dưới\nKhông → request giữ MOTOR_STOP, không dùng lại lệnh cũ,\nvẫn đi tiếp tới LED/còi/motor_apply"),
 ("proc", "obstacle_avoidance_update(input)", "input = { range, imu, safety_clear, now_ms }\nFSM không gọi safety/RTOS bên trong\nxem Images/FSM/fsm-car"),
 ("proc", "status_led_set() · buzzer_set()", "Chỉ ghi ý định; tHmi mới chạm chân còi"),
 ("proc", "motor_apply(request, speed)", "Điểm ra lệnh motor DUY NHẤT, đúng 1 lần mỗi vòng.\nKiểm tra lại predicate safety; plan (guard 60 ms + slew)\n→ drive() → raise_stby qua safety (critical section)"),
 ("proc", "safety_check_in(ALIVE_BIT_DECISION)", None),
 ("loop", "xTaskDelayUntil(20 ms)"),
], notes=SRC))

save("task-hmi", flow("FLW-02D — tHmi (P0, 100 ms) = log UART + buzzer", "task_hmi() trong Core/Src/main.c (gộp từ tLog + tBuzzer)", [
 ("start", "tHmi — mỗi 100 ms"),
 ("proc", "buzzer_update(now_ms)", "Chạy TRƯỚC: ngắn, không block; đẩy mẫu còi\ntheo deadline (bước là bội của 100 ms)"),
 ("proc", "bits = egSafety (đọc)", None),
 ("dec", "bits đổi so với lần in trước\nhoặc đã ≥ 1 s?", "Có → in log bên dưới\nKhông → bỏ qua log, chỉ chờ"),
 ("proc", "uart_log: safety= · range_st= · imu_st=", "range_mm/range_age_ms chỉ in khi SAMPLE_OK;\nyaw_dps/tilt_fault chỉ in khi IMU OK"),
 ("proc", "uart_log: motor_st= (0 = OK, 3 = đường safety đã cắt)", "UART là busy-wait, tối đa 20 ms mỗi lần gọi:\nUART kẹt có thể làm trễ bước còi (ước lượng, chưa đo)"),
 ("loop", "xTaskDelayUntil(100 ms)"),
], notes=SRC + " tHmi không nằm trong ALIVE mask."))
print("flows ok")
