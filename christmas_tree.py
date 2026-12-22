"""
christmas_tree.py
A 3D Christmas tree made of 9,253 letters, built line by line.

Run:  pip install pygame numpy
      python christmas_tree.py

Merry Christmas!
"""
import argparse
import math
import sys

import numpy as np
import pygame

# ---------------------------------------------------------------- parameters
WIDTH, HEIGHT = 960, 1080
TOTAL_LETTERS = 9253
LIGHT_COUNT = 170
FPS = 60

BLACK = (0, 0, 0)
GOLD = (232, 196, 118)
CREAM = (245, 234, 210)
TREE_CHARS = "&%+xoU>-=*#"
rng = np.random.default_rng(20261225)


def radius_at(t):
    """Tree radius at height t (0 = top, 1 = bottom), with layered branches."""
    tier = np.mod(t * 6.5, 1.0)
    return (0.05 + 0.95 * t) * (0.86 + 0.20 * tier)


# ---------------------------------------------------------------- build points
# kind: 0 tree, 1 garland, 2 light, 3 bauble, 4 trunk, 5 gift
points = []  # (t, angle, radius, char, kind, color, order)


def add(t, angle, radius, char, kind, color=0, order=0.0):
    points.append((t, angle, radius, char, kind, color, order))


# garland: two thick gold strands of >>>>> spiralling around the tree
GARLAND_N = 850
for i in range(GARLAND_N):
    t = 0.07 + 0.89 * i / GARLAND_N
    add(t, t * math.tau * 5.5, radius_at(t) * 1.03, ">", 1, order=i / GARLAND_N)
    add(t + 0.016, t * math.tau * 5.5, radius_at(t) * 1.03, ">", 1,
        order=i / GARLAND_N)

# 170 twinkling lights
for i in range(LIGHT_COUNT):
    t = 0.08 + 0.88 * rng.random() ** 0.8
    add(t, rng.random() * math.tau, radius_at(t) * 1.03, "*", 2,
        order=float(t))

# red / blue baubles, each a little cluster of x
BAUBLES = [(0.30, 0.4, 0), (0.42, 2.6, 1), (0.50, 5.2, 0), (0.58, 1.4, 1),
           (0.64, 3.8, 0), (0.72, 0.1, 1), (0.76, 2.2, 0), (0.82, 4.6, 1),
           (0.86, 1.0, 0), (0.90, 3.2, 0), (0.68, 5.7, 1), (0.38, 4.1, 1)]
bauble_cells = [(dx, dy) for dy in range(-3, 4) for dx in range(-3, 4)
                if dx * dx + dy * dy <= 10]
for idx, (t, ang, color) in enumerate(BAUBLES):
    for dx, dy in bauble_cells:
        add(t + dy * 0.008, ang + dx * 0.038, radius_at(t), "x", 3,
            color=color, order=idx / len(BAUBLES))

# trunk: a thick, tapered trunk of brown letters at the base
trunk_n = 0
for row in range(9):
    half = 5 + row // 3                      # wider towards the ground
    for col in range(-half, half + 1):
        shade = 0 if col < -half // 2 else (1 if col <= half // 2 else 2)
        add(1.0 + row * 0.015, col * 0.011, 0,
            "|" if col % 2 == 0 else "#", 4, color=shade, order=row / 9)
        trunk_n += 1

# gifts under the tree: lid, ribbon cross, bow and shaded sides,
# drawn as flat letter grids (angle/radius fields reused as x/y offsets)
gift_n = 0
for cx, w, h, color in [(-0.33, 18, 13, 2), (0.24, 21, 15, 0), (0.45, 14, 10, 3)]:
    for ry in range(h + 2):                  # +2 rows for the bow
        for rx in range(w):
            if ry == h + 1:                  # bow loops
                if rx not in (w // 2 - 2, w // 2 - 1, w // 2 + 1, w // 2 + 2):
                    continue
                ch, col = "%", 1
            elif ry == h:                    # bow knot
                if rx not in (w // 2 - 1, w // 2, w // 2 + 1):
                    continue
                ch, col = "o", 1
            elif ry == h - 1:                # lid, slightly wider look
                ch, col = ("+", 1) if abs(rx - w // 2) <= 1 else ("#", color)
            elif abs(rx - w // 2) <= 1 or ry == h // 2:   # ribbon cross
                ch, col = "+", 1
            elif rx == 0 or rx == w - 1:     # shaded edges
                ch, col = "x", color + 10
            else:
                ch, col = "x", color
            add(1.075 - ry * 0.0095, cx + (rx - w / 2) * 0.0085, 0,
                ch, 5, color=col, order=ry / (h + 2))
            gift_n += 1

# tree body fills the rest, so the total is exactly 9,253 letters
tree_n = TOTAL_LETTERS - GARLAND_N * 2 - LIGHT_COUNT \
    - len(BAUBLES) * len(bauble_cells) - trunk_n - gift_n
t_all = rng.random(tree_n) ** 0.72
for t in t_all:
    add(float(t), rng.random() * math.tau,
        float(radius_at(t) * (0.78 + 0.24 * rng.random())),
        TREE_CHARS[rng.integers(len(TREE_CHARS))], 0, order=float(t))

P = np.array([(p[0], p[1], p[2], p[4], p[5], p[6]) for p in points], dtype=float)
CHARS = [p[3] for p in points]
assert len(points) == TOTAL_LETTERS, len(points)

# snow
SNOW = np.column_stack([rng.random(160) * WIDTH, rng.random(160) * HEIGHT,
                        rng.random(160) * 1.8 + 0.6, rng.random(160) * math.tau])


# ---------------------------------------------------------------- drawing
def clamp01(x):
    return max(0.0, min(1.0, x))


def stage(elapsed, start, dur):
    return clamp01((elapsed - start) / dur)


class Renderer:
    def __init__(self, screen):
        self.screen = screen
        self.font = pygame.font.SysFont("consolas,menlo,monospace", 17)
        self.font_small = pygame.font.SysFont("consolas,menlo,monospace", 15)
        self.font_big = pygame.font.SysFont("arial,helvetica", 58, bold=True)
        self.font_zh = pygame.font.SysFont(
            "microsoftyahei,pingfangtc,notosanscjktc,arial", 30, bold=True)
        self.cache = {}

    def glyph(self, char, color, size=17):
        key = (char, color, size)
        if key not in self.cache:
            font = self.font if size == 17 else pygame.font.SysFont(
                "consolas,menlo,monospace", size, bold=True)
            self.cache[key] = font.render(char, True, color)
        return self.cache[key]

    def draw(self, elapsed):
        s = self.screen
        s.fill(BLACK)
        rotation = 0.6 + elapsed * 0.22

        # snow / stars
        for x, y, size, phase in SNOW:
            yy = (y + elapsed * 14) % HEIGHT
            tw = 0.35 + 0.65 * abs(math.sin(elapsed * 1.4 + phase))
            c = int(235 * tw)
            pygame.draw.circle(s, (c, c, c), (x + math.sin(elapsed + phase) * 8, yy), size)

        # generation timeline: trunk -> foliage bottom-up, line by line ->
        # garland -> baubles -> lights -> gifts -> star -> blessing
        p_trunk = stage(elapsed, 0.2, 0.8)
        p_tree = stage(elapsed, 1.0, 5.0)      # rows appear bottom -> top
        p_garland = stage(elapsed, 6.0, 1.4)
        p_bauble = stage(elapsed, 7.4, 1.2)
        p_lights = stage(elapsed, 8.6, 1.0)
        p_gifts = stage(elapsed, 9.6, 0.7)
        p_star = stage(elapsed, 10.3, 0.6)
        p_text = stage(elapsed, 10.9, 1.8)

        cx, top_y, tree_h = WIDTH / 2, 212, 735
        max_r = tree_h * 0.40

        t, ang, rad, kind, color, order = P.T
        a = ang + rotation
        x3 = np.cos(a) * rad
        z3 = np.sin(a) * rad
        xs = cx + x3 * max_r
        ys = top_y + t * tree_h
        # flat gift letters: angle/radius fields hold x/y offsets
        flat = (kind == 5) | (kind == 4)
        xs = np.where(flat, cx + ang * tree_h, xs)
        ys = np.where(flat, top_y + t * tree_h, ys)

        visible = np.zeros(len(P), dtype=bool)
        # foliage: a row is visible once generation has reached its height
        visible |= (kind == 0) & (t >= 1.0 - p_tree)
        visible |= (kind == 1) & (order <= p_garland) & (p_garland > 0)
        visible |= (kind == 2) & (order >= 1.0 - p_lights) & (p_lights > 0)
        visible |= (kind == 3) & (order <= p_bauble) & (p_bauble > 0) & (z3 > -0.05)
        visible |= (kind == 4) & (order <= p_trunk) & (p_trunk > 0)
        visible |= (kind == 5) & (order <= p_gifts) & (p_gifts > 0)

        idx = np.flatnonzero(visible)
        idx = idx[np.argsort(np.where(kind[idx] == 5, 9, z3[idx]))]  # far first, gifts front
        lights_on = 0
        for i in idx:
            k = int(kind[i])
            front = 0.5 + 0.5 * (z3[i] / rad[i] if rad[i] > 0.001 else 0)
            if k == 0:
                b = front ** 1.6
                col = (int(18 + 70 * b), int(70 + 165 * b), int(30 + 55 * b))
                glyph = self.glyph(CHARS[i], col)
            elif k == 1:
                col = [(160, 120, 40), (219, 176, 72), (250, 214, 110),
                       (255, 242, 196)][min(3, int(front * 4))]
                glyph = self.glyph(">", col, size=21)
            elif k == 2:
                lights_on += 1
                tw = 0.5 + 0.5 * math.sin(elapsed * 3.5 + i)
                col = (255, 233, 168) if tw > 0.55 else (217, 168, 62)
                pygame.draw.circle(s, (90, 70, 20), (xs[i], ys[i]), 7)
                glyph = self.glyph("*", col, size=20)
            elif k == 3:
                pal = [(125, 20, 14), (179, 36, 26), (224, 68, 47), (255, 138, 112)] \
                    if color[i] == 0 else \
                    [(18, 58, 125), (29, 95, 196), (63, 140, 255), (168, 210, 255)]
                glyph = self.glyph("x", pal[min(3, int(front * 4))], size=15)
            elif k == 4:
                bark = [(84, 52, 26), (128, 84, 42), (168, 116, 64)]
                glyph = self.glyph(CHARS[i], bark[int(color[i]) % 3], size=20)
            else:
                pal = [(204, 42, 32), (246, 216, 142), (238, 234, 224),
                       (38, 150, 160)]
                c = int(color[i])
                col = pal[c] if c < 10 else tuple(int(v * 0.62) for v in pal[c - 10])
                glyph = self.glyph(CHARS[i], col, size=16)
            s.blit(glyph, (xs[i] - glyph.get_width() / 2,
                           ys[i] - glyph.get_height() / 2))

        # star on top
        if p_star > 0:
            scale = p_star * (1 + 0.08 * math.sin(elapsed * 4))
            pts = []
            for j in range(10):
                r = (46 if j % 2 == 0 else 19) * scale
                aa = -math.pi / 2 + j * math.pi / 5
                pts.append((cx + r * math.cos(aa), top_y - 34 + r * math.sin(aa)))
            pygame.draw.circle(s, (80, 64, 16), (cx, top_y - 34), int(58 * scale))
            pygame.draw.polygon(s, (255, 214, 80), pts)

        # blessing, typed out letter by letter in colours
        if p_text > 0:
            text = "MERRY CHRISTMAS!"
            shown = int(len(text) * p_text)
            colors = [(255, 107, 94), (255, 214, 80), (126, 224, 138),
                      (110, 198, 255), (255, 157, 226)]
            widths = [self.font_big.size(ch)[0] for ch in text]
            x = cx - sum(widths) / 2
            for j, ch in enumerate(text[:shown]):
                surf = self.font_big.render(ch, True, colors[j % len(colors)])
                s.blit(surf, (x, 26))
                x += widths[j]
            if p_text > 0.75:
                zh = self.font_zh.render("聖誕節快樂", True, GOLD)
                s.blit(zh, (cx - zh.get_width() / 2, 92))

        # status line, like the video
        deg = math.degrees(rotation) % 360
        generated = int(np.count_nonzero(
            visible | ((kind == 3) & (order <= p_bauble) & (p_bauble > 0))))
        status = (f"rotation {deg:5.1f}°   lights {lights_on}   "
                  f"letters {generated:,}")
        surf = self.font_small.render(status, True, (185, 216, 186))
        s.blit(surf, (24, HEIGHT - 40))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--screenshot", help="render one frame to this PNG and exit")
    parser.add_argument("--time", type=float, default=14.0,
                        help="elapsed seconds for the screenshot frame")
    args = parser.parse_args()

    pygame.init()
    screen = pygame.display.set_mode((WIDTH, HEIGHT))
    pygame.display.set_caption("christmas_tree")
    renderer = Renderer(screen)

    if args.screenshot:
        renderer.draw(args.time)
        pygame.image.save(screen, args.screenshot)
        print(f"saved {args.screenshot} at t={args.time}s")
        return

    clock = pygame.time.Clock()
    start = pygame.time.get_ticks()
    while True:
        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                pygame.quit()
                sys.exit()
        elapsed = (pygame.time.get_ticks() - start) / 1000
        renderer.draw(elapsed)
        pygame.display.flip()
        clock.tick(FPS)


if __name__ == "__main__":
    print("Merry Christmas!")  # 聖誕節快樂
    main()
