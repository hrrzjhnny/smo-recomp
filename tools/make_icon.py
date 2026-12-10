"""SMO-Recomp's icon: docs/icon/icon_1024.png (window icon at run time), docs/icon/icon.ico (the .exe's) and
docs/icon/icon.icns (macOS bundle).
An original emblem: a red cap with two eyes on a round navy badge with a gold ring, over the start screen's dusk sky
(runtime/ui/launcher.mm draw_art / logo draw the same things). Drawn from circles and rectangles only - no game
artwork, logo, lettering or character design is copied. Needs Pillow.
Usage: python tools/make_icon.py
"""
import os

from PIL import Image, ImageDraw

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
S = 4096  # drawn at 4x, downsampled (anti-aliasing)
M, R = 400, 720  # margin and corner radius of the rounded square (at 4x)
GOLD = (242, 181, 68)
NAVY = (16, 28, 52)
RED, RED_DARK = (220, 52, 52), (176, 34, 40)


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(len(a)))


def vgradient(w, h, stops):
    """A vertical gradient through (position 0..1, colour) stops: one column, stretched."""
    col = Image.new('RGBA', (1, h))
    px = col.load()
    for y in range(h):
        t = y / (h - 1)
        for (p0, c0), (p1, c1) in zip(stops, stops[1:]):
            if p0 <= t <= p1:
                px[0, y] = lerp(c0, c1, (t - p0) / ((p1 - p0) or 1)) + (255,)
                break
    return col.resize((w, h))


def main():
    w = h = S - 2 * M
    # the square: the start screen's dusk (navy to a warm horizon)
    art = vgradient(w, h, [(0, (8, 18, 44)), (0.55, (22, 48, 92)), (0.85, (176, 104, 98)), (1, (242, 168, 92))])
    d = ImageDraw.Draw(art)
    cx, cy, r = w // 2, h // 2, int(w * 0.40)
    # the badge: navy disc, gold ring
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=NAVY + (255,))
    ring = int(r * 0.07)
    d.ellipse((cx - r + ring // 2, cy - r + ring // 2, cx + r - ring // 2, cy + r - ring // 2), outline=GOLD + (255,),
              width=ring)
    # the cap (in units of the badge's radius): a half dome and a brim reaching out to the right
    u = r / 15
    dx, dy, dr = cx - 1 * u, cy + 2.5 * u, 9 * u
    d.pieslice((dx - dr, dy - dr, dx + dr, dy + dr), 180, 360, fill=RED + (255,))
    d.rounded_rectangle((cx - 10.5 * u, cy + 2 * u, cx + 11.5 * u, cy + 5.5 * u), radius=int(1.8 * u),
                        fill=RED_DARK + (255,))
    # a band of light along the dome's top (a highlight)
    d.arc((dx - dr * 0.8, dy - dr * 0.8, dx + dr * 0.8, dy + dr * 0.8), 205, 260, fill=(255, 128, 120, 255),
          width=int(0.9 * u))
    # the eyes
    for ex in (cx - 4 * u, cx + 1 * u):
        ey = cy - 1.8 * u
        d.ellipse((ex - 1.6 * u, ey - 2.4 * u, ex + 1.6 * u, ey + 2.4 * u), fill=(255, 255, 255, 255))
        d.ellipse((ex - 0.4 * u, ey - 0.4 * u, ex + 1.2 * u, ey + 1.6 * u), fill=(20, 24, 40, 255))

    # rounded square with a thin gold edge, on a transparent canvas
    shape = Image.new('L', (w, h), 0)
    ImageDraw.Draw(shape).rounded_rectangle((0, 0, w - 1, h - 1), R, fill=255)
    edge = Image.new('RGBA', (w, h), (0, 0, 0, 0))
    ImageDraw.Draw(edge).rounded_rectangle((14, 14, w - 15, h - 15), R - 14, outline=GOLD + (120,), width=28)
    art.alpha_composite(edge)
    out = Image.new('RGBA', (S, S), (0, 0, 0, 0))
    out.paste(art, (M, M), shape)
    out = out.resize((1024, 1024), Image.LANCZOS)
    icon_dir = os.path.join(ROOT, 'docs', 'icon')
    out.save(os.path.join(icon_dir, 'icon_1024.png'))
    out.save(os.path.join(icon_dir, 'icon.ico'), sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128),
                                                       (256, 256)])
    out.save(os.path.join(icon_dir, 'icon.icns'))
    print('docs/icon/icon_1024.png, docs/icon/icon.ico, docs/icon/icon.icns')


if __name__ == '__main__':
    main()
