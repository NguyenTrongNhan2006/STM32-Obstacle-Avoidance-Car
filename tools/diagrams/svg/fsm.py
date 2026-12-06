import os, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE))
from lib import *
OUT = str(ROOT / "Images" / "FSM")
os.makedirs(OUT, exist_ok=True)

# ---------- FSM-01 car ----------
s = Svg(1640, 960)
s.title("FSM-01 — Xe / obstacle_avoidance (7 state)", "App/Src/obstacle_avoidance.c · được robot_car_update() gọi từ tDecision mỗi 20 ms · ngưỡng là [DO]")
s.box(30, 80, 1580, 84, "Guard toàn cục — đánh giá TRƯỚC switch, thắng mọi guard khác:\n"
      "G9: range không hợp lệ (status ≠ OK hoặc tuổi > 200 ms), state ≠ IDLE/FAULT → FAULT (ở IDLE: chỉ đứng yên, không fault)\n"
      "G10: safety_clear = false, state ≠ IDLE → IDLE · FAULT là chốt: chỉ rời bằng rearm có chủ đích (robot_car init lại FSM, G11)",
      fill=C["note"], dash=True, size=12)
def st(x, y, w, h, t, fill=None):
    s.box(x, y, w, h, t, fill=fill or C["blue"], size=13, r=14, weight="bold", sw=2)
IDLE = (80, 260, 220, 90); FWD = (480, 260, 240, 90); STOP = (900, 260, 220, 90)
TURN = (1240, 260, 260, 110); CHK = (1240, 560, 260, 100); FLT = (870, 800, 260, 90)
st(*IDLE, "CAR_IDLE\nrequest = STOP", C["good"]); st(*FWD, "CAR_FORWARD\nrequest = FORWARD"); st(*STOP, "CAR_STOP\nrequest = STOP")
st(*TURN, "CAR_TURN_LEFT | TURN_RIGHT\n(luân phiên theo attempts)\nrequest = TURN_*"); st(*CHK, "CAR_CHECK\nrequest = STOP\nchỉ nhận mẫu SAU khi vào state")
st(*FLT, "CAR_FAULT\nrequest = STOP · chốt", C["fault"])
s.o.append(f'<circle cx="40" cy="305" r="8" fill="{C["edge"]}"/>'); s.line([(48, 305), (80, 305)])
s.line([(300, 305), (480, 305)]); s.label(390, 284, "G1: range ≥ 350 mm", 11); s.text(390, 328, "attempts = 0", 10, color="#475569")
s.line([(720, 305), (900, 305)]); s.label(810, 284, "G2: range ≤ 250 mm", 11)
# stop <-> turn
s.line([(1120, 285), (1240, 285)]); s.label(1180, 262, "G3a/b", 11); s.text(1180, 246, "attempts++ (lẻ=trái, chẵn=phải)", 10, color="#475569")
s.line([(1240, 345), (1120, 345)], "o"); s.label(1180, 366, "G5b: quá 1000 ms\nchưa đủ góc", 11)
# turn -> check, check -> turn
s.line([(1330, 370), (1330, 560)]); s.label(1330, 440, "G5: yaw ≥ 90°\n(gyro Z, IMU OK)", 11)
s.line([(1440, 560), (1440, 370)]); s.label(1440, 500, "G7: mẫu mới,\nchưa thoáng,\ncòn lượt", 11)
# check -> forward
s.line([(1240, 610), (600, 610), (600, 350)]); s.label(900, 590, "G6: mẫu MỚI và range ≥ 350 mm → attempts = 0", 11)
# stop -> fault G4
s.line([(1010, 350), (1010, 800)], "r"); s.label(1010, 700, "G4: attempts ≥ 3", 11)
# check -> fault G8
s.line([(1330, 660), (1330, 845), (1130, 845)], "r"); s.label(1330, 770, "G8: mẫu mới, chưa thoáng,\nhết lượt (attempts ≥ 3)", 11)
# turn -> fault G5c
s.line([(1500, 315), (1530, 315), (1530, 880), (1130, 880), ], "r"); s.label(1530, 600, "G5c:\nmất IMU\nkhi đang quay", 11)
# fault -> idle G11
s.line([(870, 845), (190, 845), (190, 350)], "g"); s.label(500, 825, "G11: rearm có chủ đích (nút + safety clear) → init FSM", 11)
s.text(30, 935, "Quay luôn closed-loop theo yaw gyro Z (hệ số 131 LSB/dps, một nguồn ở mpu6050_scale.h); KHÔNG còn nhánh quay open-loop. "
       "Timeout quay = lần thử thất bại, tính vào ngân sách MAX_AVOIDANCE_ATTEMPTS = 3.", 11, "start", "#475569")
open(f"{OUT}/fsm-car.svg", "w").write(s.end())

# ---------- FSM-02 safety ----------
s = Svg(1500, 860)
s.title("FSM-02 — Safety / STOP / rearm", "App/Src/safety_monitor.c · chạy trong tSafety mỗi 10 ms · trạng thái nằm trong egSafety (bit chốt) và egAlive")
s.box(60, 130, 380, 140, "INHIBITED\n≥ 1 bit trong SAFETY_INHIBIT_MASK\nSTBY bị kéo thấp mỗi vòng tSafety\n(robot_car/motor_apply bị từ chối)", fill=C["fault"], size=13, weight="bold", sw=2.5, r=16)
s.box(860, 130, 380, 140, "CLEAR_TO_RUN\negSafety = 0\nmotor_apply được phép;\nSTBY chỉ nâng qua safety_raise_stby_if_clear()", fill=C["good"], size=13, weight="bold", sw=2.5, r=16)
s.o.append(f'<circle cx="30" cy="200" r="8" fill="{C["edge"]}"/>'); s.line([(38, 200), (60, 200)])
s.text(30, 290, "boot: STOP | SENSOR_FAULT", 11, "start", "#475569")
s.line([(440, 170), (860, 170)], "k"); s.label(650, 130, "Nút (cạnh lên, debounce 25 ms) khi đang inhibit:\nchỉ xóa bit ĐÃ CHỨNG MINH hết lỗi — cần xóa HẾT", 11)
s.line([(860, 240), (440, 240)], "r"); s.label(650, 290, "Đặt bit chốt (bất kỳ):\nSTOP · SENSOR_FAULT · TILT_FAULT · TASK_FAULT", 11)
s.box(60, 360, 1180, 250, "", fill="#f8fafc")
s.text(80, 380, "Bit và điều kiện (egSafety)", 14, "start", weight="bold")
rows = [("SAFETY_BIT_STOP", "Đặt: nhấn nút khi đang CLEAR · Xóa: nhấn nút để rearm (luôn xóa được)"),
        ("SAFETY_BIT_SENSOR_FAULT", "Đặt: range hoặc IMU không SAMPLE_OK / quá 200 ms / chưa có mẫu · Xóa khi rearm CHỈ KHI range_ok && imu_ok"),
        ("SAFETY_BIT_TILT_FAULT", "Đặt: IMU ok nhưng cos²(tilt) < 3/4 (≈ 30°, [DO]) · Xóa khi rearm CHỈ KHI imu_ok && thẳng đứng"),
        ("SAFETY_BIT_TASK_FAULT", "Đặt: cửa sổ 100 ms trôi qua mà tSensor hoặc tDecision không check-in (kèm gpio_emergency_stop) · Xóa khi rearm CHỈ KHI cả hai đã khỏe")]
for i, (a, b) in enumerate(rows):
    s.text(90, 420 + i*46, a, 12, "start", weight="bold"); s.text(330, 420 + i*46, b, 12, "start", "#334155")
s.text(90, 590, "Bit chốt: không có đường tự xóa; thiếu/NOT_READY/stale là bằng chứng LỖI. Nút không bao giờ xóa một lỗi chưa được chứng minh hết.", 11, "start", C["warn"])
# watchdog box
s.box(60, 650, 1180, 150, "", fill="#eff6ff", stroke="#1e3a8a")
s.text(80, 672, "Giám sát task-alive & IWDG", 14, "start", weight="bold")
s.text(80, 702, "• Mỗi 100 ms tSafety đọc VÀ xóa egAlive nguyên tử (tSensor bit0, tDecision bit1). tHmi KHÔNG được giám sát.", 12, "start")
s.text(80, 728, "• Cả hai check-in → watchdog_refresh() (chỗ DUY NHẤT refresh IWDG). Thiếu một → gpio_emergency_stop() + TASK_FAULT, không refresh.", 12, "start")
s.text(80, 754, "• tSafety treo → IWDG tự hết giờ (timeout 333 ms khi LSI ≈ 60 kHz theo comment trong watchdog.c; [DO], chưa đo).", 12, "start")
s.text(80, 780, "• Thời gian STOP → STBY thấp: CHƯA ĐO (cần logic analyzer). Emergency path chỉ kéo STBY thấp.", 12, "start", C["warn"])
open(f"{OUT}/fsm-safety.svg", "w").write(s.end())
print("fsm ok")
