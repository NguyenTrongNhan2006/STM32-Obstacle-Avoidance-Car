"""Photo wiring diagram generator (tab 5). Coordinates: measured pin pixels
in the ORIGINAL photos, transformed by crop origin / rotation / scale."""
import json, itertools, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
BUILD = HERE / "build"

IM = json.load(open(BUILD / "imgs.json"))
W, H = 1800, 1800

# ---------- placements: name -> (x0, y0, crop_x, crop_y, scale, rot_cw, crop_w, crop_h)
P = {
    "bluepill": (760, 180, 578, 96, 1.30, False, 240, 585),
    "hcsr04":   (110, 100, 20, 85, 0.75, False, 460, 310),
    "gy521":    (1230, 330, 55, 15, 0.60, False, 392, 417),
    "tb6612":   (600, 1070, 505, 292, 0.80, True, 377, 433),
    "cp2102":   (1250, 585, 0, 60, 0.80, False, 447, 370),
    "button":   (1172, 925, 80, 40, 0.45, False, 300, 290),
    "buzzer":   (1420, 900, 60, 60, 0.55, False, 387, 360),
    "oled":     (1450, 45, 105, 100, 0.45, 180, 390, 390),
    "buck":     (1250, 1250, 0, 0, 0.30, False, 894, 471),
    "battery":  (1540, 1470, 20, 20, 0.55, False, 420, 400),
    "motorB":   (420, 1430, 0, 0, 0.55, False, 487, 410),
    "motorA":   (740, 1430, 0, 0, 0.55, False, 487, 410),
}
IMGKEY = {"motorA": "motor", "motorB": "motor"}
for _k, (_x0, _y0, _cx, _cy, _s, _rot, _cw, _ch) in P.items():
    _im = IM[IMGKEY.get(_k, _k)]
    _ew, _eh = (round(_ch * _s), round(_cw * _s)) if (_rot and _rot != 180) else (round(_cw * _s), round(_ch * _s))
    assert abs(_im["w"] - _ew) <= 1 and abs(_im["h"] - _eh) <= 1, (_k, _im["w"], _im["h"], _ew, _eh)

def pt(comp, ox, oy):
    x0, y0, cx, cy, s, rot, cw, ch = P[comp]
    x, y = ox - cx, oy - cy
    if rot == 180:                # (x,y) -> (cw-1-x, ch-1-y)
        x, y = (cw - 1 - x), (ch - 1 - y)
    elif rot:                     # 90 deg clockwise: (x,y) -> (ch-1-y, x)
        x, y = (ch - 1 - y), x
    return (round(x0 + x * s, 1), round(y0 + y * s, 1))

# ---------- measured pins (original photo pixels)
PIN = {}
L_ROWS = ["VB","C13","C14","C15","A0","A1","A2","A3","A4","A5","A6","A7","B0","B1","B10","B11","R","3.3L","GL1","GL2"]
R_ROWS = ["3.3","G","5V","B9","B8","B7","B6","B5","B4","B3","A15","A12","A11","A10","A9","A8","B15","B14","B13","B12"]
for i, n in enumerate(L_ROWS): PIN["bp." + n] = pt("bluepill", 621, 147.5 + 26 * i)
for i, n in enumerate(R_ROWS): PIN["bp." + n] = pt("bluepill", 778, 147.5 + 26 * i)
for n, x in zip(["GND","DCLK","DIO","3V3"], [660, 686, 712, 738]): PIN["swd." + n] = pt("bluepill", x, 101)
for n, x in zip(["Vcc","Trig","Echo","GND"], [205.7, 230.7, 255.7, 280.7]): PIN["hc." + n] = pt("hcsr04", x, 385)
for n, y in zip(["VCC","GND","SCL","SDA","XDA","XCL","AD0","INT"], [57.5,105,152.5,200,248,295,343,390]): PIN["gy." + n] = pt("gy521", 94, y)
TBY = [320, 374, 426.5, 480.5, 534, 588.5, 641.5, 696.5]
for n, y in zip(["PWMA","AIN2","AIN1","STBY","BIN1","BIN2","PWMB","GNDc"], TBY): PIN["tb." + n] = pt("tb6612", 533, y)
for n, y in zip(["VM","VCC","GND","AO1","AO2","BO2","BO1","GNDp"], TBY): PIN["tb." + n] = pt("tb6612", 853, y)
for n, (x, y) in {"IN+": (35, 40), "IN-": (35, 430), "OUT-": (860, 430), "OUT+": (860, 40)}.items(): PIN["buck." + n] = pt("buck", x, y)
for n, (x, y) in {"GND": (422, 265), "IO": (412, 285), "VCC": (400, 309)}.items(): PIN["bz." + n] = pt("buzzer", x, y)
for n, (x, y) in {"DTR": (73, 93), "RXD": (62, 108), "TXD": (52, 122), "+5V": (41, 137), "GND": (30, 153), "3V3": (22, 168)}.items(): PIN["cp." + n] = pt("cp2102", x, y)
PIN["bat.plug"] = pt("battery", 265, 404)
for m in ("motorA", "motorB"):
    PIN[m + ".1"] = pt(m, 62, 325); PIN[m + ".2"] = pt(m, 93, 321)
for n, x in {"GND": 202.5, "VDD": 237, "SCK": 270, "SDA": 304, "RES": 339, "DC": 372.5, "CS": 409}.items(): PIN["oled." + n] = pt("oled", x, 127)
PIN["btn.1"] = pt("button", 110, 318); PIN["btn.2"] = pt("button", 350, 318)

# ---------- blocks without photos
STLINK = (830, 40, 1005, 118)
JACK = (1620, 1722, 1735, 1768)
SWITCH = (1440, 1716, 1540, 1756)
STAR = (1125, 1600)
PIN["st.GND"], PIN["st.CLK"], PIN["st.DIO"], PIN["st.3V3"] = [(PIN["swd." + k][0], 118) for k in ("GND","DCLK","DIO","3V3")]
PIN["jack.in"] = (PIN["bat.plug"][0], JACK[1])
PIN["jack.+"] = (JACK[0], 1735); PIN["jack.-"] = (JACK[0], 1757)
PIN["sw.in"] = (SWITCH[2], 1735); PIN["sw.out"] = (SWITCH[0], 1735)

# ---------- nets: id -> (label, colour, group)
NETS = {
 "VBAT": ("VBAT (pin, sau công tắc)", "#ff7a1a", "Nguồn"),
 "5V":   ("+5V (OUT+ buck)", "#ff3d3d", "Nguồn"),
 "3V3":  ("+3V3 (LDO Blue Pill)", "#ffd60a", "Nguồn"),
 "GND":  ("GND (sao về S)", "#b4bccb", "Nguồn"),
 "PWMA": ("PA6 → PWMA (TIM3_CH1)", "#22d3ee", "Motor"),
 "PWMB": ("PA7 → PWMB (TIM3_CH2)", "#0ea5e9", "Motor"),
 "AIN1": ("PB0 → AIN1", "#34d399", "Motor"),
 "AIN2": ("PB1 → AIN2", "#10b981", "Motor"),
 "BIN1": ("PB10 → BIN1", "#a3e635", "Motor"),
 "BIN2": ("PB11 → BIN2", "#84cc16", "Motor"),
 "STBY": ("PB5 → STBY (+10k kéo xuống)", "#f472b6", "Motor"),
 "MA":   ("AO1/AO2 → motor trái (A)", "#c4b5fd", "Motor"),
 "MB":   ("BO1/BO2 → motor phải (B)", "#f9a8d4", "Motor"),
 "TRIG": ("PA1 → Trig", "#60a5fa", "Cảm biến"),
 "ECHO5":("Echo 5 V (trước chia áp)", "#c084fc", "Cảm biến"),
 "ECHO": ("PA0 ← Echo ≈3.3 V (sau chia áp)", "#e879f9", "Cảm biến"),
 "SCL":  ("PB6 ↔ SCL (I2C1)", "#2dd4bf", "Cảm biến"),
 "SDA":  ("PB7 ↔ SDA (I2C1)", "#5eead4", "Cảm biến"),
 "OSCK": ("PB13 → SCK OLED (SPI2_SCK)", "#8b5cf6", "OLED"),
 "OMOSI":("PB15 → SDA OLED (SPI2_MOSI)", "#06b6d4", "OLED"),
 "ODC":  ("PB14 → DC OLED", "#d4a373", "OLED"),
 "ORES": ("PB9 → RES OLED", "#4ade80", "OLED"),
 "BTN":  ("PA8 ← nút (kéo lên nội)", "#fbbf24", "HMI"),
 "BUZ":  ("PB12 → I/O buzzer", "#fb7185", "HMI"),
 "TX":   ("PA9 TX → RXD CP2102", "#93c5fd", "Debug"),
 "RX":   ("PA10 RX ← TXD CP2102", "#a5b4fc", "Debug"),
 "SWDIO":("SWDIO", "#d9f99d", "Debug"),
 "SWCLK":("SWCLK", "#fde68a", "Debug"),
}

WIRES = []  # (net, step, points, badge_seg_index)
def w(net, step, *pts, badge=None):
    pts = [PIN[p] if isinstance(p, str) else p for p in pts]
    WIRES.append(dict(net=net, step=step, pts=pts, badge=badge))

X = lambda p: PIN[p][0]
Y = lambda p: PIN[p][1]
LANE_STBY, BUS_GND, BUS_3V3 = 1090, 1125, 1150

# ---- power (steps 1..9)
w("VBAT", 1, "bat.plug", "jack.in")
w("VBAT", 2, "jack.+", "sw.in")
w("VBAT", 3, "sw.out", (1215, Y("sw.out")), (1215, Y("buck.IN+")), "buck.IN+", badge=1)
w("GND", 4, "jack.-", (STAR[0], Y("jack.-")), (STAR[0], STAR[1] + 10), badge=0)
w("GND", 5, "buck.IN-", (X("buck.IN-"), STAR[1]), (STAR[0] + 10, STAR[1]), badge=0)
w("5V", 7, "buck.OUT+", (1765, Y("buck.OUT+")), (1765, 25), (80, 25), (80, Y("hc.Vcc") + 30), (X("hc.Vcc"), Y("hc.Vcc") + 30), "hc.Vcc", badge=2)
w("5V", 7, (1765, Y("bp.5V")), "bp.5V", badge=0)
w("GND", 8, "bp.G", (BUS_GND, Y("bp.G")), badge=0)
w("GND", 8, (BUS_GND, 160), (BUS_GND, STAR[1] - 10), badge=None)
w("GND", 10, "hc.GND", (X("hc.GND"), 342), (745, 342), (745, 160), (BUS_GND, 160), badge=2)
w("3V3", 11, "bp.3.3", (BUS_3V3, Y("bp.3.3")), (BUS_3V3, 1388), (X("tb.VCC"), 1388), "tb.VCC", badge=1)
# ---- IMU
w("3V3", 12, (BUS_3V3, Y("gy.VCC")), "gy.VCC", badge=0)
w("GND", 13, (BUS_GND, Y("gy.GND")), "gy.GND", badge=0)
w("SCL", 14, "gy.SCL", (1195, Y("gy.SCL")), (1195, Y("bp.B6")), "bp.B6", badge=2)
w("SDA", 15, "gy.SDA", (1175, Y("gy.SDA")), (1175, Y("bp.B7")), "bp.B7", badge=0)
# ---- ultrasonic
w("TRIG", 16, "hc.Trig", (X("hc.Trig"), Y("bp.A1")), "bp.A1", badge=1)
J = (540, Y("bp.A0"))
w("ECHO5", 17, "hc.Echo", (X("hc.Echo"), Y("bp.A0")), (367, Y("bp.A0")), badge=None)
w("ECHO", 17, (393, Y("bp.A0")), J, "bp.A0", badge=1)
w("ECHO", 17, J, (J[0], 375), badge=None)
w("GND", 17, (J[0], 349), (J[0], 342), badge=None)
# ---- TB6612 logic side
w("GND", 19, "tb.GND", (X("tb.GND"), 1405), (1100, 1405), (1100, STAR[1]), (STAR[0] - 10, STAR[1]), badge=1)
w("STBY", 20, "bp.B5", (LANE_STBY, Y("bp.B5")), (LANE_STBY, 1000), (X("tb.STBY"), 1000), "tb.STBY", badge=2)
w("STBY", 20, (LANE_STBY, 965), (1094, 965), badge=None)
w("GND", 20, (1120, 965), (BUS_GND, 965), badge=None)
LEFT = X("bp.A6")
w("PWMA", 21, "bp.A6", (735, Y("bp.A6")), (735, 958), (X("tb.PWMA"), 958), "tb.PWMA", badge=2)
w("AIN1", 22, "bp.B0", (711, Y("bp.B0")), (711, 986), (X("tb.AIN1"), 986), "tb.AIN1", badge=2)
w("AIN2", 23, "bp.B1", (723, Y("bp.B1")), (723, 972), (X("tb.AIN2"), 972), "tb.AIN2", badge=2)
w("PWMB", 24, "bp.A7", (X("tb.PWMB"), Y("bp.A7")), "tb.PWMB", badge=1)
w("BIN1", 25, "bp.B10", (687, Y("bp.B10")), (687, 1014), (X("tb.BIN1"), 1014), "tb.BIN1", badge=2)
w("BIN2", 26, "bp.B11", (677, Y("bp.B11")), (677, 1028), (X("tb.BIN2"), 1028), "tb.BIN2", badge=2)
w("VBAT", 27, "tb.VM", (X("tb.VM"), 1362), (1215, 1362), badge=1)
# ---- motors
w("MB", 28, "tb.BO1", (X("tb.BO1"), 1395), (380, 1395), (380, Y("motorB.1")), "motorB.1", badge=1)
w("MB", 29, "tb.BO2", (X("tb.BO2"), 1415), (398, 1415), (398, 1588), (X("motorB.2"), 1588), "motorB.2", badge=1)
w("MA", 30, "tb.AO2", (X("tb.AO2"), 1395), (702, 1395), (702, Y("motorA.1")), "motorA.1", badge=1)
w("MA", 31, "tb.AO1", (X("tb.AO1"), 1415), (718, 1415), (718, 1588), (X("motorA.2"), 1588), "motorA.2", badge=1)
# ---- button / buzzer
w("BTN", 32, "bp.A8", (1165, Y("bp.A8")), (1165, 1080), (X("btn.1"), 1080), "btn.1", badge=1)
w("GND", 33, "btn.2", (X("btn.2"), 1165), badge=0)
w("GND", 33, (BUS_GND, 1165), (1640, 1165), (1640, Y("bz.GND")), "bz.GND", badge=None)
w("BUZ", 36, "bp.B12", (1660, Y("bp.B12")), (1660, Y("bz.IO")), "bz.IO", badge=0)
w("3V3", 34, (BUS_3V3, 1150), (1620, 1150), (1620, Y("bz.VCC")), "bz.VCC", badge=0)
# ---- OLED SSD1306 (SPI2). Lanes nam duoi hang chan (OLED xoay 180 do), thu tu lane chon de giam cat day.
LG_, LV_, L_SCK, L_SDA, L_DC, L_CS, L_RES = 228, 238, 248, 258, 268, 278, 288
w("GND", 43, (1640, 1165), (1745, 1165), (1745, LG_), (X("oled.GND"), LG_), "oled.GND", badge=2)
w("3V3", 44, (1620, 1150), (1730, 1150), (1730, LV_), (X("oled.VDD"), LV_), "oled.VDD", badge=1)
w("OSCK", 45, "bp.B13", (1705, Y("bp.B13")), (1705, L_SCK), (X("oled.SCK"), L_SCK), "oled.SCK", badge=0)
w("OMOSI", 46, "bp.B15", (1675, Y("bp.B15")), (1675, L_SDA), (X("oled.SDA"), L_SDA), "oled.SDA", badge=0)
w("ODC", 47, "bp.B14", (1690, Y("bp.B14")), (1690, L_DC), (X("oled.DC"), L_DC), "oled.DC", badge=0)
w("ORES", 48, "bp.B9", (1208, Y("bp.B9")), (1208, L_RES), (X("oled.RES"), L_RES), "oled.RES", badge=1)
w("GND", 49, (BUS_GND, L_CS), (X("oled.CS"), L_CS), "oled.CS", badge=0)
# ---- UART / SWD
w("RX", 37, "cp.TXD", (1205, Y("cp.TXD")), (1205, Y("bp.A10")), "bp.A10", badge=0)
w("TX", 38, "bp.A9", (1222, Y("bp.A9")), (1222, Y("cp.RXD")), "cp.RXD", badge=0)
w("GND", 39, "cp.GND", (1262, Y("cp.GND")), (1262, 775), (BUS_GND, 775), badge=2)
w("GND", 40, "st.GND", "swd.GND", badge=0)
w("SWCLK", 41, "st.CLK", "swd.DCLK", badge=0)
w("SWDIO", 42, "st.DIO", "swd.DIO", badge=0)

# junction dots (explicit electrical joins on a running wire)
DOTS = [("GND", (BUS_GND, Y("bp.G"))), ("GND", (BUS_GND, 160)), ("GND", (BUS_GND, Y("gy.GND"))),
        ("GND", (BUS_GND, 965)), ("GND", (BUS_GND, 1165)), ("GND", (X("btn.2"), 1165)), ("GND", (BUS_GND, 775)),
        ("GND", (J[0], 342)), ("ECHO", J),
        ("3V3", (BUS_3V3, Y("gy.VCC"))), ("3V3", (BUS_3V3, 1150)), ("STBY", (LANE_STBY, 965)),
        ("5V", (1765, Y("bp.5V"))), ("VBAT", (1215, 1362)),
        ("GND", (1640, 1165)), ("3V3", (1620, 1150)), ("GND", (BUS_GND, L_CS))]
NC = ["st.3V3", "cp.+5V", "cp.3V3", "cp.DTR", "gy.XDA", "gy.XCL", "gy.AD0", "gy.INT", "buck.OUT-", "tb.GNDc", "tb.GNDp"]
RES = [("R1 10k", (380, Y("bp.A0")), "h", "ECHO"), ("R2 20k", (J[0], 362), "v", "ECHO"), ("10k", (1107, 965), "h", "STBY")]

# ---------- crossing audit (different nets)
def segs(pts): return list(zip(pts, pts[1:]))
def crosses(a, b):
    (p1, p2), (q1, q2) = a, b
    ah = abs(p1[1] - p2[1]) < 0.5; bh = abs(q1[1] - q2[1]) < 0.5
    if ah == bh:  # parallel: report collinear overlap
        if ah and abs(p1[1] - q1[1]) < 3:
            lo, hi = sorted([p1[0], p2[0]]); lo2, hi2 = sorted([q1[0], q2[0]])
            return "overlap" if min(hi, hi2) - max(lo, lo2) > 1 else None
        if not ah and abs(p1[0] - q1[0]) < 3:
            lo, hi = sorted([p1[1], p2[1]]); lo2, hi2 = sorted([q1[1], q2[1]])
            return "overlap" if min(hi, hi2) - max(lo, lo2) > 1 else None
        return None
    h, v = (a, b) if ah else (b, a)
    hx = sorted([h[0][0], h[1][0]]); vy = sorted([v[0][1], v[1][1]])
    x, y = v[0][0], h[0][1]
    if hx[0] + 0.5 < x < hx[1] - 0.5 and vy[0] + 0.5 < y < vy[1] - 0.5: return (x, y)
    return None

def audit():
    ncross, issues = 0, []
    for (i, a), (j, b) in itertools.combinations(enumerate(WIRES), 2):
        for s1 in segs(a["pts"]):
            for s2 in segs(b["pts"]):
                r = crosses(s1, s2)
                if r == "overlap": issues.append(("OVERLAP", a["net"], a["step"], b["net"], b["step"]))
                elif r and a["net"] != b["net"]: ncross += 1
    for wr in WIRES:
        for p, q in segs(wr["pts"]):
            if abs(p[0] - q[0]) > 0.5 and abs(p[1] - q[1]) > 0.5 and wr["net"] not in ("VBAT",):
                issues.append(("DIAGONAL", wr["net"], wr["step"], p, q))
    # T-junction without dot: endpoint lying inside another wire's segment
    dots = {(round(x), round(y)) for _, (x, y) in DOTS}
    for a in WIRES:
        for e in (a["pts"][0], a["pts"][-1]):
            for b in WIRES:
                if b is a: continue
                for p, q in segs(b["pts"]):
                    on = (abs(p[0]-q[0]) < .5 and abs(e[0]-p[0]) < 2 and min(p[1],q[1]) + 1 < e[1] < max(p[1],q[1]) - 1) or \
                         (abs(p[1]-q[1]) < .5 and abs(e[1]-p[1]) < 2 and min(p[0],q[0]) + 1 < e[0] < max(p[0],q[0]) - 1)
                    if on and (round(e[0]), round(e[1])) not in dots:
                        issues.append(("T-NO-DOT", a["net"], a["step"], e, b["net"], b["step"]))
    return ncross, issues

# ---------- SVG
def esc(t): return t.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
def build(standalone_imgs=True):
    o = []
    o.append(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="100%" class="pw" font-family="Inter,Segoe UI,Arial,sans-serif">')
    o.append('<style>.pw .wire{fill:none;stroke-linejoin:round;stroke-linecap:round}.pw .halo{fill:none;stroke:#0f1117;stroke-linejoin:round}'
             '.pwf [data-net]{opacity:.07;transition:opacity .15s}.pwf [data-net].on{opacity:1}.pw text{pointer-events:none}</style>')
    o.append(f'<rect width="{W}" height="{H}" fill="#0f1117"/>')
    # component cards + photos
    CAP = {"bluepill": "STM32F103C8T6 Blue Pill", "hcsr04": "HC-SR04", "gy521": "GY-521 (MPU6050)", "tb6612": "TB6612FNG (xoay 90°)",
           "cp2102": "CP2102 USB-UART", "button": "Nút nhấn", "buzzer": "Buzzer (kích mức THẤP)",
           "buck": "Buck-boost XL6009E1 (DSN6000AUD)", "oled": "OLED 0.96\" SSD1306 SPI", "battery": "Hộp pin 4×AA (giắc DC)", "motorA": "Motor vàng TT — TRÁI (A)", "motorB": "Motor vàng TT — PHẢI (B)"}
    CAPPOS = {"bluepill": "none", "hcsr04": "top", "tb6612": "right", "buck": "top", "battery": "top", "gy521": "right", "cp2102": "topright",
              "button": "right", "buzzer": "bottomright", "oled": "left"}
    for k, (x0, y0, *_r) in P.items():
        im = IM[IMGKEY.get(k, k)]
        o.append(f'<rect x="{x0-6}" y="{y0-6}" width="{im["w"]+12}" height="{im["h"]+12}" rx="10" fill="#e9ecf1" stroke="#3a4152"/>')
        o.append(f'<image href="data:image/webp;base64,{im["b64"]}" x="{x0}" y="{y0}" width="{im["w"]}" height="{im["h"]}"/>')
        pos = CAPPOS.get(k, "bottom")
        if pos == "top": tx, ty, anc = x0 + im["w"] / 2, y0 - 14, "middle"
        elif pos == "right": tx, ty, anc = x0 + im["w"] + 14, y0 + 16, "start"
        elif pos == "left": tx, ty, anc = x0 - 14, y0 + 16, "end"
        elif pos == "none": continue
        elif pos == "topright": tx, ty, anc = 1490, y0 - 6, "start"
        elif pos == "bottomright": tx, ty, anc = x0 + im["w"] - 30, y0 + im["h"] + 26, "end"
        else: tx, ty, anc = x0 + im["w"] / 2, y0 + im["h"] + 26, "middle"
        o.append(f'<text x="{tx}" y="{ty}" fill="#e6e9ef" font-size="15" font-weight="700" text-anchor="{anc}">{esc(CAP[k])}</text>')
    # blocks without photo
    def block(r, title, sub):
        x1, y1, x2, y2 = r
        o.append(f'<rect x="{x1}" y="{y1}" width="{x2-x1}" height="{y2-y1}" rx="6" fill="#1a1e27" stroke="#8b93a5" stroke-dasharray="6 4"/>')
        o.append(f'<text x="{(x1+x2)/2}" y="{y1+18}" fill="#e6e9ef" font-size="13" font-weight="700" text-anchor="middle">{esc(title)}</text>')
        o.append(f'<text x="{(x1+x2)/2}" y="{y1+33}" fill="#f59e0b" font-size="11" text-anchor="middle">{esc(sub)}</text>')
    block(STLINK, "ST-Link V2 (SWD)", "chưa có ảnh")
    for k, lab in (("st.GND", "GND"), ("st.CLK", "SWCLK"), ("st.DIO", "SWDIO"), ("st.3V3", "3.3V")):
        o.append(f'<text x="{X(k)}" y="{STLINK[3]-6}" fill="#c9ced8" font-size="9" text-anchor="middle">{lab}</text>')
    block(JACK, "Giắc DC cái", "chưa có ảnh")
    block(SWITCH, "Công tắc", "chưa có ảnh")
    # wires: halo then colour
    for wr in WIRES:
        d = "M" + " L".join(f"{x},{y}" for x, y in wr["pts"])
        col = NETS[wr["net"]][1]
        width = 5 if wr["step"] in (1,2,3,4,5,19,27,28,29,30,31) else 3.2
        o.append(f'<g data-net="{wr["net"]}" data-step="{wr["step"]}"><path class="halo" d="{d}" stroke-width="{width+5}"/>'
                 f'<path class="wire" d="{d}" stroke="{col}" stroke-width="{width}"/></g>')
    # resistors
    for lab, (x, y), ori, net in RES:
        col = NETS[net][1]
        if ori == "h":
            o.append(f'<g data-net="{net}"><rect x="{x-13}" y="{y-6}" width="26" height="12" rx="2" fill="#0f1117" stroke="{col}" stroke-width="2"/>'
                     f'<text x="{x}" y="{y-10}" fill="#f1f3f7" font-size="11" font-weight="700" text-anchor="middle">{lab}</text></g>')
        else:
            o.append(f'<g data-net="{net}"><rect x="{x-6}" y="{y-13}" width="12" height="26" rx="2" fill="#0f1117" stroke="{col}" stroke-width="2"/>'
                     f'<text x="{x+10}" y="{y+4}" fill="#f1f3f7" font-size="11" font-weight="700">{lab}</text></g>')
    # star point
    o.append(f'<g data-net="GND"><circle cx="{STAR[0]}" cy="{STAR[1]}" r="11" fill="#b4bccb" stroke="#0f1117" stroke-width="3"/>'
             f'<text x="{STAR[0]-12}" y="{STAR[1]+100}" fill="#e6e9ef" font-size="13" font-weight="700" text-anchor="end">S = điểm sao GND</text></g>')
    for net, (x, y) in DOTS:
        o.append(f'<circle data-net="{net}" cx="{x}" cy="{y}" r="5.5" fill="{NETS[net][1]}" stroke="#0f1117" stroke-width="2"/>')
    # pin end markers
    ends = set()
    for wr in WIRES:
        for p in (wr["pts"][0], wr["pts"][-1]): ends.add((p, wr["net"]))
    for (x, y), net in sorted(ends):
        o.append(f'<circle data-net="{net}" cx="{x}" cy="{y}" r="3.2" fill="#fff" stroke="{NETS[net][1]}" stroke-width="1.6"/>')
    # not-connected markers
    for k in NC:
        x, y = PIN[k]
        o.append(f'<g stroke="#ef4444" stroke-width="2.4"><line x1="{x-5}" y1="{y-5}" x2="{x+5}" y2="{y+5}"/><line x1="{x-5}" y1="{y+5}" x2="{x+5}" y2="{y-5}"/></g>')
    # step badges
    for wr in WIRES:
        if wr["badge"] is None: continue
        p, q = wr["pts"][wr["badge"]], wr["pts"][wr["badge"] + 1]
        bx, by = (p[0] + q[0]) / 2, (p[1] + q[1]) / 2
        col = NETS[wr["net"]][1]
        o.append(f'<g data-net="{wr["net"]}" data-step="{wr["step"]}"><circle cx="{bx}" cy="{by}" r="10.5" fill="#0f1117" stroke="{col}" stroke-width="2"/>'
                 f'<text x="{bx}" y="{by+4}" fill="#fff" font-size="11" font-weight="800" text-anchor="middle">{wr["step"]}</text></g>')
    # annotations
    ann = [
        (40, 1180, ["Quy ước: ● chấm = nối điện; dây cắt nhau KHÔNG chấm = không nối.", "✕ đỏ = chân để trống (KHÔNG nối).",
                    "Số trong vòng tròn = bước đấu dây (xem bảng).", "Dây đè lên ảnh, đầu dây ○ = chân thật đã đo pixel."]),
        (40, 1290, ["Echo HC-SR04 là 5 V; PA0 chỉ chịu 3.3 V (không phải FT)", "→ chia áp R1 10k / R2 20k: 5 V × 20/30 ≈ 3.33 V."]),
    ]
    for x, y, lines in ann:
        for i, t in enumerate(lines):
            o.append(f'<text x="{x}" y="{y+i*19}" fill="#c9ced8" font-size="13">{esc(t)}</text>')
    o.append(f'<text x="1275" y="1424" fill="#f59e0b" font-size="12">OUT+ không in nhãn trong ảnh — đọc trên board thật</text>')
    o.append(f'<text x="1275" y="1441" fill="#f59e0b" font-size="12">Chỉnh OUT = 5.0 V bằng đồng hồ TRƯỚC khi nối tải</text>')
    o.append(f'<text x="1321" y="962" fill="#f59e0b" font-size="10">chân không</text><text x="1321" y="975" fill="#f59e0b" font-size="10">thấy trong ảnh</text>')
    o.append(f'<text x="700" y="520" fill="#e6e9ef" font-size="15" font-weight="700" text-anchor="end">STM32F103C8T6</text><text x="700" y="539" fill="#e6e9ef" font-size="15" font-weight="700" text-anchor="end">Blue Pill</text>')
    o.append(f'<text x="1498" y="622" fill="#b45309" font-size="11">RXD/TXD: đọc nhãn</text><text x="1498" y="635" fill="#b45309" font-size="11">trên board thật</text>')
    o.append(f'<text x="1436" y="136" fill="#f59e0b" font-size="11" text-anchor="end">CS: nối GND (chưa kiểm chứng</text><text x="1436" y="149" fill="#f59e0b" font-size="11" text-anchor="end">module có tự nối GND không)</text>')
    o.append("</svg>")
    return "\n".join(o)

if __name__ == "__main__":
    n, iss = audit()
    print("crossings:", n)
    for i in iss: print(i)
    svg = build()
    open(BUILD / "photo_wiring.svg", "w").write(svg)
    print(len(svg))
