/*
 * christmas_tree.c
 * A rotating 3D Christmas tree made of letters.
 * printf("Merry Christmas!");
 *
 * How to run (Dev-C++): open this file, press F11 (Compile & Run).
 * Press Ctrl+C to stop.
 *
 * Idea in plain words:
 *   1. Put thousands of letter-points on the surface of a cone (the tree).
 *   2. Every frame, add a little to the rotation angle.
 *   3. Use sin/cos to find each point's new x, and its depth z.
 *   4. Points facing us are bright, points at the back are dark.
 *   5. Draw far points first, near points last (so near covers far).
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
    if (GetConsoleMode(h, &mode)) {
        SetConsoleMode(h, mode | 0x0004); /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */
    }
}
#else
#include <unistd.h>
static void sleep_ms(int ms) { usleep(ms * 1000); }
static void enable_ansi(void) {}
#endif

#define WIDTH   100
#define HEIGHT  38
#define MAX_POINTS 12000
#define LIGHT_COUNT 170

/* kind: 0 = tree, 1 = garland (>>>>>), 2 = light, 3 = bauble */
typedef struct {
    double t;      /* height: 0 = top, 1 = bottom */
    double angle;  /* angle around the tree */
    double r;      /* radius at this height */
    char ch;
    int kind;
    int color;     /* bauble color: 0 red, 1 blue */
    double phase;
} Point;

static Point points[MAX_POINTS];
static int point_count = 0;

/* deterministic random, so the tree looks the same every run */
static unsigned long seed = 20261225UL;
static double rnd(void) {
    seed = seed * 1103515245UL + 12345UL;
    return (double)((seed >> 8) & 0x7fffff) / 8388608.0;
}

/* radius of the tree at height t: narrow top, wide bottom, layered branches */
static double radius_at(double t) {
    double tier = fmod(t * 6.5, 1.0);
    return (0.05 + 0.95 * t) * (0.86 + 0.20 * tier);
}

static void add_point(double t, double angle, double r, char ch, int kind, int color) {
    if (point_count >= MAX_POINTS) return;
    points[point_count].t = t;
    points[point_count].angle = angle;
    points[point_count].r = r;
    points[point_count].ch = ch;
    points[point_count].kind = kind;
    points[point_count].color = color;
    points[point_count].phase = rnd() * 6.283;
    point_count++;
}

static void build_tree(void) {
    const char tree_chars[] = "&%+xoU>-=*#";
    int i;

    /* tree body: thousands of green letters */
    for (i = 0; i < 8471; i++) {
        double t = pow(rnd(), 0.72);              /* denser near the bottom */
        double surface = 0.78 + 0.24 * rnd();     /* mostly on the surface */
        add_point(t, rnd() * 6.283, radius_at(t) * surface,
                  tree_chars[(int)(rnd() * 10)], 0, 0);
    }
    /* gold garland: a spiral of >>>>> around the tree */
    for (i = 0; i < 480; i++) {
        double t = 0.07 + 0.89 * i / 480.0;
        add_point(t, t * 6.283 * 5.5, radius_at(t) * 1.02, '>', 1, 0);
    }
    /* 170 little lights */
    for (i = 0; i < LIGHT_COUNT; i++) {
        double t = 0.08 + 0.88 * pow(rnd(), 0.8);
        add_point(t, rnd() * 6.283, radius_at(t) * 1.03, '*', 2, 0);
    }
    /* red / blue baubles: clusters of x */
    {
        static const double defs[12][3] = {
            {0.30,0.4,0},{0.42,2.6,1},{0.50,5.2,0},{0.58,1.4,1},
            {0.64,3.8,0},{0.72,0.1,1},{0.76,2.2,0},{0.82,4.6,1},
            {0.86,1.0,0},{0.90,3.2,0},{0.68,5.7,1},{0.38,4.1,1}
        };
        int b, dx, dy;
        for (b = 0; b < 12; b++) {
            for (dy = -1; dy <= 1; dy++)
                for (dx = -2; dx <= 2; dx++) {
                    if (dx*dx + dy*dy*4 > 5) continue;
                    /* store offset in phase/color fields via small t/angle shifts */
                    add_point(defs[b][0] + dy * 0.018, defs[b][1] + dx * 0.045,
                              radius_at(defs[b][0]) * 1.0, 'x', 3, (int)defs[b][2]);
                }
        }
    }
}

int main(int argc, char **argv) {
    static char screen[HEIGHT][WIDTH + 1];
    static int colorbuf[HEIGHT][WIDTH];
    static double zbuf[HEIGHT][WIDTH];
    double rotation = 0.6;
    int frame = 0;
    int max_frames = (argc > 1) ? atoi(argv[1]) : 0; /* 0 = run forever */

    enable_ansi();
    build_tree();
    printf("\033[2J"); /* clear screen */

    while (max_frames == 0 || frame < max_frames) {
        int x, y, i;
        /* clear buffers: space = empty, z = -999 (very far) */
        for (y = 0; y < HEIGHT; y++) {
            memset(screen[y], ' ', WIDTH);
            screen[y][WIDTH] = '\0';
            for (x = 0; x < WIDTH; x++) { zbuf[y][x] = -999; colorbuf[y][x] = 0; }
        }
        /* snow / stars */
        seed = 777;
        for (i = 0; i < 90; i++) {
            int sx = (int)(rnd() * WIDTH), sy = (int)(rnd() * (HEIGHT - 4) + frame / 6) % (HEIGHT - 3);
            if (screen[sy][sx] == ' ') { screen[sy][sx] = '.'; colorbuf[sy][sx] = 37; }
        }
        /* tree points */
        for (i = 0; i < point_count; i++) {
            Point *p = &points[i];
            double a = p->angle + rotation;
            double x3 = cos(a) * p->r;
            double z3 = sin(a) * p->r;             /* depth: + = facing us */
            int sx = (int)(WIDTH / 2 + x3 * 34);
            int sy = (int)(2 + p->t * (HEIGHT - 11));
            int color;
            if (sx < 0 || sx >= WIDTH || sy < 0 || sy >= HEIGHT - 3) continue;
            if (z3 < zbuf[sy][sx]) continue;       /* a nearer point already here */
            if (p->kind == 3 && z3 < -0.05) continue; /* bauble turned to the back */

            if (p->kind == 0) {                    /* green, brighter when facing us */
                double front = 0.5 + 0.5 * (p->r > 0.001 ? z3 / p->r : 0);
                color = front > 0.72 ? 92 : (front > 0.45 ? 32 : 90);
                if (color == 90) color = 32;       /* keep it green, just dimmer via char */
                if (front <= 0.45 && p->ch != '.') { /* back side: sparse dots */ }
            } else if (p->kind == 1) {
                color = 93;                        /* gold garland */
            } else if (p->kind == 2) {
                double tw = sin(frame * 0.35 + p->phase * 3);
                color = tw > 0 ? 93 : 33;          /* twinkling light */
            } else {
                color = p->color == 0 ? 91 : 94;   /* red / blue bauble */
            }
            zbuf[sy][sx] = z3;
            screen[sy][sx] = p->ch;
            colorbuf[sy][sx] = color;
        }
        /* gifts under the tree */
        {
            static const char *gift1[] = {"  %o%  ", "#######", "#xx+xx#", "#xx+xx#", "#######"};
            static const char *gift2[] = {"   %o%   ", "#########", "#xxx+xxx#", "#xxx+xxx#", "#xxx+xxx#", "#########"};
            int gx, gy;
            for (gy = 0; gy < 5; gy++)
                for (gx = 0; gift1[gy][gx]; gx++) {
                    int sx = 22 + gx, sy = HEIGHT - 8 + gy;
                    if (gift1[gy][gx] != ' ') { screen[sy][sx] = gift1[gy][gx]; colorbuf[sy][sx] = 97; }
                }
            for (gy = 0; gy < 6; gy++)
                for (gx = 0; gift2[gy][gx]; gx++) {
                    int sx = 66 + gx, sy = HEIGHT - 9 + gy;
                    if (gift2[gy][gx] != ' ') { screen[sy][sx] = gift2[gy][gx]; colorbuf[sy][sx] = 91; }
                }
        }
        /* draw the frame */
        printf("\033[H");
        printf("\033[93m%*sMerry Christmas!\033[0m\n", 40, "");
        for (y = 0; y < HEIGHT - 3; y++) {
            int cur = -1;
            for (x = 0; x < WIDTH; x++) {
                if (colorbuf[y][x] != cur) {
                    cur = colorbuf[y][x];
                    printf("\033[%dm", cur);
                }
                putchar(screen[y][x]);
            }
            printf("\033[0m\n");
        }
        {
            double deg = fmod(rotation * 180.0 / 3.14159265, 360.0);
            if (deg < 0) deg += 360;
            printf("rotation %5.1f deg   lights %d   letters %d   (Ctrl+C to stop)\n",
                   deg, LIGHT_COUNT, point_count);
        }
        fflush(stdout);
        rotation += 0.045;
        frame++;
        sleep_ms(50);
    }
    printf("\nMerry Christmas!\n");  /* the blessing, written in code */
    return 0;
}
