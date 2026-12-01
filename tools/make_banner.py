"""Erzeugt docs/media/banner.png aus Screenshot und Projektfont.

Pillow ist die einzige zusätzliche Abhängigkeit und wird nur für dieses
Werkzeug gebraucht; der Spiel-Build bleibt bei der Standardbibliothek.
Installation und Aufruf stehen in tools/README.md.
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "docs" / "media" / "banner.png"
SHOT = ROOT / "docs" / "media" / "gameplay-siedlung.png"
FONT = ROOT / "assets" / "fonts" / "PixelOperator.ttf"

INK = (239, 233, 221)
MUTED = (207, 198, 180)
DIM = (143, 135, 121)
AMBER = (211, 164, 104)
BG = (20, 19, 15)
FRAME = (58, 53, 44)

W, H = 1600, 420
img = Image.new("RGB", (W, H), BG)

overlay = Image.new("RGBA", (W, H), (0, 0, 0, 0))
odraw = ImageDraw.Draw(overlay)
for x in range(0, W, 16):
    odraw.line([(x, 0), (x, H)], fill=(255, 255, 255, 9))
for y in range(0, H, 16):
    odraw.line([(0, y), (W, y)], fill=(255, 255, 255, 9))
img = Image.alpha_composite(img.convert("RGBA"), overlay).convert("RGB")
draw = ImageDraw.Draw(img)


def tracked(d, xy, text, font, fill, spacing=0):
    x, y = xy
    for char in text:
        d.text((x, y), char, font=font, fill=fill)
        x += font.getlength(char) + spacing
    return x


def font(size):
    return ImageFont.truetype(str(FONT), size)


tracked(draw, (64, 40), "PRE-0.1  ·  KEIN RELEASE", font(14), AMBER, 3)
tracked(draw, (60, 78), "WHERE WE ARE", font(104), INK, 2)

sub_size = 21
sub_font = font(sub_size)
lines = [
    "Eine Siedlung ohne Ziel. Sie endet, wenn kein Bewohner mehr lebt.",
    "Bis dahin sammelst du Beeren. Du bist nicht der Mittelpunkt.",
]
max_width = 850
while max(sub_font.getlength(line) for line in lines) > max_width and sub_size > 15:
    sub_size -= 1
    sub_font = font(sub_size)

y = 224
for line in lines:
    draw.text((64, y), line, font=sub_font, fill=MUTED)
    y += int(sub_size * 1.55)

draw.rectangle([64, 318, 168, 322], fill=AMBER)
tracked(draw, (64, 356), "5 BEWOHNER   ·   60 JAHRE VORGESCHICHTE   ·   12 REGIONEN   ·   KEIN FORSCHUNGSBAUM",
        font(12), DIM, 1)

shot = Image.open(SHOT).convert("RGB")
world = shot.crop((18, 100, 978, 640)).resize((600, 338), Image.Resampling.NEAREST)
frame_x, frame_y = 940, 38
draw.rectangle([frame_x - 4, frame_y - 4, frame_x + 602, frame_y + 342], fill=(0, 0, 0))
draw.rectangle([frame_x - 2, frame_y - 2, frame_x + 600, frame_y + 340], fill=FRAME)
img.paste(world, (frame_x, frame_y))
tracked(draw, (frame_x, 12), "SIEDLUNG · TAG 2 · 100 %", font(12), DIM, 1)
tracked(draw, (frame_x + 432, 392), "PRE-0.1  ·  2026", font(12), AMBER, 1)

OUT.parent.mkdir(parents=True, exist_ok=True)
img.save(OUT, optimize=True)
print(f"{OUT.relative_to(ROOT)} {OUT.stat().st_size} Bytes")
