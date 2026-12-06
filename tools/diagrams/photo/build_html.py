import json, html, sys, os
from pathlib import Path
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE))
import content
d, svg = content.dump()
E = html.escape
KC = {"Fact": "k-f", "Suy luận": "k-s", "Giả định [DO]": "k-a", "Chưa kiểm chứng": "k-u"}
def k(x): return f'<span class="k {KC.get(x, "k-o")}">{E(x)}</span>'
def table(head, rows): 
    return "<table><thead><tr>" + "".join(f"<th>{E(h)}</th>" for h in head) + "</tr></thead><tbody>" + "".join(rows) + "</tbody></table>"
NET = {n["id"]: n for n in d["nets"]}
risks = table(["#", "Rủi ro", "Tin cậy"], [f"<tr><td class=hi>{a}</td><td>{E(b)}</td><td>{k(c)}</td></tr>" for a, b, c in d["risks"]])
steps = table(["Bước", "Nhóm", "Từ", "Đến", "Net", "Ghi chú / kiểm tra"], [
    (f'<tr class="click" tabindex="0" data-s="{n}">' if net != "—" else '<tr class="chk">') +
    f'<td class=hi>{n}</td><td>{E(ph)}</td><td>{E(a)}</td><td>{E(b)}</td><td>' +
    (f'<i class=sw style="background:{NET[net]["color"]}"></i>{net}' if net != "—" else "—") + f'</td><td>{E(note)}</td></tr>'
    for n, ph, a, b, net, note in d["steps"]])
stm = table(["Mục", "Kết luận", "Tin cậy", "Nguồn"], [f"<tr><td class=hi>{E(a)}</td><td>{E(b)}</td><td>{k(c)}</td><td class=mut>{E(s)}</td></tr>" for a, b, c, s in d["stm32"]])
saf = table(["Tình huống", "Hành vi", "Tin cậy", "Nguồn"], [f"<tr><td class=hi>{E(a)}</td><td>{E(b)}</td><td>{k(c)}</td><td class=mut>{E(s)}</td></tr>" for a, b, c, s in d["safety"]])
conf = table(["Loại", "Nội dung", "Căn cứ"], [f"<tr><td>{k(a)}</td><td>{E(b)}</td><td class=mut>{E(c)}</td></tr>" for a, b, c in d["conf"]])
pho = table(["Linh kiện", "Ảnh"], [f"<tr><td>{E(a)}</td><td class=mut>{E(b)}</td></tr>" for a, b in d["photos"]])
groups = []
for g in dict.fromkeys(n["group"] for n in d["nets"]):
    groups.append(f'<div class=g><b>{E(g)}</b>' + "".join(f'<button data-n="{n["id"]}"><i style="background:{n["color"]}"></i>{E(n["label"])}</button>' for n in d["nets"] if n["group"] == g) + "</div>")
page = f'''<!DOCTYPE html>
<html lang="vi"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Sơ đồ đấu dây ảnh thật — STM32 Obstacle Avoidance Car</title>
<style>
:root{{color-scheme:dark}}*{{box-sizing:border-box}}body{{margin:0;background:#090e17;color:#e5e7eb;font:14px/1.55 ui-monospace,Menlo,Consolas,monospace}}
main{{max-width:1880px;margin:0 auto;padding:20px 16px 48px;display:grid;gap:14px}}h1{{font-size:24px;margin:0;color:#f8fafc}}h2{{font-size:15px;margin:0 0 10px;color:#f8fafc}}
.card{{background:#111827;border:1px solid #1f2937;border-radius:12px;padding:14px}}.two{{display:grid;grid-template-columns:1fr 1fr;gap:14px}}@media(max-width:1100px){{.two{{grid-template-columns:1fr}}}}
table{{width:100%;border-collapse:collapse;font-size:12.5px}}th{{text-align:left;color:#94a3b8;border-bottom:1px solid #1f2937;padding:6px}}td{{border-bottom:1px solid #18202e;padding:6px;vertical-align:top}}
.hi{{color:#7dd3fc;font-weight:700}}.mut{{color:#94a3b8}}.note{{color:#94a3b8;font-size:12px}}
.k{{display:inline-block;font-size:10.5px;padding:1px 7px;border-radius:9px;border:1px solid #475569;white-space:nowrap}}.k-f{{border-color:#34d399;color:#6ee7b7}}.k-s{{border-color:#60a5fa;color:#93c5fd}}.k-a{{border-color:#f87171;color:#fca5a5}}.k-u{{border-color:#facc15;color:#fde68a}}
.box{{overflow-x:auto;border-radius:8px}}.box svg{{display:block;width:100%;height:auto}}@media(max-width:900px){{.box svg{{min-width:1100px}}}}
.leg{{display:grid;grid-template-columns:repeat(auto-fit,minmax(260px,1fr));gap:8px 14px;margin-top:12px}}.g{{display:flex;flex-wrap:wrap;gap:6px}}.g b{{flex-basis:100%;font-size:11px;color:#94a3b8}}
button{{font:inherit;font-size:12px;color:#94a3b8;background:#0b1322;border:1px solid #1f2937;border-radius:999px;padding:6px 10px;min-height:34px;cursor:pointer;display:inline-flex;align-items:center}}button.on{{color:#f8fafc;border-color:#38bdf8}}
button i,.sw{{display:inline-block;width:16px;height:5px;border-radius:2px;margin-right:7px}}tr.click{{cursor:pointer}}tr.click:hover td{{background:#0f1a2b}}tr.sel td{{background:#0c2a3a}}tr.chk td{{color:#fde68a}}
button:focus-visible,tr:focus-visible{{outline:2px solid #38bdf8;outline-offset:-2px}}
</style></head><body><main>
<header><h1>Sơ đồ đấu dây ảnh thật — STM32F103C8T6 Obstacle Avoidance Car</h1>
<p class=note>File HTML độc lập, mở offline được (ảnh nhúng base64). Chân firmware lấy theo Firmware/Config/board_config.h; toạ độ chân đo trên ảnh gốc. Bản tương tác giống tab 5 của artifact.</p></header>
<section class=card><h2>Rủi ro cần xử lý trước khi cấp nguồn</h2>{risks}</section>
<section class=card><h2>Sơ đồ</h2><p class=note>Bấm một net hoặc một hàng trong bảng bước để chỉ hiện dây đó; bấm lại để hiện tất cả. Chấm đặc = nối; dây cắt nhau không chấm = không nối ({d["crossings"]} điểm cắt). ✕ đỏ = chân để trống.</p>
<div class=box id=box>{svg}</div><div class=leg>{"".join(groups)}</div></section>
<section class=card><h2>Các bước đấu dây</h2><div style="overflow-x:auto">{steps}</div></section>
<div class=two><section class=card><h2>Kiểm tra riêng cho STM32F103</h2>{stm}</section><section class=card><h2>Trạng thái an toàn</h2>{saf}</section></div>
<div class=two><section class=card><h2>Bảng độ tin cậy</h2>{conf}</section><section class=card><h2>Ảnh nguồn</h2>{pho}</section></div>
</main><script>
(()=>{{const box=document.getElementById('box');let sel=null;
const apply=()=>{{box.classList.toggle('pwf',!!sel);box.querySelectorAll('[data-net]').forEach(e=>e.classList.toggle('on',!!sel&&(sel.t==='n'?e.dataset.net===sel.v:e.dataset.step===sel.v)));
document.querySelectorAll('button[data-n]').forEach(b=>b.classList.toggle('on',!!sel&&sel.t==='n'&&b.dataset.n===sel.v));
document.querySelectorAll('tr[data-s]').forEach(r=>r.classList.toggle('sel',!!sel&&sel.t==='s'&&r.dataset.s===sel.v));}};
const pick=(t,v)=>{{sel=(sel&&sel.t===t&&sel.v===v)?null:{{t,v}};apply();}};
document.querySelectorAll('button[data-n]').forEach(b=>b.addEventListener('click',()=>pick('n',b.dataset.n)));
document.querySelectorAll('tr[data-s]').forEach(r=>{{r.addEventListener('click',()=>pick('s',r.dataset.s));r.addEventListener('keydown',e=>{{if(e.key==='Enter'||e.key===' '){{e.preventDefault();pick('s',r.dataset.s);}}}});}});}})();
</script></body></html>'''
out = sys.argv[1] if len(sys.argv) > 1 else str(ROOT / "Images" / "Schematic" / "wiring-photo.html")
open(out, "w").write(page)
print(out, len(page))
