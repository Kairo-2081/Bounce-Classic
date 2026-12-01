"""
Draws every picture the game uses into assets/images/v2/.

Run from the repository root:  python3 tools/make_art.py
Needs Pillow and numpy. Everything is drawn from scratch: gradients, shapes and noise, drawn
large and scaled down so edges come out smooth.
"""
import math
import os
import random

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

OUT = 'assets/images/v2'
TS = 56          # tile size on screen, pixels
SS = 4           # supersampling factor
W, H = 1280, 720

THEMES = [
    # name, sky top, sky bottom, light (sun/moon), far hills, mid hills, near, brick base, brick light, brick dark, mortar, kind
    dict(name='Sunrise Meadows', top=(86, 170, 236), bot=(255, 222, 170), light=(255, 244, 200), sun=True,
         far=(120, 160, 205), mid=(92, 170, 110), near=(52, 120, 72),
         brick=(204, 78, 46), blight=(238, 128, 78), bdark=(128, 40, 26), mortar=(92, 32, 22), kind='hills'),
    dict(name='Golden Canyon', top=(242, 128, 92), bot=(255, 214, 140), light=(255, 236, 170), sun=True,
         far=(214, 120, 104), mid=(186, 92, 62), near=(132, 58, 40),
         brick=(214, 150, 82), blight=(244, 196, 124), bdark=(150, 92, 46), mortar=(110, 62, 34), kind='mesa'),
    dict(name='Moonlit Forest', top=(18, 28, 64), bot=(70, 68, 128), light=(232, 236, 255), sun=False,
         far=(44, 54, 104), mid=(28, 44, 78), near=(14, 28, 46),
         brick=(98, 120, 104), blight=(144, 170, 140), bdark=(52, 66, 58), mortar=(34, 44, 40), kind='forest'),
    dict(name='Frost Peaks', top=(120, 172, 226), bot=(232, 244, 255), light=(255, 255, 255), sun=True,
         far=(176, 204, 234), mid=(140, 176, 216), near=(96, 136, 186),
         brick=(118, 178, 222), blight=(196, 232, 255), bdark=(66, 114, 166), mortar=(46, 84, 130), kind='peaks'),
    dict(name='Coral Lagoon', top=(46, 188, 214), bot=(206, 246, 236), light=(255, 252, 222), sun=True,
         far=(84, 196, 206), mid=(28, 150, 168), near=(18, 104, 120),
         brick=(240, 120, 120), blight=(255, 176, 160), bdark=(176, 66, 82), mortar=(128, 44, 60), kind='lagoon'),
    dict(name='Neon Skyline', top=(20, 10, 46), bot=(108, 40, 124), light=(255, 120, 220), sun=False,
         far=(54, 28, 96), mid=(34, 18, 66), near=(18, 10, 40),
         brick=(70, 74, 110), blight=(120, 128, 180), bdark=(38, 40, 64), mortar=(255, 70, 190), kind='city'),
    dict(name='Ember Volcano', top=(40, 12, 20), bot=(204, 74, 34), light=(255, 170, 80), sun=False,
         far=(92, 30, 30), mid=(60, 20, 24), near=(32, 12, 16),
         brick=(70, 58, 62), blight=(112, 96, 100), bdark=(36, 28, 32), mortar=(255, 110, 30), kind='volcano'),
    dict(name='Aurora Heights', top=(6, 10, 34), bot=(30, 60, 96), light=(170, 255, 214), sun=False,
         far=(30, 46, 84), mid=(20, 32, 62), near=(10, 18, 40),
         brick=(146, 102, 210), blight=(200, 168, 250), bdark=(86, 54, 140), mortar=(54, 30, 96), kind='aurora'),
]


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(len(a)))


def save(img, path):
    full = os.path.join(OUT, path)
    os.makedirs(os.path.dirname(full), exist_ok=True)
    img.save(full)


def big(w, h, color=(0, 0, 0, 0)):
    return Image.new('RGBA', (w * SS, h * SS), color)


def shrink(img, w, h):
    return img.resize((w, h), Image.LANCZOS)


def noise_field(w, h, scale, seed):
    """Smooth value noise in 0..1, tileable horizontally."""
    rng = np.random.RandomState(seed)
    gw, gh = max(2, int(w / scale)), max(2, int(h / scale) + 2)
    g = rng.rand(gh, gw)
    g = np.concatenate([g, g[:, :1]], axis=1)
    img = Image.fromarray((g * 255).astype(np.uint8)).resize((w + int(w / gw), h), Image.BICUBIC)
    return np.asarray(img).astype(float)[:, :w] / 255.0


def ridge(w, seed, base, amp, rough, period_w=None):
    """A tileable skyline height list for silhouettes (pixel heights from the bottom)."""
    rng = random.Random(seed)
    n = 12
    pts = [rng.random() for _ in range(n)]
    out = []
    for x in range(w):
        t = x / w * n
        i = int(t) % n
        f = t - int(t)
        f = (1 - math.cos(f * math.pi)) / 2
        v = pts[i] * (1 - f) + pts[(i + 1) % n] * f
        v += rough * (math.sin(x / w * math.pi * 2 * 7 + seed) * 0.3 + math.sin(x / w * math.pi * 2 * 19 + seed * 2) * 0.15)
        out.append(base + amp * v)
    return out


# ---------------------------------------------------------------------------------------------
# Backgrounds
# ---------------------------------------------------------------------------------------------

def sky(th, seed):
    a = np.zeros((H, W, 3))
    t = np.linspace(0, 1, H)[:, None]
    t = t ** 0.85
    for c in range(3):
        a[:, :, c] = th['top'][c] + (th['bot'][c] - th['top'][c]) * t
    img = Image.fromarray(a.astype(np.uint8)).convert('RGBA')
    rng = random.Random(seed)
    night = not th['sun']
    if night:
        d = ImageDraw.Draw(img)
        for _ in range(420):
            x, y = rng.randrange(W), rng.randrange(int(H * 0.75))
            b = rng.randrange(120, 256)
            s = 1 if rng.random() < 0.85 else 2
            col = (b, b, min(255, b + 20), 255)
            d.ellipse([x, y, x + s, y + s], fill=col)
    # glow + disc
    glow = big(W // 2, H // 2)
    gd = ImageDraw.Draw(glow)
    cx, cy = (930 // 2) * SS, (190 // 2) * SS
    if th['kind'] == 'volcano':
        cx, cy = (640 // 2) * SS, (470 // 2) * SS
    for r in range(260, 0, -6):
        al = int(70 * (1 - r / 260) ** 2)
        gd.ellipse([cx - r * SS, cy - r * SS, cx + r * SS, cy + r * SS], fill=th['light'] + (al,))
    glow = glow.resize((W, H), Image.LANCZOS)
    img.alpha_composite(glow)
    if th['kind'] != 'volcano' and th['kind'] != 'aurora':
        disc = big(W, H)
        dd = ImageDraw.Draw(disc)
        R = 58 if th['sun'] else 44
        cx, cy = 930 * SS, 190 * SS
        dd.ellipse([cx - R * SS, cy - R * SS, cx + R * SS, cy + R * SS], fill=th['light'] + (255,))
        if not th['sun']:
            # crescent
            dd.ellipse([cx - R * SS + 26 * SS, cy - R * SS - 10 * SS, cx + R * SS + 26 * SS, cy + R * SS - 10 * SS], fill=(0, 0, 0, 0))
        img.alpha_composite(shrink(disc, W, H))
    if th['kind'] == 'aurora':
        aur = np.zeros((H, W, 4))
        xs = np.arange(W)
        for k, (col, ph, y0) in enumerate([((90, 255, 180), 0.0, 170), ((120, 200, 255), 1.7, 230), ((200, 120, 255), 3.1, 130)]):
            yc = y0 + 50 * np.sin(xs / W * math.pi * 2 * 1.5 + ph) + 20 * np.sin(xs / W * math.pi * 2 * 4 + ph * 2)
            ys = np.arange(H)[:, None]
            dist = ys - yc[None, :]
            band = np.exp(-np.clip(dist, 0, None) / 55.0) * np.exp(-np.clip(-dist, 0, None) / 4.0) * (ys < 420)
            curtain = 0.55 + 0.45 * np.sin(xs / W * math.pi * 2 * 23 + ph)[None, :]
            al = band * curtain * 0.42
            for c in range(3):
                aur[:, :, c] = np.where(al > aur[:, :, 3] / 255.0, col[c], aur[:, :, c])
            aur[:, :, 3] = np.maximum(aur[:, :, 3], al * 255)
        img.alpha_composite(Image.fromarray(aur.astype(np.uint8), 'RGBA'))
    # soft clouds / haze
    if th['kind'] in ('hills', 'peaks', 'lagoon', 'mesa'):
        cl = big(W // 2, H // 2)
        cd = ImageDraw.Draw(cl)
        for _ in range(9):
            x = rng.randrange(0, W // 2) * SS
            y = rng.randrange(30, 230) // 2 * SS
            for k in range(6):
                r = rng.randrange(18, 40) * SS
                ox = rng.randrange(-60, 60) * SS
                oy = rng.randrange(-10, 12) * SS
                cd.ellipse([x + ox - r, y + oy - r * 0.7, x + ox + r, y + oy + r * 0.7], fill=(255, 255, 255, 70))
        cl = cl.resize((W, H), Image.LANCZOS).filter(ImageFilter.GaussianBlur(3))
        img.alpha_composite(cl)
    return img.convert('RGB')


def silhouette(th, layer, seed):
    """A tileable layer, drawn bottom-anchored, `hh` tall."""
    kind = th['kind']
    hh = 420 if layer == 'far' else 300
    col = th['far'] if layer == 'far' else th['mid']
    img = big(W, hh)
    d = ImageDraw.Draw(img)
    rng = random.Random(seed)
    S = SS
    if kind in ('hills', 'lagoon'):
        base, amp = (150, 170) if layer == 'far' else (70, 120)
        hs = ridge(W, seed, base, amp, 0.4)
        poly = [(0, hh * S)] + [(x * S, (hh - h) * S) for x, h in enumerate(hs)] + [(W * S, hh * S)]
        d.polygon(poly, fill=col + (255,))
        if layer == 'mid' and kind == 'hills':
            # round trees on the ridge
            for _ in range(26):
                x = rng.randrange(W)
                y = hh - hs[x]
                r = rng.randrange(14, 26)
                tc = lerp(col, (20, 60, 30), 0.35)
                d.rectangle([(x - 3) * S, (y - 4) * S, (x + 3) * S, (y + r) * S], fill=lerp(tc, (60, 40, 30), 0.5) + (255,))
                d.ellipse([(x - r) * S, (y - r * 2) * S, (x + r) * S, (y + 2) * S], fill=tc + (255,))
        if kind == 'lagoon' and layer == 'far':
            # sea band
            d.rectangle([0, (hh - 90) * S, W * S, hh * S], fill=(40, 150, 190, 255))
            for k in range(40):
                y = hh - 90 + k * 2
                d.line([0, y * S, W * S, y * S], fill=(120, 220, 240, 40), width=S)
        if kind == 'lagoon' and layer == 'mid':
            for _ in range(10):
                x = rng.randrange(W)
                y = hh - hs[x]
                h2 = rng.randrange(70, 120)
                lean = rng.randrange(-20, 20)
                d.line([x * S, y * S, (x + lean) * S, (y - h2) * S], fill=(70, 50, 40, 255), width=5 * S)
                cx, cy = x + lean, y - h2
                for a in range(0, 360, 45):
                    ex = cx + math.cos(math.radians(a)) * 38
                    ey = cy + math.sin(math.radians(a)) * 14 + 10
                    d.line([cx * S, cy * S, ex * S, ey * S], fill=(30, 110, 70, 255), width=7 * S)
    elif kind == 'mesa':
        base = 120 if layer == 'far' else 60
        x = 0
        pts = [(0, hh * S)]
        while x < W:
            w2 = rng.randrange(60, 200)
            top = base + rng.randrange(40, 160 if layer == 'far' else 120)
            pts += [(x * S, (hh - base) * S), ((x + 18) * S, (hh - top) * S), ((x + w2 - 18) * S, (hh - top) * S), ((x + w2) * S, (hh - base) * S)]
            x += w2 + rng.randrange(10, 80)
        pts += [(W * S, (hh - base) * S), (W * S, hh * S)]
        d.polygon(pts, fill=col + (255,))
        d.rectangle([0, (hh - base) * S, W * S, hh * S], fill=col + (255,))
        # strata
        for k in range(6):
            y = hh - base - 20 - k * 22
            d.line([0, y * S, W * S, y * S], fill=lerp(col, (255, 220, 180), 0.12) + (90,), width=3 * S)
    elif kind in ('forest',):
        base = 160 if layer == 'far' else 80
        hs = ridge(W, seed, base, 60, 0.3)
        d.polygon([(0, hh * S)] + [(x * S, (hh - h) * S) for x, h in enumerate(hs)] + [(W * S, hh * S)], fill=col + (255,))
        n = 60 if layer == 'far' else 38
        for _ in range(n):
            x = rng.randrange(W)
            y = hh - hs[x] + 10
            h2 = rng.randrange(60, 140) * (0.7 if layer == 'far' else 1.0)
            w2 = h2 * 0.32
            for k in range(4):
                yy = y - h2 * k / 4
                ww = w2 * (1 - k / 5)
                d.polygon([((x - ww) * S, (yy + 10) * S), (x * S, (yy - h2 / 3) * S), ((x + ww) * S, (yy + 10) * S)], fill=col + (255,))
    elif kind in ('peaks',):
        base = 120 if layer == 'far' else 60
        x = -100
        while x < W + 100:
            w2 = rng.randrange(160, 320)
            h2 = rng.randrange(150, 300 if layer == 'far' else 220)
            pk = (x + w2 / 2, hh - base - h2)
            d.polygon([(x * S, hh * S), (pk[0] * S, pk[1] * S), ((x + w2) * S, hh * S)], fill=col + (255,))
            # snow cap
            sc = 0.28
            d.polygon([((pk[0] - w2 * sc / 2) * S, (pk[1] + h2 * sc) * S), (pk[0] * S, pk[1] * S), ((pk[0] + w2 * sc / 2) * S, (pk[1] + h2 * sc) * S),
                       ((pk[0] + w2 * 0.05) * S, (pk[1] + h2 * sc * 0.75) * S), ((pk[0] - w2 * 0.06) * S, (pk[1] + h2 * sc * 0.9) * S)], fill=(248, 252, 255, 255))
            # shade side
            d.polygon([(pk[0] * S, pk[1] * S), ((x + w2) * S, hh * S), ((pk[0] + w2 * 0.1) * S, hh * S)], fill=lerp(col, (40, 60, 100), 0.18) + (255,))
            x += int(w2 * 0.6)
        d.rectangle([0, (hh - base) * S, W * S, hh * S], fill=col + (255,))
    elif kind == 'city':
        base = 60
        x = 0
        win = (255, 210, 120) if layer == 'mid' else (180, 120, 255)
        while x < W:
            w2 = rng.randrange(50, 120)
            h2 = rng.randrange(120, 360 if layer == 'far' else 250)
            top = hh - base - h2
            d.rectangle([x * S, top * S, (x + w2) * S, hh * S], fill=col + (255,))
            if rng.random() < 0.3:
                d.rectangle([(x + w2 / 2 - 3) * S, (top - 40) * S, (x + w2 / 2 + 3) * S, top * S], fill=col + (255,))
                d.ellipse([(x + w2 / 2 - 4) * S, (top - 46) * S, (x + w2 / 2 + 4) * S, (top - 38) * S], fill=(255, 60, 90, 255))
            for wy in range(int(top) + 12, hh - 10, 16):
                for wx in range(x + 8, x + w2 - 8, 12):
                    if rng.random() < 0.35:
                        d.rectangle([wx * S, wy * S, (wx + 5) * S, (wy + 7) * S], fill=win + (200 if layer == 'mid' else 120,))
            x += w2 + rng.randrange(0, 12)
        d.rectangle([0, (hh - base) * S, W * S, hh * S], fill=col + (255,))
    elif kind == 'volcano':
        base = 100 if layer == 'far' else 50
        if layer == 'far':
            cx = 640
            d.polygon([((cx - 420) * S, hh * S), ((cx - 70) * S, (hh - 330) * S), ((cx + 70) * S, (hh - 330) * S), ((cx + 420) * S, hh * S)], fill=col + (255,))
            # lava streaks
            for k in range(5):
                sx = cx - 50 + k * 25
                pts = [(sx * S, (hh - 330) * S)]
                yy = hh - 330
                xx = sx
                while yy < hh:
                    yy += 18
                    xx += rng.randrange(-10, 12)
                    pts.append((xx * S, yy * S))
                d.line(pts, fill=(255, 110, 30, 200), width=4 * S)
        hs = ridge(W, seed, base, 90, 0.5)
        d.polygon([(0, hh * S)] + [(x * S, (hh - h) * S) for x, h in enumerate(hs)] + [(W * S, hh * S)], fill=(col if layer == 'mid' else lerp(col, (0, 0, 0), 0.3)) + (255,))
    elif kind == 'aurora':
        base = 110 if layer == 'far' else 50
        hs = ridge(W, seed, base, 140 if layer == 'far' else 90, 0.7)
        d.polygon([(0, hh * S)] + [(x * S, (hh - h) * S) for x, h in enumerate(hs)] + [(W * S, hh * S)], fill=col + (255,))
        for _ in range(14 if layer == 'mid' else 0):
            x = rng.randrange(W)
            y = hh - hs[x]
            h2 = rng.randrange(30, 70)
            d.polygon([((x - 10) * S, (y + 6) * S), (x * S, (y - h2) * S), ((x + 10) * S, (y + 6) * S)], fill=(150, 255, 220, 160))
    img = shrink(img, W, hh)
    # light haze toward the bottom of far layers so depth reads well
    if layer == 'far':
        a = np.asarray(img).astype(float)
        t = np.linspace(0, 1, hh)[:, None]
        for c in range(3):
            a[:, :, c] = a[:, :, c] * (1 - 0.25 * t) + th['bot'][c] * 0.25 * t
        img = Image.fromarray(a.astype(np.uint8), 'RGBA')
    return img


# ---------------------------------------------------------------------------------------------
# Tiles
# ---------------------------------------------------------------------------------------------

def brick_tile(th, seed):
    S = SS
    s = TS * S
    img = Image.new('RGBA', (s, s), th['mortar'] + (255,))
    d = ImageDraw.Draw(img)
    rng = random.Random(seed)
    rows = 2
    bh = s / rows
    g = 2 * S
    for r in range(rows):
        for k in range(-1, 3):   # two bricks per row, every other row shifted by half a brick
            x0 = k * s / 2 + (s / 4 if r % 2 else 0)
            x1 = x0 + s / 2
            y0 = r * bh
            y1 = y0 + bh
            base = lerp(th['brick'], th['blight'], rng.random() * 0.25)
            d.rounded_rectangle([x0 + g, y0 + g, x1 - g, y1 - g], radius=4 * S, fill=base + (255,))
            # bevel: light top-left, dark bottom-right
            d.rounded_rectangle([x0 + g, y0 + g, x1 - g, y0 + g + 4 * S], radius=3 * S, fill=th['blight'] + (255,))
            d.rectangle([x0 + g, y1 - g - 4 * S, x1 - g, y1 - g], fill=th['bdark'] + (255,))
            d.rounded_rectangle([x0 + g + 2 * S, y0 + g + 3 * S, x1 - g - 2 * S, y1 - g - 4 * S], radius=3 * S, fill=base + (255,))
            # speckles
            for _ in range(10):
                px = rng.uniform(x0 + 6 * S, x1 - 6 * S)
                py = rng.uniform(y0 + 6 * S, y1 - 8 * S)
                rr = rng.uniform(0.6, 1.6) * S
                c = lerp(base, th['bdark'], 0.35)
                d.ellipse([px - rr, py - rr, px + rr, py + rr], fill=c + (255,))
    img = img.resize((TS, TS), Image.LANCZOS)
    if th['kind'] == 'volcano':
        # glowing cracks
        d = ImageDraw.Draw(img)
        for _ in range(2):
            x = rng.randrange(6, TS - 6)
            y = rng.randrange(6, TS - 6)
            pts = [(x, y)]
            for k in range(4):
                x += rng.randrange(-6, 7)
                y += rng.randrange(-6, 7)
                pts.append((x, y))
            d.line(pts, fill=(255, 140, 40, 255), width=1)
    return img


def tri_mask(kind, size):
    m = Image.new('L', (size * SS, size * SS), 0)
    d = ImageDraw.Draw(m)
    s = size * SS
    pts = {'q': [(0, 0), (s, 0), (0, s)], 'z': [(s, 0), (s, s), (0, s)],
           'p': [(0, 0), (s, 0), (s, s)], 'b': [(0, 0), (0, s), (s, s)]}[kind]
    d.polygon(pts, fill=255)
    return m.resize((size, size), Image.LANCZOS)


def slope_tiles(tile, edge_col):
    out = {}
    for k in 'qzpb':
        m = tri_mask(k, TS)
        t = tile.copy()
        t.putalpha(m)
        # bright rim on the slanted edge
        rim = Image.new('RGBA', (TS * SS, TS * SS), (0, 0, 0, 0))
        d = ImageDraw.Draw(rim)
        s = TS * SS
        line = {'q': [(s, 0), (0, s)], 'z': [(s, 0), (0, s)], 'p': [(0, 0), (s, s)], 'b': [(0, 0), (s, s)]}[k]
        d.line(line, fill=edge_col + (255,), width=4 * SS)
        rim = rim.resize((TS, TS), Image.LANCZOS)
        rim.putalpha(Image.fromarray(np.minimum(np.asarray(rim)[:, :, 3], np.asarray(m))))
        t.alpha_composite(rim)
        out[k] = t
    return out


def rubber_tile():
    S = SS
    s = TS * S
    img = Image.new('RGBA', (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([1 * S, 1 * S, s - 1 * S, s - 1 * S], radius=12 * S, fill=(22, 74, 170, 255))
    d.rounded_rectangle([4 * S, 4 * S, s - 4 * S, s - 6 * S], radius=10 * S, fill=(44, 120, 230, 255))
    d.rounded_rectangle([8 * S, 7 * S, s - 8 * S, 22 * S], radius=7 * S, fill=(140, 200, 255, 200))
    d.ellipse([12 * S, 10 * S, 22 * S, 16 * S], fill=(255, 255, 255, 220))
    return img.resize((TS, TS), Image.LANCZOS)


def exit_tile(open_):
    S = SS
    s = TS * S
    img = Image.new('RGBA', (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    if not open_:
        d.rectangle([0, 0, s, s], fill=(70, 72, 90, 255))
        for k in range(0, s, 14 * S):
            d.rectangle([k + 2 * S, 0, k + 8 * S, s], fill=(110, 114, 136, 255))
            d.rectangle([k + 3 * S, 0, k + 4 * S, s], fill=(170, 176, 200, 255))
        d.rectangle([0, 0, s, 4 * S], fill=(40, 40, 52, 255))
        d.rectangle([0, s - 4 * S, s, s], fill=(40, 40, 52, 255))
    else:
        for r in range(28, 0, -1):
            t = r / 28
            c = lerp((255, 255, 210), (120, 255, 200), t)
            d.rectangle([s / 2 - r * S * 1.0, 0, s / 2 + r * S * 1.0, s], fill=c + (int(255 * (1 - t) ** 0.6 * 0.85),))
    return img.resize((TS, TS), Image.LANCZOS)


# ---------------------------------------------------------------------------------------------
# Sprites
# ---------------------------------------------------------------------------------------------

def ball(radius_px, base=(226, 40, 46)):
    S = SS
    size = radius_px * 2 + 4
    img = big(size, size)
    d = ImageDraw.Draw(img)
    c = size * S / 2
    R = radius_px * S
    # shading: concentric circles from dark rim to lighter centre offset
    for k in range(60, 0, -1):
        t = k / 60
        rr = R * t
        ox = -R * 0.22 * (1 - t)
        oy = -R * 0.25 * (1 - t)
        col = lerp((110, 10, 20), base, (1 - t) ** 0.6)
        col = lerp(col, (255, 120, 110), max(0, 0.6 - t) * 0.6)
        d.ellipse([c + ox - rr, c + oy - rr, c + ox + rr, c + oy + rr], fill=col + (255,))
    d.ellipse([c - R, c - R, c + R, c + R], outline=(70, 6, 14, 255), width=int(1.6 * S))
    return shrink(img, size, size)


def ball_shine(radius_px):
    S = SS
    size = radius_px * 2 + 4
    img = big(size, size)
    d = ImageDraw.Draw(img)
    c = size * S / 2
    R = radius_px * S
    d.ellipse([c - R * 0.62, c - R * 0.72, c - R * 0.02, c - R * 0.28], fill=(255, 255, 255, 170))
    d.ellipse([c - R * 0.48, c - R * 0.62, c - R * 0.22, c - R * 0.44], fill=(255, 255, 255, 235))
    return shrink(img, size, size)


def ball_mark(radius_px):
    """A faint seam that turns with the ball so rolling is visible."""
    S = SS
    size = radius_px * 2 + 4
    img = big(size, size)
    d = ImageDraw.Draw(img)
    c = size * S / 2
    R = radius_px * S
    d.arc([c - R * 0.8, c - R * 0.8, c + R * 0.8, c + R * 0.8], 200, 340, fill=(255, 170, 160, 110), width=int(2.2 * S))
    d.arc([c - R * 0.55, c - R * 0.55, c + R * 0.55, c + R * 0.55], 20, 150, fill=(120, 0, 10, 90), width=int(2 * S))
    return shrink(img, size, size)


def ring(length_tiles, vertical, done=False):
    S = SS
    L = int(length_tiles * TS)
    Wd = 24
    img = big(Wd, L)
    d = ImageDraw.Draw(img)
    gold = (255, 210, 40) if not done else (150, 150, 165)
    light = (255, 250, 190) if not done else (220, 220, 230)
    dark = (200, 120, 10) if not done else (100, 100, 115)
    d.ellipse([2 * S, 0, (Wd - 2) * S, L * S], fill=dark + (255,))
    d.ellipse([4 * S, 3 * S, (Wd - 4) * S, (L - 3) * S], fill=gold + (255,))
    d.ellipse([7 * S, 9 * S, (Wd - 7) * S, (L - 9) * S], fill=(0, 0, 0, 0))
    d.arc([5 * S, 4 * S, (Wd - 8) * S, (L - 6) * S], 120, 240, fill=light + (255,), width=2 * S)
    img = shrink(img, Wd, L)
    if not vertical:
        img = img.rotate(90, expand=True)
    return img


# ---------------------------------------------------------------------------------------------
# Shaded metal: thorns and moving spikes are lit per pixel so they read as polished 3D metal.
# Image coordinates: x right, y down, z toward the viewer.
# ---------------------------------------------------------------------------------------------
LIGHT = np.array([-0.42, -0.62, 0.66])
LIGHT = LIGHT / np.linalg.norm(LIGHT)
VIEW = np.array([0.0, 0.0, 1.0])


def _shade(n, base, spec_power=38, spec_amt=1.0, ambient=0.22):
    """n: (..., 3) unit normals. Returns RGB floats 0..255."""
    diff = np.clip((n * LIGHT).sum(-1), 0, 1)
    h = LIGHT + VIEW
    h = h / np.linalg.norm(h)
    spec = np.clip((n * h).sum(-1), 0, 1) ** spec_power
    # a soft second light from below-right keeps the shadow side from going flat
    rim = np.clip((n * np.array([0.55, 0.65, 0.5])).sum(-1), 0, 1) ** 3
    col = np.array(base)[None] * (ambient + (1 - ambient) * diff[..., None])
    col += 255 * spec_amt * spec[..., None]
    col += np.array([120, 150, 200])[None] * 0.35 * rim[..., None]
    return np.clip(col, 0, 255)


class Canvas:
    """Float RGBA canvas at SS times the final size, composited front to back by painter's order."""

    def __init__(self, size):
        self.n = size * SS
        self.rgb = np.zeros((self.n, self.n, 3))
        self.a = np.zeros((self.n, self.n))
        yy, xx = np.mgrid[0:self.n, 0:self.n]
        self.x = (xx + 0.5) / SS
        self.y = (yy + 0.5) / SS

    def paint(self, mask, rgb, alpha=1.0):
        al = mask.astype(float) * alpha
        self.rgb = self.rgb * (1 - al[..., None]) + rgb * al[..., None]
        self.a = self.a * (1 - al) + al

    def image(self):
        out = np.dstack([self.rgb, self.a * 255]).astype(np.uint8)
        img = Image.fromarray(out, 'RGBA')
        return img.resize((self.n // SS, self.n // SS), Image.LANCZOS)


def cone(cv, bx, by, tx, ty, hw, base, spec=1.0):
    """A metal cone from a base centre (bx,by) of half-width hw to a tip (tx,ty)."""
    ax, ay = tx - bx, ty - by
    L = math.hypot(ax, ay)
    ux, uy = ax / L, ay / L            # along the cone
    px, py = -uy, ux                   # across it
    dx, dy = cv.x - bx, cv.y - by
    t = (dx * ux + dy * uy) / L        # 0 at base, 1 at tip
    s = (dx * px + dy * py)
    half = hw * (1 - t)
    inside = (t >= 0) & (t <= 1) & (np.abs(s) <= half)
    sn = np.where(half > 1e-6, s / np.maximum(half, 1e-6), 0)
    sn = np.clip(sn, -1, 1)
    nz = np.sqrt(np.clip(1 - sn ** 2, 0, 1))
    slope = hw / L                     # cones lean their normals toward the tip
    n = np.dstack([px * sn + ux * slope * nz, py * sn + uy * slope * nz, nz])
    n = n / np.linalg.norm(n, axis=-1, keepdims=True)
    col = _shade(n, base, spec_power=46, spec_amt=spec)
    # darker toward the base (contact shadow) and a bright edge line down the ridge
    col *= (0.72 + 0.28 * np.clip(t, 0, 1) ** 0.5)[..., None]
    cv.paint(inside, col)


def sphere(cv, cx, cy, r, base, spec=0.9, power=30):
    dx, dy = (cv.x - cx) / r, (cv.y - cy) / r
    d2 = dx * dx + dy * dy
    inside = d2 <= 1
    nz = np.sqrt(np.clip(1 - d2, 0, 1))
    n = np.dstack([dx, dy, nz])
    col = _shade(n, base, spec_power=power, spec_amt=spec, ambient=0.18)
    cv.paint(inside, col)
    return inside, d2


def soft_disc(cv, cx, cy, r, rgb, alpha, falloff=2.0):
    d = np.hypot(cv.x - cx, cv.y - cy) / r
    al = np.clip(1 - d, 0, 1) ** falloff * alpha
    cv.rgb = cv.rgb * (1 - al[..., None]) + np.array(rgb)[None, None] * al[..., None]
    cv.a = cv.a * (1 - al) + al


STEEL = (176, 186, 210)
GUNMETAL = (70, 76, 96)


def thorn(direction):
    s = TS
    cv = Canvas(s)
    # geometry in the "up" frame, then turned to face its direction (the light stays put)
    rot = {'up': 0, 'right': 90, 'down': 180, 'left': 270}[direction]
    a = math.radians(rot)

    def tr(x, y):
        x -= s / 2; y -= s / 2
        return (s / 2 + x * math.cos(a) - y * math.sin(a), s / 2 + x * math.sin(a) + y * math.cos(a))

    # soft contact shadow on the surface it stands on
    bx, by = tr(s / 2, s - 3)
    soft_disc(cv, bx, by, s * 0.42, (0, 0, 0), 0.35, 1.5)
    # back spikes first, then the tall centre one
    for (x, h, w) in [(s / 2 - 12, 32, 8.5), (s / 2 + 12, 32, 8.5), (s / 2, 48, 10.5)]:
        bx, by = tr(x, s - 7)
        tx, ty = tr(x + (x - s / 2) * 0.12, s - 7 - h)
        cone(cv, bx, by, tx, ty, w, STEEL)
    # base plate: a rounded metal bar
    x0, x1 = 5, s - 5
    y0, y1 = s - 9, s - 1
    # normals across the bar's thickness
    # build the bar in the up frame using inverse transform of pixel coords
    ux = cv.x - s / 2; uy = cv.y - s / 2
    ix = s / 2 + ux * math.cos(-a) - uy * math.sin(-a)
    iy = s / 2 + ux * math.sin(-a) + uy * math.cos(-a)
    inbar = (ix >= x0) & (ix <= x1) & (iy >= y0) & (iy <= y1)
    # rounded ends
    inbar &= ~(((ix < x0 + 4) & (np.hypot(ix - (x0 + 4), iy - (y0 + y1) / 2) > 4)) | ((ix > x1 - 4) & (np.hypot(ix - (x1 - 4), iy - (y0 + y1) / 2) > 4)))
    v = np.clip((iy - (y0 + y1) / 2) / ((y1 - y0) / 2), -1, 1)
    upn = np.dstack([np.zeros_like(v), v, np.sqrt(np.clip(1 - v ** 2, 0, 1))])
    # turn the bar's normals with the thorn
    nx = upn[..., 0] * math.cos(a) - upn[..., 1] * math.sin(a)
    ny = upn[..., 0] * math.sin(a) + upn[..., 1] * math.cos(a)
    n = np.dstack([nx, ny, upn[..., 2]])
    cv.paint(inbar, _shade(n, GUNMETAL, spec_power=24, spec_amt=0.7))
    # two rivets
    for rx in (x0 + 7, x1 - 7):
        cx, cy = tr(rx, (y0 + y1) / 2)
        sphere(cv, cx, cy, 1.9, (200, 205, 220), spec=0.8)
    return cv.image()


def spike_ring(size):
    """The spinning part of a moving spike: twelve chrome spikes around a dark wheel."""
    cv = Canvas(size)
    c = size / 2
    R = size / 2 * 0.97
    r0 = size / 2 * 0.40
    n = 12
    for k in range(n):
        ang = 2 * math.pi * k / n
        bx, by = c + math.cos(ang) * r0 * 0.8, c + math.sin(ang) * r0 * 0.8
        tx, ty = c + math.cos(ang) * R, c + math.sin(ang) * R
        # lit evenly along its ridge so it looks right at any angle
        cone(cv, bx, by, tx, ty, size * 0.085, STEEL, spec=0.55)
    # the wheel under the core
    sphere(cv, c, c, r0 * 1.04, (52, 56, 72), spec=0.2, power=12)
    # notches so the turning reads
    for k in range(n):
        ang = 2 * math.pi * (k + 0.5) / n
        x, y = c + math.cos(ang) * r0 * 0.86, c + math.sin(ang) * r0 * 0.86
        sphere(cv, x, y, size * 0.022, (150, 156, 176), spec=0.3)
    return cv.image()


def spike_core(size):
    """The fixed centre of a moving spike: a glossy dark dome with a glowing red eye."""
    cv = Canvas(size)
    c = size / 2
    r = size / 2 * 0.33
    soft_disc(cv, c, c, r * 1.7, (255, 40, 60), 0.35, 2.0)
    sphere(cv, c, c, r, (64, 68, 88), spec=0.9, power=36)
    inside, d2 = sphere(cv, c, c, r * 0.48, (235, 40, 56), spec=1.0, power=50)
    # glow inside the eye
    soft_disc(cv, c, c + r * 0.12, r * 0.45, (255, 150, 140), 0.55, 1.4)
    return cv.image()


def pump(direction):
    S = SS
    s = TS
    img = big(s, s)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([(s / 2 - 7) * S, 18 * S, (s / 2 + 7) * S, s * S], radius=3 * S, fill=(40, 150, 70, 255))
    d.rectangle([(s / 2 - 3) * S, 18 * S, (s / 2 - 1) * S, s * S], fill=(140, 230, 140, 255))
    d.rounded_rectangle([(s / 2 - 13) * S, 6 * S, (s / 2 + 13) * S, 20 * S], radius=5 * S, fill=(255, 200, 40, 255))
    d.rounded_rectangle([(s / 2 - 10) * S, 8 * S, (s / 2 + 2) * S, 12 * S], radius=2 * S, fill=(255, 245, 180, 255))
    d.polygon([((s / 2 - 6) * S, 6 * S), (s / 2 * S, 0), ((s / 2 + 6) * S, 6 * S)], fill=(255, 140, 40, 255))
    img = shrink(img, s, s)
    rot = {'up': 0, 'left': 90, 'down': 180, 'right': 270}[direction]
    return img.rotate(rot)


def deflator():
    S = SS
    s = TS
    img = big(s, s)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([2 * S, 2 * S, (s - 2) * S, (s - 2) * S], radius=8 * S, fill=(60, 20, 60, 230))
    for k in range(2):
        cx = (14 + k * 28) * S
        d.polygon([(cx - 10 * S, 8 * S), (cx + 10 * S, 8 * S), (cx + 2 * S, s / 2 * S), (cx + 10 * S, (s - 8) * S), (cx - 10 * S, (s - 8) * S), (cx - 2 * S, s / 2 * S)],
                  fill=(255, 120, 40, 255))
        d.polygon([(cx - 6 * S, 11 * S), (cx + 6 * S, 11 * S), (cx, (s / 2 - 3) * S)], fill=(255, 220, 120, 255))
    return shrink(img, s, s)


def checkpoint(active):
    S = SS
    s = TS
    img = big(s, s)
    d = ImageDraw.Draw(img)
    c = s / 2 * S
    if active:
        for r in range(26, 0, -2):
            d.ellipse([c - r * S, c - r * S, c + r * S, c + r * S], fill=(120, 255, 160, int(60 * (1 - r / 26))))
    main = (90, 230, 120) if active else (255, 214, 60)
    lightc = (210, 255, 220) if active else (255, 248, 200)
    darkc = (30, 140, 70) if active else (200, 130, 20)
    pts = [(c, c - 22 * S), (c + 15 * S, c), (c, c + 22 * S), (c - 15 * S, c)]
    d.polygon(pts, fill=darkc + (255,))
    d.polygon([(c, c - 19 * S), (c + 12 * S, c), (c, c + 19 * S), (c - 12 * S, c)], fill=main + (255,))
    d.polygon([(c, c - 19 * S), (c - 12 * S, c), (c, c)], fill=lightc + (255,))
    d.polygon([(c, c), (c + 12 * S, c), (c, c + 19 * S)], fill=darkc + (255,))
    return shrink(img, s, s)


def life_bubble():
    S = SS
    s = TS
    img = big(s, s)
    d = ImageDraw.Draw(img)
    c = s / 2 * S
    R = 21 * S
    d.ellipse([c - R, c - R, c + R, c + R], fill=(140, 220, 255, 90), outline=(200, 245, 255, 255), width=2 * S)
    # small heart inside
    hx, hy = c, c + 2 * S
    d.ellipse([hx - 10 * S, hy - 9 * S, hx, hy + 1 * S], fill=(255, 70, 100, 255))
    d.ellipse([hx, hy - 9 * S, hx + 10 * S, hy + 1 * S], fill=(255, 70, 100, 255))
    d.polygon([(hx - 10 * S, hy - 3 * S), (hx + 10 * S, hy - 3 * S), (hx, hy + 10 * S)], fill=(255, 70, 100, 255))
    d.ellipse([c - 14 * S, c - 16 * S, c - 6 * S, c - 9 * S], fill=(255, 255, 255, 220))
    return shrink(img, s, s)


def power(kind):
    S = SS
    s = TS
    img = big(s, s)
    d = ImageDraw.Draw(img)
    c = s / 2 * S
    col = (150, 110, 255) if kind == 'gravity' else (40, 210, 255)
    d.rounded_rectangle([5 * S, 5 * S, (s - 5) * S, (s - 5) * S], radius=12 * S, fill=lerp(col, (0, 0, 0), 0.45) + (255,))
    d.rounded_rectangle([8 * S, 8 * S, (s - 8) * S, (s - 8) * S], radius=10 * S, fill=col + (255,))
    if kind == 'gravity':
        # feather-light: an up arrow with wings
        d.polygon([(c, 13 * S), (c + 11 * S, 27 * S), (c + 4 * S, 27 * S), (c + 4 * S, 42 * S), (c - 4 * S, 42 * S), (c - 4 * S, 27 * S), (c - 11 * S, 27 * S)], fill=(255, 255, 255, 255))
        d.arc([c - 20 * S, 20 * S, c - 4 * S, 44 * S], 200, 320, fill=(255, 255, 255, 255), width=2 * S)
        d.arc([c + 4 * S, 20 * S, c + 20 * S, 44 * S], 220, 340, fill=(255, 255, 255, 255), width=2 * S)
    else:
        # spring
        for k in range(4):
            y = (38 - k * 7) * S
            d.line([c - 12 * S, y, c + 12 * S, y - 4 * S], fill=(255, 255, 255, 255), width=3 * S)
        d.rectangle([c - 14 * S, 40 * S, c + 14 * S, 44 * S], fill=(255, 255, 255, 255))
        d.rectangle([c - 14 * S, 11 * S, c + 14 * S, 15 * S], fill=(255, 255, 255, 255))
    return shrink(img, s, s)


def icon(kind, size=40):
    S = SS
    img = big(size, size)
    d = ImageDraw.Draw(img)
    c = size / 2 * S
    if kind == 'heart':
        d.ellipse([c - 16 * S, c - 12 * S, c + 1 * S, c + 5 * S], fill=(255, 76, 110, 255))
        d.ellipse([c - 1 * S, c - 12 * S, c + 16 * S, c + 5 * S], fill=(255, 76, 110, 255))
        d.polygon([(c - 15 * S, c - 1 * S), (c + 15 * S, c - 1 * S), (c, c + 16 * S)], fill=(255, 76, 110, 255))
        d.ellipse([c - 11 * S, c - 9 * S, c - 5 * S, c - 4 * S], fill=(255, 210, 220, 255))
    elif kind == 'ring':
        d.ellipse([c - 9 * S, c - 17 * S, c + 9 * S, c + 17 * S], fill=(200, 120, 10, 255))
        d.ellipse([c - 7 * S, c - 15 * S, c + 7 * S, c + 15 * S], fill=(255, 210, 40, 255))
        d.ellipse([c - 3 * S, c - 10 * S, c + 3 * S, c + 10 * S], fill=(0, 0, 0, 0))
    elif kind == 'star':
        pts = []
        for k in range(10):
            a = -math.pi / 2 + math.pi * k / 5
            rr = 17 * S if k % 2 == 0 else 7 * S
            pts.append((c + math.cos(a) * rr, c + math.sin(a) * rr))
        d.polygon(pts, fill=(255, 209, 102, 255))
    elif kind == 'lock':
        d.rounded_rectangle([c - 12 * S, c - 2 * S, c + 12 * S, c + 16 * S], radius=3 * S, fill=(168, 180, 214, 255))
        d.arc([c - 9 * S, c - 16 * S, c + 9 * S, c + 2 * S], 180, 360, fill=(168, 180, 214, 255), width=4 * S)
        d.rectangle([c - 9 * S, c - 8 * S, c - 5 * S, c], fill=(168, 180, 214, 255))
        d.rectangle([c + 5 * S, c - 8 * S, c + 9 * S, c], fill=(168, 180, 214, 255))
        d.ellipse([c - 3 * S, c + 3 * S, c + 3 * S, c + 9 * S], fill=(31, 48, 87, 255))
    return shrink(img, size, size)


def main():
    os.makedirs(OUT, exist_ok=True)
    for i, th in enumerate(THEMES):
        p = f'world{i + 1}'
        save(sky(th, i * 11 + 3), p + '_sky.png')
        save(silhouette(th, 'far', i * 7 + 1), p + '_far.png')
        save(silhouette(th, 'mid', i * 7 + 5), p + '_near.png')
        t = brick_tile(th, i * 13 + 2)
        save(t, p + '_brick.png')
        for k, img in slope_tiles(t, th['blight']).items():
            save(img, f'{p}_slope_{k}.png')
        print('world', i + 1, th['name'])
    rt = rubber_tile()
    save(rt, 'rubber.png')
    for k, img in slope_tiles(rt, (140, 200, 255)).items():
        save(img, f'rubber_slope_{k}.png')
    save(exit_tile(False), 'exit_closed.png')
    save(exit_tile(True), 'exit_open.png')
    rs = int(0.45 * TS)
    rb = int(0.78 * TS)
    save(ball(rs), 'ball_small.png')
    save(ball(rb), 'ball_big.png')
    save(ball_shine(rs), 'ball_small_shine.png')
    save(ball_shine(rb), 'ball_big_shine.png')
    save(ball_mark(rs), 'ball_small_mark.png')
    save(ball_mark(rb), 'ball_big_mark.png')
    for size, tiles in (('small', 2.0), ('big', 3.0)):
        for done in (False, True):
            suffix = '_done' if done else ''
            save(ring(tiles, True, done), f'ring_v_{size}{suffix}.png')
            save(ring(tiles, False, done), f'ring_h_{size}{suffix}.png')
    for dname in ('up', 'down', 'left', 'right'):
        save(thorn(dname), f'thorn_{dname}.png')
        save(pump(dname), f'pump_{dname}.png')
    save(deflator(), 'deflator.png')
    save(checkpoint(False), 'check.png')
    save(checkpoint(True), 'check_on.png')
    save(life_bubble(), 'life.png')
    save(power('gravity'), 'power_gravity.png')
    save(power('jump'), 'power_jump.png')
    for n in (1, 2):
        size = int(n * TS * 0.98)
        save(spike_ring(size), f'spike_{n}.png')
        save(spike_core(size), f'spike_{n}_core.png')
    for k in ('heart', 'ring', 'star', 'lock'):
        save(icon(k), f'icon_{k}.png')
    print('done')


if __name__ == '__main__':
    main()
