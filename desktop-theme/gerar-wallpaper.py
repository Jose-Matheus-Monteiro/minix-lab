# Generates a 1920x1200 dark "Nord" style wallpaper with a subtle MINIX 3 mark.
import sys, math
from PIL import Image, ImageDraw, ImageFont, ImageFilter
W, H = 1920, 1200
out = sys.argv[1]
top, bottom = (36, 42, 56), (22, 26, 36)          # vertical gradient
img = Image.new("RGB", (W, H))
px = img.load()
for y in range(H):
    t = y / (H - 1)
    c = tuple(int(top[i] + (bottom[i] - top[i]) * t) for i in range(3))
    for x in range(W):
        px[x, y] = c
# soft glows (frost blue and aurora green), blurred
glow = Image.new("RGB", (W, H), (0, 0, 0))
g = ImageDraw.Draw(glow)
g.ellipse((1050, 250, 1950, 1150), fill=(60, 95, 120))
g.ellipse((-300, -350, 700, 550), fill=(45, 70, 95))
glow = glow.filter(ImageFilter.GaussianBlur(220))
img = Image.blend(img, Image.eval(glow, lambda v: v), 0.0)
img = Image.composite(img, img, Image.new("L", (W, H), 255))
from PIL import ImageChops
img = ImageChops.add(img, glow.point(lambda v: int(v * 0.55)))
# thin concentric arcs, very faint
arcs = Image.new("L", (W, H), 0)
a = ImageDraw.Draw(arcs)
cx, cy = 1500, 700
for r in range(180, 900, 90):
    a.ellipse((cx - r, cy - r, cx + r, cy + r), outline=28, width=2)
arcs = arcs.filter(ImageFilter.GaussianBlur(1))
img = Image.composite(Image.new("RGB", (W, H), (136, 192, 208)), img, arcs)
# text mark (left out with --sem-texto: the login screen draws its own box)
d = ImageDraw.Draw(img)
bold = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 150)
light = ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", 32)
if "--sem-texto" not in sys.argv:
    d.text((1500, 640), "MINIX 3", font=bold, fill=(216, 222, 233), anchor="mm")
    d.text((1500, 745), "microkernel  ·  reliable  ·  self-healing", font=light, fill=(136, 192, 208), anchor="mm")
img.save(out, optimize=True)
print(out)
