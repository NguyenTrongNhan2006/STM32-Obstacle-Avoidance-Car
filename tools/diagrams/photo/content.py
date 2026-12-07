"""Text content for tab 5 / standalone photo wiring page. Single source for both."""
import json, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import layout

F, S, A, U = "Fact", "Suy luận", "Giả định [DO]", "Chưa kiểm chứng"

RISKS = [
 ("R1", "Buzzer MH-FMD kích mức THẤP (PCB in 低电平触发), nhưng firmware truyền active_high=true (robot_car.c) và gpio.c khởi tạo PB12 = RESET → buzzer kêu liên tục từ lúc init. Chưa sửa code: chờ Nhân đồng ý (đổi active_high=false + PB12 khởi tạo SET + test host).", F),
 ("R2", "Buck-boost XL6009E1: điện áp OUT lúc xuất xưởng chưa biết, và pad OUT+ không có nhãn trong ảnh. Chỉnh trimpot cho OUT = 5.0 V bằng đồng hồ (bước 6) TRƯỚC khi nối Blue Pill / HC-SR04.", F),
 ("R3", "Echo của HC-SR04 ra mức 5 V, PA0 không chịu 5 V (không phải chân FT) → phải có cầu chia R1 10k / R2 20k (≈3.33 V). Cắm thẳng có thể hỏng chân.", F),
 ("R4", "KHÔNG nối 5V/3V3 của CP2102 và chân 3.3V của ST-Link khi xe đang chạy nguồn buck: hai nguồn sẽ đấu nhau. Chỉ nối GND + tín hiệu.", S),
 ("R5", "Hộp pin 4×AA: công tắc, loại cell và cực tính giắc DC chưa biết → VBAT ≈ 4.8 V (NiMH) đến 6.4 V (alkaline mới). Đo cực tính giắc trước bước 1.", U),
 ("R6", "Thứ tự chân TB6612 trên ảnh: AIN2 nằm TRÊN AIN1, BO2 nằm trên BO1 (không theo số thứ tự) → dễ cắm nhầm chiều.", F),
 ("R7", "Jumper BOOT0 phải ở 0: nếu BOOT0 = 1, chip boot vào bootloader hệ thống và firmware không chạy.", F),
 ("R8", "STBY cần điện trở kéo xuống 10k: khi MCU reset hoặc đang nạp, GPIO ở trạng thái input thả nổi → motor phải ở standby. Giá trị 10k là giả định.", S),
 ("R9", "Ảnh không thấy chân nút nhấn. Nút 4 chân có 2 cặp chân nối sẵn với nhau → dùng 2 chân CHÉO nhau và kiểm bằng đồng hồ.", S),
 ("R10", "Nối đất hình sao: dòng motor đi từ GND của TB6612 thẳng về S, không đi chung dây GND logic của Blue Pill.", "Thiết kế"),
 ("R11", "OLED SSD1306 là module SPI (chữ in trên màn: 128 x 64 SPI), chân SDA ở đây là MOSI chứ không phải I2C. Chân CS chưa rõ module có tự nối GND không → nối ra GND. Dải điện áp VDD của module không có trong ảnh → cấp 3V3. Chưa chạy chuỗi khởi tạo trên màn thật.", U),
]

STEPS = [
 # n, phase, from, to, net, note
 (0, "Chuẩn bị", "Jumper BOOT0 / BOOT1", "cả hai = 0", "—", "Chưa cắm pin. Nhấc bánh xe khỏi mặt đất."),
 (1, "Nguồn", "Giắc đực hộp pin", "Giắc DC cái (chưa có ảnh)", "VBAT", "Đo cực tính trước khi cắm (R5)."),
 (2, "Nguồn", "Giắc DC cái +", "Công tắc (chưa có ảnh)", "VBAT", ""),
 (3, "Nguồn", "Công tắc", "Buck IN+", "VBAT", "Dây to, ngắn."),
 (4, "Nguồn", "Giắc DC cái −", "S (điểm sao)", "GND", ""),
 (5, "Nguồn", "Buck IN−", "S", "GND", ""),
 (6, "Đo", "Bật công tắc", "Chỉnh trimpot: OUT = 5.0 V", "—", "Đo bằng đồng hồ, chưa nối tải. Tắt công tắc sau khi chỉnh. [DO]"),
 (7, "Nguồn", "Buck OUT+ (pad không nhãn)", "Blue Pill 5V + HC-SR04 Vcc", "5V", "Đọc nhãn OUT+ trên board thật."),
 (8, "Nguồn", "Blue Pill G (cột phải)", "Bus GND logic → S", "GND", ""),
 (9, "Đo", "Bật công tắc", "Đo 5V và 3.3 trên Blue Pill", "—", "LED PWR sáng; 3.3 nằm trong 3.0–3.6 V. Tắt công tắc."),
 (10, "Cảm biến", "HC-SR04 GND", "Bus GND logic", "GND", ""),
 (11, "Nguồn", "Blue Pill 3.3 (cột phải)", "Bus 3V3 → TB6612 VCC", "3V3", "VCC là nguồn logic của TB6612."),
 (12, "Cảm biến", "Bus 3V3", "GY-521 VCC", "3V3", ""),
 (13, "Cảm biến", "Bus GND", "GY-521 GND", "GND", ""),
 (14, "Cảm biến", "PB6", "GY-521 SCL", "SCL", "I2C1 100 kHz, địa chỉ 0x68."),
 (15, "Cảm biến", "PB7", "GY-521 SDA", "SDA", "XDA/XCL/AD0/INT để trống."),
 (16, "Cảm biến", "PA1", "HC-SR04 Trig", "TRIG", "Mức 3.3 V: chưa kiểm chứng đủ ngưỡng với module này."),
 (17, "Cảm biến", "HC-SR04 Echo → R1 10k → PA0", "R2 20k: PA0 → GND", "ECHO", "Bắt buộc (R3)."),
 (18, "Đo", "Không cấp nguồn", "Đo R giữa Echo và PA0 ≈ 10k, PA0–GND ≈ 20k", "—", "Kiểm cầu chia trước khi bật nguồn."),
 (19, "Motor", "TB6612 GND (cạnh VM)", "S", "GND", "Dây to: đường về của dòng motor."),
 (20, "Motor", "PB5", "TB6612 STBY + 10k xuống GND", "STBY", "Kéo xuống khi reset (R8)."),
 (21, "Motor", "PA6 (TIM3_CH1)", "PWMA", "PWMA", ""),
 (22, "Motor", "PB0", "AIN1", "AIN1", "AIN1 nằm DƯỚI AIN2 (R6)."),
 (23, "Motor", "PB1", "AIN2", "AIN2", ""),
 (24, "Motor", "PA7 (TIM3_CH2)", "PWMB", "PWMB", ""),
 (25, "Motor", "PB10", "BIN1", "BIN1", ""),
 (26, "Motor", "PB11", "BIN2", "BIN2", ""),
 (27, "Motor", "VBAT (nhánh sau công tắc)", "TB6612 VM", "VBAT", "Nối phần nguồn motor SAU CÙNG."),
 (28, "Motor", "BO1", "Motor phải (B), cực 1", "MB", "Bánh quay ngược → đảo 2 dây motor. [DO]"),
 (29, "Motor", "BO2", "Motor phải (B), cực 2", "MB", ""),
 (30, "Motor", "AO2", "Motor trái (A), cực 1", "MA", ""),
 (31, "Motor", "AO1", "Motor trái (A), cực 2", "MA", ""),
 (32, "HMI", "PA8", "Nút: chân 1", "BTN", "Kéo lên nội, tích cực mức thấp."),
 (33, "HMI", "Bus GND (nhánh dưới)", "Nút chân 2 (chéo) + buzzer GND", "GND", "Chân nút không thấy trong ảnh (R9)."),
 (34, "HMI", "Bus 3V3", "Buzzer VCC", "3V3", "Cấp 3V3 thay vì 5 V (suy luận: tầng PNP)."),
 (35, "Đo", "Firmware", "Sửa R1 trước khi cắm I/O buzzer", "—", "Nếu chưa sửa, buzzer kêu liên tục."),
 (36, "HMI", "PB12", "Buzzer I/O", "BUZ", ""),
 (37, "Debug", "CP2102 TXD", "PA10 (USART1_RX)", "RX", "Đọc lại nhãn trên board thật."),
 (38, "Debug", "PA9 (USART1_TX)", "CP2102 RXD", "TX", "115200 8N1."),
 (39, "Debug", "CP2102 GND", "Bus GND", "GND", "+5V / 3V3 / DTR để trống (R4)."),
 (40, "Debug", "ST-Link GND", "SWD GND", "GND", "Chưa có ảnh ST-Link: đọc nhãn trên vỏ."),
 (41, "Debug", "ST-Link SWCLK", "SWD DCLK (PA14)", "SWCLK", ""),
 (42, "Debug", "ST-Link SWDIO", "SWD DIO (PA13)", "SWDIO", "Chân 3.3V để trống (R4)."),
 (43, "OLED", "Bus GND (nhánh buzzer)", "OLED GND", "GND", "Chân GND nằm ngoài cùng bên phải khi ảnh xoay 180°."),
 (44, "OLED", "Bus 3V3 (nhánh buzzer)", "OLED VDD", "3V3", "Cấp 3V3; dải điện áp module chưa kiểm chứng (R11)."),
 (45, "OLED", "PB13 (SPI2_SCK)", "OLED SCK", "OSCK", "SPI mode 0, 4.5 MHz [DO]."),
 (46, "OLED", "PB15 (SPI2_MOSI)", "OLED SDA", "OMOSI", "SDA trên module SPI là MOSI (dữ liệu), không phải I2C."),
 (47, "OLED", "PB14", "OLED DC", "ODC", "DC thấp = lệnh, cao = dữ liệu hiển thị."),
 (48, "OLED", "PB9", "OLED RES", "ORES", "Firmware kéo RES thấp 10 ms rồi nhả khi khởi tạo [DO]."),
 (49, "OLED", "Bus GND", "OLED CS", "GND", "CS nối GND; firmware không có chân CS."),
 (50, "Đo", "Kiểm tra cuối", "Bánh nhấc khỏi mặt đất, bật công tắc", "—", "Motor đứng yên tới khi firmware cho chạy; nhấn nút → dừng. OLED sáng chỉ cho biết HMI hoạt động, không chứng minh safety."),
]

STM32 = [
 ("SWD", "PA13 = SWDIO, PA14 = SWCLK. Source dự án không ghi AFIO SWJ/remap, nên SWD giữ trạng thái mặc định sau reset (bật).", F, "grep source + RM0008 (SWJ_CFG reset)"),
 ("BOOT0 / BOOT1", "BOOT0 = 0 → boot từ Flash. BOOT1 (PB2) không quan trọng khi BOOT0 = 0; dự án không dùng PB2.", F, "RM0008 §3.4"),
 ("Chân FT (chịu 5 V)", "Tín hiệu duy nhất cao hơn 3.3 V là Echo 5 V. PA0 không phải FT → cầu chia. Các tín hiệu khác đều 3.3 V.", F, "Datasheet STM32F103x8, bảng pin"),
 ("PC13–PC15", "Chỉ sink dòng nhỏ, ≤ 2 MHz, không dùng làm nguồn dòng. PC13 chỉ lái LED onboard (sink); PC14/PC15 không dùng.", F, "Datasheet, ghi chú bảng pin"),
 ("PA11 / PA12", "Trên Blue Pill nối với cổng micro-USB (D−/D+). Dự án không dùng → để trống.", S, "Sơ đồ Blue Pill phổ biến; board này chưa có schematic"),
 ("AF của PWM / ngoại vi", "TIM3_CH1 = PA6, TIM3_CH2 = PA7 (không remap); TIM2_CH1 = PA0 (input capture Echo); I2C1 = PB6/PB7; USART1 = PA9/PA10; SPI2 = PB13 (SCK) / PB15 (MOSI), không remap.", F, "Datasheet AF mặc định + board_config.h"),
 ("OLED qua SPI2", "PB14 (cũng là MISO của SPI2, không dùng) làm DC; PB9 làm RES; PB12 là NSS của SPI2 nhưng dự án dùng NSS mềm và PB12 là buzzer → SPI2 không chạm PB12. SPI2 nằm trên APB1 (36 MHz), /8 = 4.5 MHz.", F, "board_config.h, spi_oled.c, main.c (APB1 = HCLK/2)"),
 ("Trig 3.3 V", "HC-SR04 cấp 5 V nhận Trig 3.3 V: thường chạy nhưng chưa đo với module này.", U, "measurement/hcsr04.md"),
]

SAFETY = [
 ("Reset / đang nạp", "GPIO ở trạng thái input thả nổi → điện trở 10k kéo STBY xuống → TB6612 standby, motor tắt.", S, "RM0008 trạng thái reset; chưa đo trên xe"),
 ("Init firmware", "gpio.c ghi STBY = RESET trước khi cấu hình output.", F, "gpio.c"),
 ("Dừng khẩn", "Đường khẩn cấp chỉ kéo STBY xuống thấp. Thời gian STOP→STBY: chưa đo.", U, "measurement/safety_latency.md"),
 ("Nút nhấn", "PA8 kéo lên nội, tích cực mức thấp, EXTI8, priority 5.", F, "board_config.h, main.c"),
 ("OLED lỗi / không cắm", "Lỗi SPI OLED chỉ tăng bộ đếm lỗi trong ssd1306 và thử khởi tạo lại sau 1 s; không đi vào safety, FSM hay motor. Khoảng thời gian tHmi bị giữ mỗi nhịp khi OLED lỗi chưa đo.", S, "Code + host test test_ssd1306; chưa chạy trên board"),
 ("Buzzer khi reset", "PB12 thả nổi: module kích mức thấp có thể kêu hoặc không. Sau init (code hiện tại) buzzer kêu liên tục (R1).", U, "buzzer.c + ảnh PCB"),
 ("Mất 5 V logic, VBAT vẫn còn", "Hành vi của TB6612 khi mất VCC nhưng VM vẫn còn: chưa kiểm chứng. Tắt công tắc chính ngắt cả hai.", U, "Cần đọc datasheet TB6612FNG + đo"),
 ("Thử lần đầu", "Nhấc bánh khỏi mặt đất, cắm VM (bước 27) sau cùng, tay sẵn trên công tắc.", "Quy trình", "—"),
]

CONF = [
 (F, "Chân firmware (PA6/PA7/PB0/PB1/PB10/PB11/PB5/PA0/PA1/PB6/PB7/PA8/PB12/PA9/PA10/PB13/PB14/PB15/PB9)", "Config/board_config.h"),
 (F, "Màn hình là SSD1306 128 x 64 giao tiếp SPI; nhãn chân GND VDD SCK SDA RES DC CS", "chữ in trên màn và PCB trong ảnh"),
 (F, "Toạ độ chân trên mỗi ảnh: đo pixel bằng lưới, dây kết thúc tại toạ độ đó", "ảnh gốc + grid.py"),
 (F, "Nhãn chân TB6612 / GY-521 / HC-SR04 / CP2102 / buzzer", "chữ in trên PCB trong ảnh"),
 (F, "Buzzer kích mức thấp (低电平触发)", "chữ in trên PCB buzzer"),
 (F, "Chip buck in XL6009E1; nhãn IN+ / IN− / OUT−", "chữ in trên PCB buck"),
 (F, "PA0 không FT; AF mặc định TIM3/TIM2/I2C1/USART1", "datasheet STM32F103x8"),
 (S, "Buck là SEPIC buck-boost (2 cuộn cảm; Nhân xác nhận tên DSN6000AUD)", "ảnh"),
 (S, "Pad còn lại là OUT+", "3 pad kia có nhãn"),
 (S, "Buzzer VCC dùng 3V3 (tầng PNP; 5 V + logic 3.3 V có thể không tắt được)", "ảnh: transistor SOT-23"),
 (S, "Dùng 2 chân chéo của nút 4 chân", "cấu tạo nút tact phổ biến"),
 (S, "PA11/PA12 nối USB trên Blue Pill", "board phổ biến"),
 (A, "VBAT 4.8–6.4 V theo loại cell", "chưa đo"),
 (A, "OLED: chuỗi khởi tạo chuẩn, SPI mode 0 4.5 MHz, VDD 3V3 chạy được", "chưa chạy trên màn thật"),
 (A, "R1 10k / R2 20k, STBY kéo xuống 10k", "giá trị thiết kế"),
 (A, "Motor TT chạy 3–6 V; motor trái = A, phải = B; chiều quay", "chưa đo"),
 (U, "Giắc DC, công tắc, cực tính; pinout ST-Link", "chưa có ảnh"),
 (U, "Chân CS của module OLED có tự nối GND không", "ảnh không cho biết"),
 (U, "Hướng RXD/TXD của CP2102 trên board thật", "ảnh nghiêng, chữ nhỏ"),
 (U, "Trig 3.3 V đủ ngưỡng cho HC-SR04", "chưa đo"),
 (U, "GY-521 AD0 có điện trở kéo xuống → địa chỉ 0x68", "chưa đo bằng I2C scan"),
 (U, "Thời gian STOP→STBY, stack HWM", "chưa đo trên board"),
]

PHOTOS = [
 ("Blue Pill", "bluepill_pinout.png (ảnh pinout Nhân gửi)"), ("HC-SR04", "hcsr04.jpg"), ("GY-521", "gy521.jpg"), ("TB6612FNG", "tb6612.webp — board bên phải, xoay 90°"),
 ("Hộp pin 4×AA", "battery_4xAA.jpg"), ("Buzzer MH-FMD", "buzzer_mhfmd.jpg"), ("Nút nhấn", "button.jpg"), ("CP2102", "cp2102.jpg"),
 ("OLED 0.96\" SSD1306 SPI", "oled_ssd1306_spi.png (xoay 180° cho hàng chân quay xuống)"), ("Motor vàng TT", "motor_tt.jpg (tag HSHOP giữ nguyên)"), ("Buck-boost XL6009E1", "buck_xl6009.jpg"),
 ("ST-Link V2, giắc DC cái, công tắc, điện trở", "chưa có ảnh → khối nét đứt"),
]

def dump():
    nets = [{"id": k, "label": v[0], "color": v[1], "group": v[2]} for k, v in layout.NETS.items()]
    d = dict(risks=RISKS, steps=STEPS, stm32=STM32, safety=SAFETY, conf=CONF, photos=PHOTOS, nets=nets,
             crossings=layout.audit()[0])
    json.dump(d, open(layout.BUILD / "tab5.json", "w"), ensure_ascii=False, indent=0)
    svg = layout.build()
    open(layout.BUILD / "photo_svg.js", "w").write("export default " + json.dumps(svg) + ";\n")
    return d, svg

if __name__ == "__main__":
    d, svg = dump()
    print("ok: build/tab5.json, build/photo_svg.js")
    used = {w["step"] for w in layout.WIRES}
    listed = {s[0] for s in STEPS}
    print("wire steps not in table:", sorted(used - listed))
    print("table wire-steps without wire:", sorted(s[0] for s in STEPS if s[4] != "—" and s[0] not in used))
    for s in STEPS:
        if s[4] != "—":
            nets = {w["net"] for w in layout.WIRES if w["step"] == s[0]}
            if s[4] not in nets: print("net mismatch step", s[0], s[4], nets)
