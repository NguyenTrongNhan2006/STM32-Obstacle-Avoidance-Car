import cv2, numpy as np, json, base64, io
from PIL import Image
import os, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
BUILD = HERE / "build"
BUILD.mkdir(exist_ok=True)
D = HERE / "photos"
# name: (file, crop box, rotate_cw, display scale, mode)
SPEC = {
 "bluepill": ("bluepill_pinout.png",  (578,96,818,681), False, 1.30, "rect"),
 "hcsr04":   ("hcsr04.jpg",  (20,85,480,395),  False, 0.75, "ff"),
 "gy521":    ("gy521.jpg", (55,15,447,432),  False, 0.60, "ff"),
 "tb6612":   ("tb6612.webp",(505,292,882,725),True,  0.80, "ff"),
 "buck":     ("buck_xl6009.jpg", (0,0,894,471),    False, 0.30, "rect"),
 "buzzer":   ("buzzer_mhfmd.jpg", (60,60,447,420),  False, 0.55, "ff"),
 "cp2102":   ("cp2102.jpg", (0,60,447,430),   False, 0.80, "ff"),
 "battery":  ("battery_4xAA.jpg", (20,20,440,420),  False, 0.55, "ff"),
 "motor":    ("motor_tt.jpg", (0,0,487,410),    False, 0.55, "ff"),
 "oled":     ("oled_ssd1306_spi.png", (105,100,495,490), 180, 0.45, "ff"),
 "button":   ("button.jpg", (80,40,380,330),  False, 0.45, "ff"),
}
out = {}
for k,(f,box,rot,s,mode) in SPEC.items():
    im = Image.open(f"{D}/{f}").convert("RGB").crop(box)
    if rot == 180: im = im.transpose(Image.Transpose.ROTATE_180)
    elif rot: im = im.transpose(Image.Transpose.ROTATE_270)  # 90 deg clockwise
    a = cv2.cvtColor(np.asarray(im), cv2.COLOR_RGB2BGR)
    h, w = a.shape[:2]
    if mode == "gc":
        mask = np.zeros((h,w), np.uint8)
        bg = np.zeros((1,65),np.float64); fg = np.zeros((1,65),np.float64)
        cv2.grabCut(a, mask, (3,3,w-6,h-6), bg, fg, 6, cv2.GC_INIT_WITH_RECT)
        m = np.where((mask==1)|(mask==3), 255, 0).astype(np.uint8)
        # keep largest components (remove specks), soften edge
        n, lab, st, _ = cv2.connectedComponentsWithStats(m)
        keep = np.zeros_like(m)
        if n > 1:
            big = st[1:,cv2.CC_STAT_AREA].max()
            for i in range(1,n):
                if st[i,cv2.CC_STAT_AREA] > 0.02*big: keep[lab==i] = 255
        m = cv2.GaussianBlur(keep,(3,3),0)
    elif mode == "ff":
        rgb = np.asarray(im).astype(int)
        white = ((rgb.min(axis=2) > 222) & ((rgb.max(axis=2)-rgb.min(axis=2)) < 28))
        if k == "buzzer":
            white |= (rgb[...,0] > 170) & (rgb[...,1] > 140) & (rgb[...,2] < 140)
        white = white.astype(np.uint8)
        ff = white.copy()*255
        msk = np.zeros((h+2,w+2),np.uint8)
        bgm = np.zeros((h,w),np.uint8)
        # flood from every white border pixel
        for (x,y) in [(x,0) for x in range(w)]+[(x,h-1) for x in range(w)]+[(0,y) for y in range(h)]+[(w-1,y) for y in range(h)]:
            if white[y,x] and not bgm[y,x]:
                tmp = white.copy()
                n,lab = cv2.connectedComponents(white)
                bgm |= (lab==lab[y,x]).astype(np.uint8)
                break
        n,lab = cv2.connectedComponents(white)
        border = set(lab[0,:])|set(lab[-1,:])|set(lab[:,0])|set(lab[:,-1])
        border.discard(0)
        bgm = np.isin(lab, list(border)) & (white==1)
        m = np.where(bgm,0,255).astype(np.uint8)
        if k == "buzzer":
            yl = (rgb[...,0] > 150) & (rgb[...,1] > 120) & (rgb[...,2] < 150) & (rgb[...,0]-rgb[...,2] > 60)
            m[yl] = 0
            pre = m.copy()
            m = cv2.morphologyEx(m, cv2.MORPH_OPEN, np.ones((5,5),np.uint8))
            m[180:265, 290:387] = pre[180:265, 290:387]  # keep thin pin tips
        n, lab2, st, _ = cv2.connectedComponentsWithStats(m)
        keep = np.zeros_like(m)
        if n > 1:
            big = st[1:,cv2.CC_STAT_AREA].max()
            for i in range(1,n):
                if st[i,cv2.CC_STAT_AREA] > 0.004*big: keep[lab2==i] = 255
        m = cv2.GaussianBlur(keep,(3,3),0)
    else:
        m = np.full((h,w),255,np.uint8)
    rgba = np.dstack([np.asarray(im), m])
    pil = Image.fromarray(rgba, "RGBA")
    dw, dh = round(w*s), round(h*s)
    pil2 = pil.resize((dw*2, dh*2), Image.LANCZOS)   # 2x for sharpness
    pil2.save(BUILD / f"cut_{k}.png")
    buf = io.BytesIO(); pil2.save(buf, "WEBP", quality=82, method=6)
    out[k] = dict(w=dw, h=dh, b64=base64.b64encode(buf.getvalue()).decode(), bytes=len(buf.getvalue()))
    print(k, dw, dh, len(buf.getvalue()))
json.dump(out, open(BUILD / "imgs.json", "w"))
