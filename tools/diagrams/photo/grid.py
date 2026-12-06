import sys
from PIL import Image, ImageDraw, ImageFont
def grid(src, out, box=None, step=20, scale=2):
    im = Image.open(src).convert("RGB")
    if box: im = im.crop(box)
    ox, oy = (box[0], box[1]) if box else (0, 0)
    im = im.resize((im.width*scale, im.height*scale), Image.NEAREST)
    d = ImageDraw.Draw(im)
    f = ImageFont.load_default()
    for x in range(0, im.width, step*scale):
        d.line([(x,0),(x,im.height)], fill=(255,0,255) if (x//scale+ox)%100==0 else (0,200,255), width=1)
        if ((x//scale)+ox) % 40 == 0: d.text((x+2,2), str(x//scale+ox), fill=(255,0,0), font=f)
    for y in range(0, im.height, step*scale):
        d.line([(0,y),(im.width,y)], fill=(255,0,255) if (y//scale+oy)%100==0 else (0,200,255), width=1)
        if ((y//scale)+oy) % 40 == 0: d.text((2,y+2), str(y//scale+oy), fill=(255,0,0), font=f)
    im.save(out)
if __name__ == "__main__":
    a = sys.argv
    box = tuple(map(int, a[3].split(","))) if len(a) > 3 else None
    grid(a[1], a[2], box, int(a[4]) if len(a) > 4 else 20, int(a[5]) if len(a) > 5 else 2)
