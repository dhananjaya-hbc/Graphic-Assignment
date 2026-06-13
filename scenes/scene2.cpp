/*  SCENE 2  |  Filling Algorithms  |  0–120 s
    Sub-phases:
      0–40000   2.1 Boundary Fill
      40000–80000  2.2 Flood Fill
      80000–120000 2.3 Scan-Line Fill
*/
#include "common.h"
#include <cstring>
#include <cmath>
#include <cstdio>
#include <stack>
#include <utility>

/* ── Canvas ─────────────────────────────────────────────── */
#define CW 200
#define CH 200

static unsigned char cvs[CW][CH][3];

static void clearCanvas(unsigned char r, unsigned char g, unsigned char b)
{
    for (int y = 0; y < CH; y++)
        for (int x = 0; x < CW; x++) {
            cvs[x][y][0] = r;
            cvs[x][y][1] = g;
            cvs[x][y][2] = b;
        }
}

static void setPixel(int x, int y,
                     unsigned char r, unsigned char g, unsigned char b)
{
    if (x >= 0 && x < CW && y >= 0 && y < CH) {
        cvs[x][y][0] = r;
        cvs[x][y][1] = g;
        cvs[x][y][2] = b;
    }
}

static bool sameColor(int x, int y,
                      unsigned char r, unsigned char g, unsigned char b)
{
    if (x < 0 || x >= CW || y < 0 || y >= CH) return false;
    return cvs[x][y][0] == r &&
           cvs[x][y][1] == g &&
           cvs[x][y][2] == b;
}

static void renderCanvas(int ox, int oy, int scale)
{
    for (int y = 0; y < CH; y++) {
        for (int x = 0; x < CW; x++) {
            glColor3ub(cvs[x][y][0], cvs[x][y][1], cvs[x][y][2]);
            glBegin(GL_QUADS);
            glVertex2i(ox +  x      * scale, oy +  y      * scale);
            glVertex2i(ox + (x + 1) * scale, oy +  y      * scale);
            glVertex2i(ox + (x + 1) * scale, oy + (y + 1) * scale);
            glVertex2i(ox +  x      * scale, oy + (y + 1) * scale);
            glEnd();
        }
    }
}

/* ── Draw house boundary into canvas ───────────────────── */
static void houseToCanvas()
{
    clearCanvas(25, 25, 35);
    int x1 = 40, y1 = 30, x2 = 160, y2 = 110;

    /* body rectangle */
    for (int x = x1; x <= x2; x++) {
        setPixel(x, y1, 220, 220, 220);
        setPixel(x, y2, 220, 220, 220);
    }
    for (int y = y1; y <= y2; y++) {
        setPixel(x1, y, 220, 220, 220);
        setPixel(x2, y, 220, 220, 220);
    }

    /* roof (triangle outline) */
    for (int i = 0; i <= 60; i++) {
        setPixel(x1 + i, y2 + i, 220, 220, 220);
        setPixel(x2 - i, y2 + i, 220, 220, 220);
    }

    /* door */
    for (int x = 88; x <= 112; x++) {
        setPixel(x, y1,  220, 220, 220);
        setPixel(x, 62,  220, 220, 220);
    }
    for (int y = y1; y <= 62; y++) {
        setPixel(88,  y, 220, 220, 220);
        setPixel(112, y, 220, 220, 220);
    }
}

/* ── Iterative Boundary Fill (4-connected) ──────────────── */
static void boundaryFill4(int sx, int sy,
    unsigned char fr, unsigned char fg, unsigned char fb,
    unsigned char br, unsigned char bg, unsigned char bb,
    int maxPixels, int* filled)
{
    if (sx < 0 || sx >= CW || sy < 0 || sy >= CH) return;
    if (sameColor(sx, sy, br, bg, bb)) return;
    if (sameColor(sx, sy, fr, fg, fb)) return;

    std::stack< std::pair<int,int> > stk;
    stk.push(std::make_pair(sx, sy));

    while (!stk.empty() && (*filled) < maxPixels) {
        /* C++11-compatible pop */
        int x = stk.top().first;
        int y = stk.top().second;
        stk.pop();

        if (x < 0 || x >= CW || y < 0 || y >= CH) continue;
        if (sameColor(x, y, br, bg, bb)) continue;
        if (sameColor(x, y, fr, fg, fb)) continue;

        cvs[x][y][0] = fr;
        cvs[x][y][1] = fg;
        cvs[x][y][2] = fb;
        (*filled)++;

        stk.push(std::make_pair(x + 1, y));
        stk.push(std::make_pair(x - 1, y));
        stk.push(std::make_pair(x, y + 1));
        stk.push(std::make_pair(x, y - 1));
    }
}

/* ── Iterative Flood Fill ───────────────────────────────── */
static void floodFill(int sx, int sy,
    unsigned char or2, unsigned char og, unsigned char ob,
    unsigned char nr,  unsigned char ng, unsigned char nb,
    int maxPixels, int* filled)
{
    if (sx < 0 || sx >= CW || sy < 0 || sy >= CH) return;
    if (!sameColor(sx, sy, or2, og, ob)) return;
    if (or2 == nr && og == ng && ob == nb) return;

    std::stack< std::pair<int,int> > stk;
    stk.push(std::make_pair(sx, sy));

    while (!stk.empty() && (*filled) < maxPixels) {
        /* C++11-compatible pop */
        int x = stk.top().first;
        int y = stk.top().second;
        stk.pop();

        if (x < 0 || x >= CW || y < 0 || y >= CH) continue;
        if (!sameColor(x, y, or2, og, ob)) continue;

        cvs[x][y][0] = nr;
        cvs[x][y][1] = ng;
        cvs[x][y][2] = nb;
        (*filled)++;

        stk.push(std::make_pair(x + 1, y));
        stk.push(std::make_pair(x - 1, y));
        stk.push(std::make_pair(x, y + 1));
        stk.push(std::make_pair(x, y - 1));
    }
}

/* ── Pentagon scan-line ─────────────────────────────────── */
static const int PENT_N = 5;
static float PENT_VX[PENT_N];
static float PENT_VY[PENT_N];

static void initPentagon(float cx, float cy, float r)
{
    for (int i = 0; i < PENT_N; i++) {
        float a = -3.14159f / 2.f + i * 2.f * 3.14159f / PENT_N;
        PENT_VX[i] = cx + cosf(a) * r;
        PENT_VY[i] = cy + sinf(a) * r;
    }
}

static int pentIntersections(float y, float* xs)
{
    int n = 0;
    for (int i = 0; i < PENT_N; i++) {
        int j = (i + 1) % PENT_N;
        float y0 = PENT_VY[i], y1 = PENT_VY[j];
        if ((y0 <= y && y < y1) || (y1 <= y && y < y0)) {
            float t = (y - y0) / (y1 - y0);
            xs[n++] = PENT_VX[i] + t * (PENT_VX[j] - PENT_VX[i]);
        }
    }
    if (n == 2 && xs[0] > xs[1]) {
        float tmp = xs[0]; xs[0] = xs[1]; xs[1] = tmp;
    }
    return n;
}

/* ════════════════════════════════════════════════════════════
   MAIN
════════════════════════════════════════════════════════════ */
void scene2(float t)
{
    drawHeading(20, WIN_HEIGHT - 35, "Scene 2 — Filling Algorithms");
    drawText(20, WIN_HEIGHT - 55,
             "Member 2  |  Boundary Fill  .  Flood Fill  .  Scan-Line Fill",
             COL_SCENE2, false);

    float gray[3]  = { 0.65f, 0.65f, 0.70f };
    float white[3] = { 1.0f,  1.0f,  1.0f  };

    /* ── 2.1  Boundary Fill  0–40 s ─────────────────────── */
    if (t < 40000.f) {
        float p = t / 40000.f;

        houseToCanvas();

        /* progressive fill — slow start, faster later */
        int maxFill = (int)(p * p * 9000.f);
        int filled  = 0;

        /* fill house body (green) */
        boundaryFill4(100, 70,
                      80, 200, 100,
                      220, 220, 220,
                      maxFill, &filled);

        /* fill roof area (red-ish) */
        boundaryFill4(100, 130,
                      180, 80, 80,
                      220, 220, 220,
                      maxFill, &filled);

        int scale = 3, ox = 40, oy = 80;
        renderCanvas(ox, oy, scale);

        /* call-stack panel */
        int px2 = 680, py2 = 380;
        glColor4f(0.04f, 0.04f, 0.04f, 0.88f);
        glBegin(GL_QUADS);
        glVertex2i(px2, py2);         glVertex2i(px2 + 540, py2);
        glVertex2i(px2 + 540, py2 + 240); glVertex2i(px2, py2 + 240);
        glEnd();
        glColor3fv(COL_SCENE2);
        glBegin(GL_LINE_LOOP);
        glVertex2i(px2, py2);         glVertex2i(px2 + 540, py2);
        glVertex2i(px2 + 540, py2 + 240); glVertex2i(px2, py2 + 240);
        glEnd();

        const char* stackLines[] = {
            "boundaryFill4(100, 70)  — seed inside body",
            "  check (101,70): not boundary, not filled",
            "  set pixel (101,70) = fill color  ✓",
            "  push neighbors onto stack",
            "  pop next → check → fill → push ...",
            "  stop when all neighbors are boundary",
        };
        int sv2 = (int)(p * 7.f);
        for (int i = 0; i < 6 && i < sv2; i++)
            drawText(px2 + 10, py2 + 214 - i * 36,
                     stackLines[i], COL_SCENE2, false);

        drawText(ox, oy - 24,
                 "Boundary Fill (4-connected, explicit stack)", gray, false);
        drawText(20, 68,
                 "Boundary Fill: colour pixel, push 4 neighbours "
                 "if not boundary and not already filled. Stops at boundary colour.",
                 white, false);
    }

    /* ── 2.2  Flood Fill  40–80 s ───────────────────────── */
    else if (t < 80000.f) {
        float p = (t - 40000.f) / 40000.f;

        /* circular blob of uniform colour */
        clearCanvas(60, 60, 70);
        for (int y = 0; y < CH; y++)
            for (int x = 0; x < CW; x++) {
                int dx = x - 100, dy = y - 100;
                if (dx * dx + dy * dy < 68 * 68)
                    setPixel(x, y, 110, 110, 120);
            }

        int maxFill = (int)(p * p * 14000.f);
        int filled  = 0;
        floodFill(100, 100,
                  110, 110, 120,
                  220, 140, 30,
                  maxFill, &filled);

        int scale = 3, ox = 680, oy = 100;
        renderCanvas(ox, oy, scale);

        /* comparison panel */
        int cpx = 60, cpy = 260;
        glColor4f(0.04f, 0.04f, 0.04f, 0.88f);
        glBegin(GL_QUADS);
        glVertex2i(cpx, cpy);         glVertex2i(cpx + 560, cpy);
        glVertex2i(cpx + 560, cpy + 200); glVertex2i(cpx, cpy + 200);
        glEnd();
        glColor3fv(COL_SCENE2);
        glBegin(GL_LINE_LOOP);
        glVertex2i(cpx, cpy);         glVertex2i(cpx + 560, cpy);
        glVertex2i(cpx + 560, cpy + 200); glVertex2i(cpx, cpy + 200);
        glEnd();

        float col1[3] = { 0.35f, 0.90f, 0.35f };
        float col2[3] = { 1.00f, 0.70f, 0.20f };
        drawText(cpx + 10, cpy + 175, "COMPARISON",           gray,  false);
        drawText(cpx + 10, cpy + 148,
                 "Boundary Fill — stops at a BOUNDARY colour",   col1, false);
        drawText(cpx + 10, cpy + 120,
                 "Flood Fill    — replaces the SEED colour",      col2, false);
        drawText(cpx + 10, cpy + 92,
                 "Both use a stack; both are 4-connected",        gray, false);
        drawText(cpx + 10, cpy + 64,
                 "Application: paint-bucket tool in image editors", gray, false);
        drawText(cpx + 10, cpy + 36,
                 "Difference: stopping condition only",           white, false);

        drawText(ox, oy - 24,
                 "Flood Fill — replaces seed colour", gray, false);
        drawText(20, 68,
                 "Flood Fill: replace every pixel matching the seed's "
                 "original colour.  Same idea — different stopping condition.",
                 white, false);
    }

    /* ── 2.3  Scan-Line Fill  80–120 s ─────────────────── */
    else {
        float p = (t - 80000.f) / 40000.f;

        float pcx = 400.f, pcy = 360.f, pr = 190.f;
        initPentagon(pcx, pcy, pr);

        /* polygon outline */
        glColor3fv(COL_SCENE2);
        glLineWidth(2.5f);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < PENT_N; i++)
            glVertex2f(PENT_VX[i], PENT_VY[i]);
        glEnd();
        glLineWidth(1.f);

        /* vertex dots */
        glColor3fv(COL_SCENE2);
        glPointSize(6.f);
        glBegin(GL_POINTS);
        for (int i = 0; i < PENT_N; i++)
            glVertex2f(PENT_VX[i], PENT_VY[i]);
        glEnd();
        glPointSize(1.f);

        /* y range */
        float ymin = PENT_VY[0], ymax = PENT_VY[0];
        for (int i = 1; i < PENT_N; i++) {
            if (PENT_VY[i] < ymin) ymin = PENT_VY[i];
            if (PENT_VY[i] > ymax) ymax = PENT_VY[i];
        }

        /* fill spans already covered */
        float yCur = ymin + p * (ymax - ymin + 12.f);

        for (float y = ymin; y <= yCur && y <= ymax; y += 1.f) {
            float xs[4];
            int n = pentIntersections(y, xs);
            if (n == 2) {
                glColor3f(0.10f, 0.52f, 0.28f);
                glBegin(GL_LINES);
                glVertex2f(xs[0], y);
                glVertex2f(xs[1], y);
                glEnd();

                /* intersection dots */
                glColor3fv(COL_SCENE2);
                glPointSize(4.f);
                glBegin(GL_POINTS);
                glVertex2f(xs[0], y);
                glVertex2f(xs[1], y);
                glEnd();
                glPointSize(1.f);
            }
        }

        /* current scan line (yellow) */
        if (yCur <= ymax + 6.f) {
            glColor3f(1.f, 1.f, 0.2f);
            glLineWidth(2.f);
            glBegin(GL_LINES);
            glVertex2f(pcx - pr - 40.f, yCur);
            glVertex2f(pcx + pr + 40.f, yCur);
            glEnd();
            glLineWidth(1.f);

            char buf[48];
            snprintf(buf, sizeof(buf), "y = %.0f", yCur);
            drawText((int)(pcx + pr + 44), (int)yCur, buf, gray, false);
        }

        /* AET panel */
        int apx = 680, apy = 370;
        glColor4f(0.04f, 0.04f, 0.04f, 0.88f);
        glBegin(GL_QUADS);
        glVertex2i(apx, apy);         glVertex2i(apx + 560, apy);
        glVertex2i(apx + 560, apy + 250); glVertex2i(apx, apy + 250);
        glEnd();
        glColor3fv(COL_SCENE2);
        glBegin(GL_LINE_LOOP);
        glVertex2i(apx, apy);         glVertex2i(apx + 560, apy);
        glVertex2i(apx + 560, apy + 250); glVertex2i(apx, apy + 250);
        glEnd();

        drawText(apx + 10, apy + 228,
                 "Active Edge Table (AET)", COL_SCENE2, false);
        drawText(apx + 10, apy + 200,
                 "Edge    ymax     x_current   1/slope", gray, false);

        if (yCur > ymin) {
            float xs2[4];
            int n2 = pentIntersections(yCur, xs2);
            if (n2 == 2) {
                char buf2[128];
                snprintf(buf2, sizeof(buf2),
                         " E1    %5.0f    %8.1f", ymax, xs2[0]);
                drawText(apx + 10, apy + 170, buf2, COL_SCENE2, false);
                snprintf(buf2, sizeof(buf2),
                         " E2    %5.0f    %8.1f", ymax, xs2[1]);
                drawText(apx + 10, apy + 142, buf2, COL_SCENE2, false);
            }
        }
        drawText(apx + 10, apy + 108,
                 "1. For each scan line y:", white, false);
        drawText(apx + 10, apy + 82,
                 "   Find intersections with active edges", gray, false);
        drawText(apx + 10, apy + 56,
                 "   Fill pixels between x_left and x_right", gray, false);
        drawText(apx + 10, apy + 30,
                 "2. Increment y, update x values (no recursion)", white, false);

        drawText(20, 68,
                 "Scan-Line Fill: sweep horizontal line downward, "
                 "find edge intersections, fill spans.  No recursion — "
                 "how modern GPUs fill triangles.",
                 white, false);
    }
}