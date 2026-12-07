# Hochformat-Reel (1080x1920) fuer den Sektions-Zoom von The One 2.6
import subprocess, math
from PIL import Image, ImageDraw, ImageFont, ImageFilter

FPS, W, H = 30, 1080, 1920
TOTAL, GUI_UNTIL = 55.0, 50.0
BEAT = 0.5
FR = "out2/frames/%04d.jpg"
FONT = "/usr/share/fonts/opentype/inter/"
def font(w, s): return ImageFont.truetype(FONT + {"black": "Inter-Black.otf", "bold": "Inter-Bold.otf", "med": "Inter-Medium.otf", "semi": "Inter-SemiBold.otf"}[w], s)
OR, BL, TXT, DIM, BG = (255, 138, 61), (90, 169, 255), (236, 238, 242), (150, 156, 168), (13, 14, 17)

FW = 1040                                  # Breite des Plugin-Bilds im Video
SC = FW / 2200.0
FY = 660                                   # obere Kante des Plugin-Bilds

zooms = [(float(b) * BEAT, int(g)) for b, g in (l.split() for l in open("out2/zooms.txt") if l.strip())]

def cell(i):   # Zoom-Knopf in Design-Einheiten (wie ZoomBar::cell)
    x = 104.0
    for k in range(i): x += (60.0 if k == 0 else 118.0) + 6.0
    w = 60.0 if i == 0 else 118.0
    return x, 5.0, w, 20.0

CAPS = [  # start, ende, titel, untertitel, farbe
    (0, 4, "ONE BIG PANEL", "every control on the surface", OR),
    (4, 8, "SMALL SCREEN?", "zoom into any section", BL),
    (8, 14, "OSCILLATORS", "one click on the zoom bar", BL),
    (14, 20, "VOICE · CHORD", "big enough for a MacBook", BL),
    (20, 26, "MIXER · FILTER", "every knob stays live", BL),
    (26, 30, "ENVELOPES", "", BL),
    (30, 36, "FX", "with the Dub Delay", BL),
    (36, 46, "OUT · SEQ", "fully playable while zoomed", OR),
    (46, 50, "BACK TO ALL", "Esc, ALL or double-click", BL),
]

def ease(t): t = max(0.0, min(1.0, t)); return t * t * (3 - 2 * t)

def cursor_pos(t):
    """Mauszeiger: faehrt vor jedem Zoom zum Knopf und klickt."""
    prev = (1500.0, 500.0)
    for zt, g in zooms:
        x, y, w, h = cell(g); target = (x + w * 0.5, y + h * 0.6)
        if t < zt - 1.2: return prev, False
        if t < zt: return tuple(prev[i] + (target[i] - prev[i]) * ease((t - (zt - 1.2)) / 1.0) for i in range(2)), False
        if t < zt + 0.25: return target, True
        prev = (target[0] + 40, target[1] + 260)
        if t < zt + 1.0: return tuple(target[i] + (prev[i] - target[i]) * ease((t - zt - 0.25) / 0.75) for i in range(2)), False
    return prev, False

def draw_cursor(d, x, y, click):
    pts = [(0, 0), (0, 34), (9, 26), (15, 40), (21, 37), (15, 24), (27, 24)]
    poly = [(x + px, y + py) for px, py in pts]
    if click:
        d.ellipse([x - 26, y - 26, x + 26, y + 26], outline=BL + (255,), width=4)
    d.polygon(poly, fill=(255, 255, 255), outline=(0, 0, 0))

def centered(d, y, text, f, fill):
    w = d.textlength(text, font=f); d.text(((W - w) / 2, y), text, font=f, fill=fill)

bg = Image.new("RGB", (W, H), BG)
gd = ImageDraw.Draw(bg)
for i in range(H):   # leichter Verlauf
    c = int(13 + 10 * (1 - i / H)); gd.line([(0, i), (W, i)], fill=(c, c + 1, c + 4))

ff = subprocess.Popen(["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-r", str(FPS), "-i", "-",
                       "-c:v", "libx264", "-preset", "veryfast", "-crf", "18", "-pix_fmt", "yuv420p", "video_tmp.mp4"], stdin=subprocess.PIPE)
N = int(TOTAL * FPS)
last = None
for f in range(N):
    t = f / FPS
    im = bg.copy(); d = ImageDraw.Draw(im, "RGBA")
    if t < GUI_UNTIL:
        fr = Image.open(FR % f).convert("RGB")
        fh = int(fr.height * SC)
        fr = fr.resize((FW, fh), Image.LANCZOS)
        x0 = (W - FW) // 2
        sh = Image.new("RGBA", (FW + 80, fh + 80), (0, 0, 0, 0)); ImageDraw.Draw(sh).rounded_rectangle([40, 40, FW + 40, fh + 40], 16, fill=(0, 0, 0, 200))
        im.paste(sh.filter(ImageFilter.GaussianBlur(22)), (x0 - 40, FY - 30), sh.filter(ImageFilter.GaussianBlur(22)))
        mask = Image.new("L", (FW, fh), 0); ImageDraw.Draw(mask).rounded_rectangle([0, 0, FW - 1, fh - 1], 12, fill=255)
        im.paste(fr, (x0, FY), mask)
        d = ImageDraw.Draw(im, "RGBA")
        (cx, cy), click = cursor_pos(t)
        draw_cursor(d, x0 + cx * SC, FY + cy * SC, click)
        # Kopf
        centered(d, 230, "THE ONE", font("black", 128), OR)
        centered(d, 390, "v2.6  ·  SECTION ZOOM", font("semi", 44), TXT)
        # Untertitel
        for a, b, ti, sub, col in CAPS:
            if a <= t < b:
                al = min(1.0, (t - a) / 0.35, (b - t) / 0.35)
                al = int(255 * max(0.0, al))
                centered(d, FY + fh + 120, ti, font("black", 84), col + (al,))
                if sub: centered(d, FY + fh + 230, sub, font("med", 42), DIM + (al,))
        centered(d, H - 150, "Dani Koenig", font("semi", 34), DIM)
    else:
        u = min(1.0, (t - GUI_UNTIL) / 0.6)
        al = int(255 * u)
        centered(d, 560, "THE ONE", font("black", 150), OR + (al,))
        centered(d, 760, "v2.6", font("semi", 64), TXT + (al,))
        centered(d, 900, "section zoom for small screens", font("med", 44), TXT + (al,))
        centered(d, 960, "43 factory presets  ·  Dub Delay", font("med", 44), DIM + (al,))
        centered(d, 1120, "FREE DOWNLOAD", font("black", 76), BL + (al,))
        centered(d, 1220, "VST3  ·  AU  ·  CLAP  ·  Mac", font("semi", 44), TXT + (al,))
        centered(d, 1300, "danikoenig.github.io/plugins", font("med", 40), DIM + (al,))
        centered(d, H - 150, "Dani Koenig", font("semi", 34), DIM + (al,))
    ff.stdin.write(im.tobytes())
ff.stdin.close(); ff.wait()
print("ok")
