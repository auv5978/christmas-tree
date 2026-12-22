/*
 * christmas_tree.c
 * A rotating 3D Christmas tree made of 9,253 letters.
 * printf("Merry Christmas!");
 *
 * How to run (Dev-C++): open this file, press F11 (Compile & Run).
 * Press Ctrl+C to stop. Make the black window big for the best view.
 *
 * Idea in plain words:
 *   1. Put thousands of letter-points on the surface of a cone (the tree).
 *   2. Reveal them row by row, from the trunk up to the top.
 *   3. Every frame, add a little to the rotation angle.
 *   4. Use sin/cos to find each point's new x, and its depth z.
 *   5. Points facing us are bright, points at the back are dark.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef _WIN32
#include <windows.h>
static void sleep_ms(int ms) { Sleep(ms); }
static void enable_ansi(void) {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    COORD buf = {112, 46};
    SMALL_RECT win = {0, 0, 111, 45};
    if (GetConsoleMode(h, &mode))
        SetConsoleMode(h, mode | 0x0004); /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */
    SetConsoleScreenBufferSize(h, buf);
    SetConsoleWindowInfo(h, TRUE, &win);
    SetConsoleScreenBufferSize(h, buf);
}
#else
#include <unistd.h>
static void sleep_ms(int ms) { usleep(ms * 1000); }
static void enable_ansi(void) {}
#endif

#define WIDTH   110
#define HEIGHT  44
#define MAX_POINTS 12000
#define LIGHT_COUNT 170
#define TOTAL_LETTERS 9253

/* kind: 0 tree, 1 garland, 2 light, 3 bauble */
typedef struct {
    double t, angle, r, phase;
    char ch;
    int kind, color;
} Point;

static Point points[MAX_POINTS];
static int point_count = 0;
static unsigned long seed = 20261225UL;
static double rnd(void) {
    seed = seed * 1103515245UL + 12345UL;
    return (double)((seed >> 8) & 0x7fffff) / 8388608.0;
}

/* fat, round tree: wide middle and bottom, layered branch skirts */
static double radius_at(double t) {
    double tier = fmod(t * 6.5, 1.0);
    return (0.04 + 0.96 * pow(t, 0.60)) * (0.88 + 0.18 * tier);
}

static void add_point(double t, double angle, double r, char ch, int kind, int color) {
    Point *p;
    if (point_count >= MAX_POINTS) return;
    p = &points[point_count++];
    p->t = t; p->angle = angle; p->r = r; p->ch = ch;
    p->kind = kind; p->color = color; p->phase = rnd() * 6.283;
}

static void build_tree(void) {
    const char tree_chars[] = "&%+xoU>-=*#";
    static const double defs[12][3] = {
        {0.30,0.4,0},{0.42,2.6,1},{0.50,5.2,0},{0.58,1.4,1},
        {0.64,3.8,0},{0.72,0.1,1},{0.76,2.2,0},{0.82,4.6,1},
        {0.86,1.0,0},{0.90,3.2,0},{0.68,5.7,1},{0.38,4.1,1}
    };
    int i, b, dx, dy, bauble_cells = 0, tree_n;

    for (b = 0; b < 12; b++)
        for (dy = -1; dy <= 1; dy++)
            for (dx = -3; dx <= 3; dx++)
                if (dx*dx + dy*dy*6 <= 10) bauble_cells++;

    /* garland: two gold strands of >>>>> spiralling around the tree */
    for (i = 0; i < 700; i++) {
        double t = 0.07 + 0.89 * i / 700.0;
        add_point(t, t * 6.283 * 5.0, radius_at(t) * 1.03, '>', 1, 0);
        add_point(t + 0.012, t * 6.283 * 5.0, radius_at(t) * 1.03, '>', 1, 0);
    }
    /* 170 twinkling lights */
    for (i = 0; i < LIGHT_COUNT; i++) {
        double t = 0.08 + 0.88 * pow(rnd(), 0.8);
        add_point(t, rnd() * 6.283, radius_at(t) * 1.04, '*', 2, 0);
    }
    /* red / blue baubles */
    for (b = 0; b < 12; b++)
        for (dy = -1; dy <= 1; dy++)
            for (dx = -3; dx <= 3; dx++) {
                if (dx*dx + dy*dy*6 > 10) continue;
                add_point(defs[b][0] + dy * 0.016, defs[b][1] + dx * 0.04,
                          radius_at(defs[b][0]), 'x', 3, (int)defs[b][2]);
            }
    /* tree body fills the rest: total is exactly 9,253 letters */
    tree_n = TOTAL_LETTERS - point_count;
    for (i = 0; i < tree_n; i++) {
        double t = pow(rnd(), 0.72);
        add_point(t, rnd() * 6.283, radius_at(t) * (0.76 + 0.26 * rnd()),
                  tree_chars[(int)(rnd() * 10)], 0, 0);
    }
}

static double clamp01(double x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
static double stage(double elapsed, double start, double dur) {
    return clamp01((elapsed - start) / dur);
}

int main(int argc, char **argv) {
    static char screen[HEIGHT][WIDTH + 1];
    static int colorbuf[HEIGHT][WIDTH];
    static double zbuf[HEIGHT][WIDTH];
    double rotation = 0.6;
    int frame = 0;
    int max_frames = (argc > 1) ? atoi(argv[1]) : 0;

    enable_ansi();
    build_tree();
    printf("\033[2J\033[?25l"); /* clear, hide cursor */

    while (max_frames == 0 || frame < max_frames) {
        double elapsed = frame * 0.05; /* 50 ms per frame */
        double p_tree = stage(elapsed, 0.4, 5.0);    /* rows bottom -> top */
        double p_garland = stage(elapsed, 5.4, 1.2);
        double p_bauble = stage(elapsed, 6.6, 1.0);
        double p_lights = stage(elapsed, 7.6, 0.9);
        double p_star = stage(elapsed, 8.5, 0.5);
        double p_text = stage(elapsed, 9.0, 1.4);
        int x, y, i, generated = 0, lights_on = 0;
        const int cx = WIDTH / 2, top = 5, tree_h = HEIGHT - 16;

        for (y = 0; y < HEIGHT; y++) {
            memset(screen[y], ' ', WIDTH);
            screen[y][WIDTH] = '\0';
            for (x = 0; x < WIDTH; x++) { zbuf[y][x] = -999; colorbuf[y][x] = 0; }
        }
        /* falling snow */
        seed = 777;
        for (i = 0; i < 110; i++) {
            int sx = (int)(rnd() * WIDTH);
            int sy = (int)(rnd() * (HEIGHT - 4) + frame / 5) % (HEIGHT - 3);
            if (screen[sy][sx] == ' ') { screen[sy][sx] = '.'; colorbuf[sy][sx] = 37; }
        }
        /* snowy ground */
        for (x = 6; x < WIDTH - 6; x++) {
            double d = (x - cx) / (double)(WIDTH / 2 - 6);
            int gy = HEIGHT - 5 + (int)(2.2 * (1 - d * d));
            if ((x + gy) % 2 == 0) { screen[gy][x] = '.'; colorbuf[gy][x] = 97; }
        }
        /* trunk: brown, right under the tree, always visible */
        if (elapsed > 0.1) {
            static const char *trunk[] = {"  |||  ", "  |||  ", " ||||| ", " ||||| "};
            for (y = 0; y < 4; y++)
                for (x = 0; trunk[y][x]; x++)
                    if (trunk[y][x] != ' ') {
                        screen[top + tree_h + y][cx - 3 + x] = trunk[y][x];
                        colorbuf[top + tree_h + y][cx - 3 + x] = 38; /* 256-color set below */
                    }
        }
        /* tree points */
        for (i = 0; i < point_count; i++) {
            Point *p = &points[i];
            double a, x3, z3, front;
            int sx, sy, color, visible = 0;
            if (p->kind == 0) visible = p->t >= 1.0 - p_tree;
            else if (p->kind == 1) visible = p_garland > 0 && p->t <= 0.07 + 0.91 * p_garland;
            else if (p->kind == 2) visible = p_lights > 0 && p->t >= 1.0 - p_lights;
            else visible = p_bauble > 0;
            if (!visible) continue;
            generated++;
            if (p->kind == 2) lights_on++;

            a = p->angle + rotation;
            x3 = cos(a) * p->r;
            z3 = sin(a) * p->r;
            sx = (int)(cx + x3 * 46);
            sy = (int)(top + p->t * tree_h);
            if (sx < 0 || sx >= WIDTH || sy < 0 || sy >= HEIGHT - 3) continue;
            if (p->kind == 3 && z3 < -0.05) continue;
            if (z3 < zbuf[sy][sx]) continue;
            front = 0.5 + 0.5 * (p->r > 0.001 ? z3 / p->r : 0);
            if (p->kind == 0)
                color = front > 0.75 ? 82 : (front > 0.5 ? 40 : (front > 0.28 ? 34 : 22));
            else if (p->kind == 1)
                color = front > 0.6 ? 220 : 178;          /* gold */
            else if (p->kind == 2) {
                double tw = sin(frame * 0.4 + p->phase * 3);
                color = tw > 0.2 ? 231 : (tw > -0.4 ? 226 : 136);
            } else
                color = p->color == 0 ? 196 : 63;         /* red / blue */
            zbuf[sy][sx] = z3;
            screen[sy][sx] = p->ch;
            colorbuf[sy][sx] = 1000 + color;              /* 1000+ = 256-color */
        }
        /* gifts, either side of the trunk */
        if (elapsed > 7.0) {
            static const char *g1[] = {"  %o%  ", "#######", "#xx+xx#", "#xx+xx#", "#######"};
            static const char *g2[] = {"   %o%   ", "#########", "#xxx+xxx#", "#xxx+xxx#", "#########"};
            int gx, gy;
            for (gy = 0; gy < 5; gy++) {
                for (gx = 0; g1[gy][gx]; gx++)
                    if (g1[gy][gx] != ' ') {
                        screen[HEIGHT - 9 + gy][24 + gx] = g1[gy][gx];
                        colorbuf[HEIGHT - 9 + gy][24 + gx] = 1255;
                    }
                for (gx = 0; g2[gy][gx]; gx++)
                    if (g2[gy][gx] != ' ') {
                        screen[HEIGHT - 9 + gy][74 + gx] = g2[gy][gx];
                        colorbuf[HEIGHT - 9 + gy][74 + gx] = 1196;
                    }
            }
        }
        /* star on top */
        if (p_star > 0) {
            static const char *star[] = {"   *   ", "  ***  ", "*******", "  ***  ", " *   * "};
            for (y = 0; y < 5; y++)
                for (x = 0; star[y][x]; x++)
                    if (star[y][x] != ' ') {
                        screen[top - 4 + y][cx - 3 + x] = star[y][x];
                        colorbuf[top - 4 + y][cx - 3 + x] = 1226;
                    }
        }
        /* blessing, typed out above the tree */
        printf("\033[H");
        {
            const char *msg = "Merry Christmas!";
            int shown = (int)(strlen(msg) * p_text), k;
            printf("\033[1;93m%*s", (WIDTH - 16) / 2, "");
            for (k = 0; k < shown; k++) putchar(msg[k]);
            printf("\033[0m%*s\n", WIDTH - (WIDTH - 16) / 2 - shown, "");
        }
        for (y = 1; y < HEIGHT - 3; y++) {
            int cur = -1;
            for (x = 0; x < WIDTH; x++) {
                if (colorbuf[y][x] != cur) {
                    cur = colorbuf[y][x];
                    if (cur >= 1000) printf("\033[38;5;%dm", cur - 1000);
                    else if (cur == 38) printf("\033[38;5;130m");
                    else printf("\033[%dm", cur);
                }
                putchar(screen[y][x]);
            }
            printf("\033[0m\n");
        }
        {
            double deg = fmod(rotation * 180.0 / 3.14159265, 360.0);
            if (deg < 0) deg += 360;
            printf("rotation %5.1f deg   lights %d   letters %d   (Ctrl+C to stop)\n",
                   deg, lights_on, generated);
        }
        fflush(stdout);
        rotation += 0.04;
        frame++;
        sleep_ms(50);
    }
    printf("\033[?25h\nMerry Christmas!\n");
    return 0;
}
