import os, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE))
from lib import *
os.makedirs(ROOT / "Images" / "Schematic", exist_ok=True)
W, H = 1800, 1560
s = Svg(W, H)
s.title("WIR-01 — Sơ đồ đấu nối (theo board_config.h)",
        "ĐỀ XUẤT, chưa đối chiếu board/module thật · [DO] = giả định cần đo · không thay cho schematic · rev A-draft")
# legend
lx = 1180
s.line([(lx, 30), (lx+50, 30)], "b"); s.text(lx+60, 30, "tín hiệu 3,3 V", 12, "start")
s.line([(lx+200, 30), (lx+250, 30)], "r"); s.text(lx+260, 30, "nguồn", 12, "start")
s.line([(lx+360, 30), (lx+410, 30)], "g"); s.text(lx+420, 30, "GND", 12, "start")
s.line([(lx, 54), (lx+50, 54)], "o", dash=True); s.text(lx+60, 54, "linh kiện ngoài cần thêm", 12, "start")

# MCU
mx0, mx1, my0, my1 = 700, 1100, 110, 1010
s.box(mx0, my0, mx1-mx0, my1-my0, "", fill="#eff6ff", stroke="#1e3a8a", sw=2.5)
s.text((mx0+mx1)/2, my0+24, "STM32F103C8T6 (Blue Pill)", 18, weight="bold")
s.text((mx0+mx1)/2, my0+48, "HSE 8 MHz → 72 MHz · SWD PA13/PA14", 12, color="#475569")
y0 = 150; dy = 66
L = [("PA1", "TRIG"), ("PA0", "ECHO (TIM2 IC)"), ("PB6", "I2C1 SCL"), ("PB7", "I2C1 SDA"),
     ("PA8", "BUTTON (EXTI8)"), ("PB12", "BUZZER"), ("PA9", "USART1 TX"), ("PA10", "USART1 RX"),
     ("PA13", "SWDIO"), ("PA14", "SWCLK"), ("PC13", "LED on-board")]
R = [("PA6", "PWM-L (TIM3 CH1)"), ("PA7", "PWM-R (TIM3 CH2)"), ("PB0", "AIN1"), ("PB1", "AIN2"),
     ("PB10", "BIN1"), ("PB11", "BIN2"), ("PB5", "STBY")]
for i, (p, n) in enumerate(L):
    y = y0 + dy*i + 40
    s.text(mx0+10, y, f"{p}", 13, "start", weight="bold"); s.text(mx0+62, y, n, 12, "start", "#334155")
for i, (p, n) in enumerate(R):
    y = y0 + dy*i + 40
    s.text(mx1-10, y, p, 13, "end", weight="bold"); s.text(mx1-62, y, n, 12, "end", "#334155")
def ly(i): return y0 + dy*i + 40
# bottom power pins
s.text(mx0+10, my1-62, "5V  ← +5V rail (DSN6000AUD)", 12, "start", C["pwr"])
s.text(mx0+10, my1-41, "3V3 → TB6612 VCC, MPU6050 VCC", 12, "start", C["pwr"])
s.text(mx0+10, my1-20, "GND ↔ GND chung", 12, "start", C["gnd"])

# HC-SR04
hx0, hx1 = 60, 360
s.box(hx0, ly(0)-34, hx1-hx0, ly(1)-ly(0)+68, "", fill="#f8fafc")
s.text((hx0+hx1)/2, ly(0)-18, "HC-SR04", 15, weight="bold")
s.text(hx1-10, ly(0), "TRIG", 12, "end"); s.text(hx1-10, ly(1), "ECHO", 12, "end")
s.text(hx0+10, ly(0), "VCC ← +5V", 12, "start", C["pwr"]); s.text(hx0+10, ly(1), "GND", 12, "start", C["gnd"])
s.line([(hx1, ly(0)), (mx0, ly(0))], "b")
# echo divider: ECHO -R1 10k- node -R2 20k- GND
nx = 560
s.line([(hx1, ly(1)), (440, ly(1))], "o")
s.box(440, ly(1)-12, 70, 24, "10 kΩ", fill="#fff7ed", stroke=C["warn"], size=11, r=4)
s.line([(510, ly(1)), (nx, ly(1))], "o", arrow=False)
s.line([(nx, ly(1)), (mx0, ly(1))], "b")
s.line([(nx, ly(1)), (nx, ly(1)+8)], "o", arrow=False)
s.box(nx-35, ly(1)+8, 70, 24, "20 kΩ", fill="#fff7ed", stroke=C["warn"], size=11, r=4)
s.line([(nx, ly(1)+32), (nx, ly(1)+40)], "g", arrow=False)
s.line([(nx-10, ly(1)+40), (nx+10, ly(1)+40)], "g", arrow=False, sw=3)
s.text(nx+34, ly(1)+40, "GND", 11, "start", C["gnd"])
s.text(nx+8, ly(1)-14, "≈3,3 V", 11, "start", C["sig"])
s.text(530, ly(0)-26, "Echo 5 V → 3,3 V bắt buộc\n(PA0 không giả định chịu 5 V)", 11, "middle", C["warn"])

# MPU6050
s.box(hx0, ly(2)-34, hx1-hx0, ly(3)-ly(2)+68, "", fill="#f8fafc")
s.text((hx0+hx1)/2, ly(2)-18, "MPU6050 (GY-521)", 15, weight="bold")
s.text(hx1-10, ly(2), "SCL", 12, "end"); s.text(hx1-10, ly(3), "SDA", 12, "end")
s.text(hx0+10, ly(2), "VCC ← 3V3", 12, "start", C["pwr"]); s.text(hx0+10, ly(3), "GND · AD0 → GND", 12, "start", C["gnd"])
s.line([(hx1, ly(2)), (mx0, ly(2))], "b", both=True); s.line([(hx1, ly(3)), (mx0, ly(3))], "b", both=True)
s.text(530, ly(2)-14, "0x68 (AD0 = GND) · I2C 100 kHz", 11, color="#334155")
s.text(530, ly(3)+20, "pull-up 4,7 kΩ → 3V3 nếu module không có sẵn [DO]", 11, color=C["warn"])

# button
s.box(hx0, ly(4)-26, hx1-hx0, 52, "", fill="#f8fafc")
s.text(hx0+10, ly(4), "Nút START/STOP", 14, "start", weight="bold"); s.text(hx1-10, ly(4)+0, "→ GND khi nhấn", 11, "end", C["gnd"])
s.line([(hx1+0, ly(4)), (mx0, ly(4))], "b")
s.text(530, ly(4)-16, "pull-up nội (firmware), active-low", 11, color="#334155")
# buzzer
s.box(hx0, ly(5)-26, hx1-hx0, 52, "", fill="#f8fafc")
s.text(hx0+10, ly(5), "Buzzer active + transistor", 14, "start", weight="bold")
s.line([(hx1, ly(5)), (mx0, ly(5))], "b")
s.text(530, ly(5)-16, "tầng kích NPN/PNP và mức active: [DO]", 11, color=C["warn"])
# UART
s.box(hx0, ly(6)-26, hx1-hx0, ly(7)-ly(6)+52, "", fill="#f8fafc")
s.text((hx0+hx1)/2, ly(6)-12, "USB-UART 3,3 V", 14, weight="bold")
s.text(hx1-10, ly(6)+12, "RX", 12, "end"); s.text(hx1-10, ly(7)+0, "TX", 12, "end")
s.text(hx0+10, ly(7), "GND chung", 12, "start", C["gnd"])
s.line([(mx0, ly(6)), (hx1, ly(6))], "b"); s.line([(hx1, ly(7)), (mx0, ly(7))], "b")
s.text(530, ly(6)-14, "115200 8N1", 11, color="#334155")
# SWD
s.box(hx0, ly(8)-26, hx1-hx0, ly(9)-ly(8)+52, "", fill="#f8fafc")
s.text((hx0+hx1)/2, ly(8)-12, "ST-Link V2 (SWD)", 14, weight="bold")
s.text(hx0+10, ly(9), "GND · 3V3 (hoặc tự cấp)", 12, "start", C["gnd"])
s.line([(hx1, ly(8)), (mx0, ly(8))], "b", both=True); s.line([(hx1, ly(9)), (mx0, ly(9))], "b", both=True)
# LED note
s.text(530, ly(10), "LED on-board, active-low: không cần dây ngoài", 12, color="#334155")

# TB6612
tx0, tx1 = 1440, 1740
s.box(tx0, ly(0)-34, tx1-tx0, ly(6)-ly(0)+68+130, "", fill="#f8fafc")
s.text((tx0+tx1)/2, ly(0)-18, "TB6612FNG (2 kênh)", 15, weight="bold")
for i, n in enumerate(["PWMA (trái)", "PWMB (phải)", "AIN1", "AIN2", "BIN1", "BIN2", "STBY"]):
    y = ly(i)
    s.text(tx0+10, y, n, 12, "start")
    s.line([(mx1, y), (tx0, y)], "b")
# STBY pull-down
sx = 1270
s.line([(sx, ly(6)), (sx, ly(6)+28)], "o", arrow=False)
s.box(sx-38, ly(6)+28, 76, 24, "10 kΩ", fill="#fff7ed", stroke=C["warn"], size=11, r=4)
s.line([(sx, ly(6)+52), (sx, ly(6)+70)], "g", arrow=False)
s.text(sx, ly(6)+82, "GND", 11, color=C["gnd"])
s.text(sx, ly(6)+104, "pull-down ngoài: firmware không\nbảo vệ được giai đoạn reset", 11, "middle", C["warn"])
# TB power + outputs
s.text(tx0+10, ly(6)+36, "VM ← +VBAT (4×AA ≈ 6 V, sau công tắc)", 11, "start", C["pwr"])
s.text(tx0+10, ly(6)+58, "VCC ← 3V3 · GND chung", 11, "start", C["pwr"])
s.text(tx0+10, ly(6)+80, "tụ gần VM theo datasheet", 11, "start", C["warn"])
# motors
ym = ly(6)+170
s.box(1400, ym, 160, 70, "Motor TT 1:48\ntrái (A)\nAO1 / AO2", size=12)
s.box(1620, ym, 160, 70, "Motor TT 1:48\nphải (B)\nBO1 / BO2", size=12)
s.line([(1480, ly(6)+130), (1480, ym)], "k"); s.line([(1700, ly(6)+130), (1700, ym)], "k")
s.text((tx0+tx1)/2, ym+92, "đảo 2 dây motor nếu bánh quay ngược — không sửa trong firmware", 11, color="#475569")

# power tree
py = 1130
s.text(30, py-20, "Đường nguồn (đề xuất, chưa lắp/đo)", 16, "start", weight="bold")
s.box(60, py, 200, 70, "4×AA kiềm LR6\nnối tiếp ≈ 6 V\n(mới có thể > 6 V)", fill="#fee2e2", stroke=C["pwr"], size=12)
s.box(330, py, 150, 70, "Công tắc\nhộp pin", fill="#fee2e2", stroke=C["pwr"], size=12)
s.box(560, py-70, 220, 70, "VM của TB6612\n→ 2 motor TT\n(dải 3–9 V đúng mẫu)", fill="#fee2e2", stroke=C["pwr"], size=12)
s.box(560, py+30, 240, 80, "DSN6000AUD buck-boost\nchỉnh & đo = 5,0 V TRƯỚC\nkhi nối board", fill="#fff7ed", stroke=C["warn"], size=12)
s.box(900, py+30, 200, 80, "Rail +5V\n→ Blue Pill 5V\n→ HC-SR04 VCC", fill="#fee2e2", stroke=C["pwr"], size=12)
s.box(1180, py+30, 240, 80, "Regulator 3V3 trên Blue Pill\n→ TB6612 VCC, MPU6050 VCC\n(nếu module cho phép)", fill="#fee2e2", stroke=C["pwr"], size=12)
s.line([(260, py+35), (330, py+35)], "r")
s.line([(480, py+35), (520, py+35), (520, py-35), (560, py-35)], "r")
s.line([(520, py+35), (520, py+70), (560, py+70)], "r")
s.line([(800, py+70), (900, py+70)], "r")
s.line([(1100, py+70), (1180, py+70)], "r")
s.box(60, py+150, 1360, 60, "Mọi GND nối chung (pin, DSN6000AUD, Blue Pill, TB6612, HC-SR04, MPU6050, USB-UART, ST-Link). "
      "KHÔNG cấp điện áp pin thô vào chân 5V/3V3 của STM32; KHÔNG lấy 5 V logic nuôi motor.", fill="#f1f5f9", size=12, dash=True)

# status table
ty = 1420
s.text(30, ty, "Trạng thái xác nhận", 14, "start", weight="bold")
s.text(30, ty+26, "• Pinout lấy từ Firmware/Config/board_config.h ([DO]); chưa đối chiếu với board và dây thật.   "
       "• Chưa xác nhận: nguồn/pin/ổn áp đã mua, dòng motor, cầu chia áp Echo, tầng buzzer, AD0 và pull-up I2C.", 12, "start", "#334155")
s.text(30, ty+48, "• Đã chứng minh: nạp flash qua OpenOCD (Verified OK). Chưa có phép đo điện áp/dòng nào. Cập nhật bảng WIR-01 trong About/SYSTEM_DIAGRAMS.md khi đã kiểm tra.", 12, "start", "#334155")
open(ROOT / "Images" / "Schematic" / "wiring-diagram.svg", "w").write(s.end())
print("wiring ok")
