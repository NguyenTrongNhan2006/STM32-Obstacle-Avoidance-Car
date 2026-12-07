from xml.sax.saxutils import escape
FONT = "DejaVu Sans, Arial, sans-serif"
C = dict(sig="#1d4ed8", pwr="#dc2626", gnd="#4b5563", ok="#15803d", warn="#b45309",
         box="#f8fafc", edge="#334155", fault="#fee2e2", good="#dcfce7", note="#fef9c3", blue="#dbeafe")

class Svg:
    def __init__(s, w, h):
        s.w, s.h, s.o = w, h, []
        s.o.append(f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" font-family="{FONT}">')
        s.o.append('<defs>' + ''.join(
            f'<marker id="a-{n}" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="8" markerHeight="8" orient="auto-start-reverse"><path d="M0,0 L10,5 L0,10 z" fill="{c}"/></marker>'
            for n, c in [("k", C["edge"]), ("b", C["sig"]), ("r", C["pwr"]), ("g", C["gnd"]), ("o", C["warn"])]) + '</defs>')
        s.o.append(f'<rect width="{w}" height="{h}" fill="white"/>')
    def text(s, x, y, t, size=14, anchor="middle", color="#0f172a", weight="normal", lh=None):
        lh = lh or size * 1.3
        lines = str(t).split("\n")
        y0 = y - (len(lines) - 1) * lh / 2
        for i, ln in enumerate(lines):
            s.o.append(f'<text x="{x}" y="{y0 + i*lh:.1f}" font-size="{size}" text-anchor="{anchor}" dominant-baseline="central" fill="{color}" font-weight="{weight}">{escape(ln)}</text>')
    def box(s, x, y, w, h, t="", fill=None, stroke=None, size=14, r=8, dash=False, weight="normal", sw=1.6, anchor="middle", color="#0f172a"):
        d = ' stroke-dasharray="6 4"' if dash else ''
        s.o.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{fill or C["box"]}" stroke="{stroke or C["edge"]}" stroke-width="{sw}"{d}/>')
        if t:
            tx = x + w / 2 if anchor == "middle" else x + 10
            s.text(tx, y + h / 2, t, size, anchor, color, weight)
    def dia(s, cx, cy, w, h, t, size=13, fill=None):
        pts = f"{cx},{cy-h/2} {cx+w/2},{cy} {cx},{cy+h/2} {cx-w/2},{cy}"
        s.o.append(f'<polygon points="{pts}" fill="{fill or C["note"]}" stroke="{C["edge"]}" stroke-width="1.6"/>')
        s.text(cx, cy, t, size)
    def line(s, pts, color="k", arrow=True, dash=False, sw=1.8, both=False):
        d = ' stroke-dasharray="7 4"' if dash else ''
        cc = C[{"k": "edge", "b": "sig", "r": "pwr", "g": "gnd", "o": "warn"}[color]]
        m = f' marker-end="url(#a-{color})"' if arrow else ''
        if both: m += f' marker-start="url(#a-{color})"'
        s.o.append(f'<polyline points="{" ".join(f"{x},{y}" for x, y in pts)}" fill="none" stroke="{cc}" stroke-width="{sw}"{d}{m}/>')
    def label(s, x, y, t, size=12, color="#0f172a"):
        n = max(len(l) for l in str(t).split("\n")); nl = len(str(t).split("\n"))
        w = n * size * 0.6 + 8; h = nl * size * 1.3 + 4
        s.o.append(f'<rect x="{x-w/2:.1f}" y="{y-h/2:.1f}" width="{w:.1f}" height="{h:.1f}" fill="white" fill-opacity="0.92" rx="3"/>')
        s.text(x, y, t, size, "middle", color)
    def title(s, t, sub=None):
        s.text(30, 28, t, 22, "start", weight="bold")
        if sub: s.text(30, 56, sub, 13, "start", "#475569")
    def end(s):
        s.o.append('</svg>'); return "\n".join(s.o)

def flow(title, sub, items, width=1060, notes=None):
    """items: ('start'|'proc'|'dec'|'end'|'loop', text, [side_text]) vertical flow."""
    gap, cx = 34, 330
    y = 100
    pos = []
    for it in items:
        k = it[0]
        h = {"start": 44, "end": 44, "loop": 44}.get(k, None)
        nl = len(it[1].split("\n"))
        if k == "dec": h = max(80, 30 + nl * 18)
        elif h is None: h = max(46, 22 + nl * 18)
        pos.append((y, h)); y += h + gap
    H = y + 30
    s = Svg(width, H)
    s.title(title, sub)
    for i, (it, (y0, h)) in enumerate(zip(items, pos)):
        k, t = it[0], it[1]
        mid = y0 + h / 2
        if k in ("start", "end", "loop"):
            s.box(cx - 150, y0, 300, h, t, fill=C["blue"] if k != "end" else "#e2e8f0", r=22, size=13)
        elif k == "proc":
            s.box(cx - 200, y0, 400, h, t, size=13)
        elif k == "dec":
            s.dia(cx, mid, 420, h, t, 12)
        if len(it) > 2 and it[2]:
            side = it[2]; nlines = len(side.split("\n"))
            sh = max(40, 18 + nlines * 17)
            x0 = cx + (230 if k == "dec" else 215)
            s.box(x0, mid - sh / 2, width - x0 - 20, sh, side, fill=C["note"] if k == "dec" else "#f1f5f9", size=11, r=6, dash=True)
            s.line([(x0 - (20 if k=="dec" else 15), mid), (x0, mid)], "o" if k=="dec" else "g")
        if i + 1 < len(items):
            ny = pos[i + 1][0]
            by = y0 + h
            s.line([(cx, by), (cx, ny)])
            pass
    if items[-1][0] == "loop":
        y0, h = pos[-1]
        ty = pos[1][0] + pos[1][1] / 2
        tx = cx - (210 if items[1][0] == "dec" else 200)
        s.line([(cx - 150, y0 + h / 2), (60, y0 + h / 2), (60, ty), (tx, ty)], "b", dash=True)
        s.label(60, (y0 + ty) / 2, "lặp\nlại", 11)
    if notes:
        s.text(30, H - 14, notes, 11, "start", "#475569")
    return s.end()
