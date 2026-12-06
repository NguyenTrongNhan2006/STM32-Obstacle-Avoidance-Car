# Script sinh sơ đồ (`Images/`)

Sinh lại toàn bộ ảnh trong `Images/` từ mã Python. Không ảnh hưởng firmware, không chạy trong CI.
Khi đổi chân trong `Firmware/Config/board_config.h`, sửa script tương ứng rồi chạy lại.

## Cài đặt

```bash
pip install -r tools/diagrams/requirements.txt
```

PNG xuất bằng Playwright + Chromium (`require('playwright')` từ Node).

## Sơ đồ vẽ từ code (WIR-01, FSM-01/02, FLW-01, FLW-02A–D)

| Script | Ghi ra |
|---|---|
| `svg/wiring.py` | `Images/Schematic/wiring-diagram.svg` |
| `svg/fsm.py` | `Images/FSM/fsm-car.svg`, `fsm-safety.svg` |
| `svg/flows.py` | `Images/Flowchart/*.svg` |
| `svg/lib.py` | Thư viện vẽ chung (hộp, mũi tên, flowchart) |

```bash
python3 tools/diagrams/svg/wiring.py
python3 tools/diagrams/svg/fsm.py
python3 tools/diagrams/svg/flows.py
node tools/diagrams/render_png.js Images/Schematic/wiring-diagram.svg Images/FSM/*.svg Images/Flowchart/*.svg
```

## Sơ đồ ảnh thật (WIR-02)

Ảnh gốc nằm trong `photo/photos/` (gồm `oled_ssd1306_spi.png`, mục `oled` trong `cutout.py`, xoay 180°) (ảnh shop, giữ nguyên watermark). Trung gian ghi vào `photo/build/` (bị `.gitignore`).

| Bước | Script | Việc làm |
|---|---|---|
| 1 | `photo/cutout.py` | Cắt và tách nền từng ảnh → `build/imgs.json` (WebP base64) |
| 2 | `photo/layout.py` | Đặt ảnh, toạ độ chân, dây, chấm nối → `build/photo_wiring.svg`; in số điểm cắt và lỗi (chồng dây, chạm chữ T thiếu chấm) |
| 3 | `photo/content.py` | Bảng rủi ro, bước đấu, kiểm tra STM32, độ tin cậy → `build/tab5.json`, `build/photo_svg.js` (cho artifact) |
| 4 | `photo/build_html.py` | Ghi `Images/Schematic/wiring-photo.html` |
| — | `photo/grid.py` | Kẻ lưới lên ảnh để đo toạ độ chân: `python3 photo/grid.py in.jpg out.png x1,y1,x2,y2 [step] [scale]` |

```bash
python3 tools/diagrams/photo/cutout.py
python3 tools/diagrams/photo/layout.py
python3 tools/diagrams/photo/build_html.py
cp tools/diagrams/photo/build/photo_wiring.svg Images/Schematic/wiring-photo.svg && node tools/diagrams/render_png.js Images/Schematic/wiring-photo.svg && rm Images/Schematic/wiring-photo.svg
```

Toạ độ chân (`PIN` trong `layout.py`) là pixel đo trên **ảnh gốc**; script tự đổi theo crop/xoay/scale.
Đổi scale hay crop trong `cutout.py` thì phải giữ khớp `P` trong `layout.py` (có assert kiểm tra).
Output tất định: chạy lại không đổi gì thì `git diff Images/` rỗng.
