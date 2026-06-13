/*  SCENE 1  |  Drawing Primitives + OpenGL Setup  |  0–120 s */
#include "common.h"
#include <cmath>
#include <cstring>
#include <cstdio>

/* ═══════════════════════════════════════════════════════════
   HELPERS
═══════════════════════════════════════════════════════════ */

static void drawGrid(float alpha)
{
    glColor4f(0.22f, 0.22f, 0.32f, alpha);
    glBegin(GL_LINES);
    for (int i = 0; i < WIN_WIDTH; i += 40) {
        glVertex2i(i, 0); glVertex2i(i, WIN_HEIGHT);
    }
    for (int j = 0; j < WIN_HEIGHT; j += 40) {
        glVertex2i(0, j); glVertex2i(WIN_WIDTH, j);
    }
    glEnd();
}

/* Bresenham line — draw first 'steps' pixels */
static void bresenhamLine(int x0, int y0, int x1, int y1,
                           int steps, int* decVarOut)
{
    int dx =  abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    int x = x0, y = y0, drawn = 0;

    glPointSize(4.f);
    glBegin(GL_POINTS);
    glColor3fv(COL_SCENE1);
    while (true) {
        if (drawn >= steps) break;
        glVertex2i(x, y);
        if (x == x1 && y == y1) break;
        int e2 = 2 * err;
        if (decVarOut) *decVarOut = err;
        if (e2 >= dy) { err += dy; x += sx; }
        if (e2 <= dx) { err += dx; y += sy; }
        drawn++;
    }
    glEnd();
    glPointSize(1.f);
}

/* Midpoint circle — draw first 'octants' octants */
static void midpointCircle(int cx, int cy, int r, int octants)
{
    int x = 0, y = r, d = 1 - r;
    glPointSize(3.f);
    glBegin(GL_POINTS);
    glColor3fv(COL_SCENE1);
    while (x <= y) {
        if (octants >= 1) glVertex2i(cx + x, cy + y);
        if (octants >= 2) glVertex2i(cx + y, cy + x);
        if (octants >= 3) glVertex2i(cx + y, cy - x);
        if (octants >= 4) glVertex2i(cx + x, cy - y);
        if (octants >= 5) glVertex2i(cx - x, cy - y);
        if (octants >= 6) glVertex2i(cx - y, cy - x);
        if (octants >= 7) glVertex2i(cx - y, cy + x);
        if (octants >= 8) glVertex2i(cx - x, cy + y);
        if (d < 0) d += 2 * x + 3;
        else { d += 2 * (x - y) + 5; y--; }
        x++;
    }
    glEnd();
    glPointSize(1.f);
}

static void drawOctantLines(int cx, int cy, int r)
{
    glColor4f(0.5f, 0.5f, 0.5f, 0.35f);
    glLineWidth(1.f);
    glEnable(GL_LINE_STIPPLE);
    glLineStipple(2, 0xAAAA);
    glBegin(GL_LINES);
    glVertex2i(cx - r, cy);     glVertex2i(cx + r, cy);
    glVertex2i(cx, cy - r);     glVertex2i(cx, cy + r);
    glVertex2i(cx - r, cy - r); glVertex2i(cx + r, cy + r);
    glVertex2i(cx - r, cy + r); glVertex2i(cx + r, cy - r);
    glEnd();
    glDisable(GL_LINE_STIPPLE);
}

/* ── OpenGL setup code typing animation ──────────────────── */
static const char* CODE_LINES[] = {
    "glutInit(&argc, argv);",
    "glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);",
    "glutInitWindowSize(1280, 720);",
    "glutCreateWindow(\"CG Classroom\");",
    "glClearColor(0.04f, 0.04f, 0.10f, 1.0f);",
    "glutDisplayFunc(display);",
    "glutTimerFunc(16, timer, 0);",
    "glutMainLoop();",
};
static const int NUM_CODE = 8;

static void drawCodeAnimation(float p)
{
    float col[3] = { 0.5f, 1.0f, 0.5f };
    float hi[3]  = { 1.0f, 1.0f, 0.4f };
    float com[3] = { 0.5f, 0.5f, 0.6f };

    int totalChars = 0;
    for (int i = 0; i < NUM_CODE; i++)
        totalChars += (int)strlen(CODE_LINES[i]);

    int showChars = (int)(p * totalChars * 1.05f);
    int curLine   = NUM_CODE - 1;
    int charsSeen = 0;
    for (int i = 0; i < NUM_CODE; i++) {
        int len = (int)strlen(CODE_LINES[i]);
        if (charsSeen + len > showChars) { curLine = i; break; }
        charsSeen += len;
    }

    int bx = 100, by = WIN_HEIGHT - 130;

    /* terminal box */
    glColor4f(0.04f, 0.04f, 0.04f, 0.92f);
    glBegin(GL_QUADS);
    glVertex2i(bx - 12, by - 16);
    glVertex2i(bx + 850, by - 16);
    glVertex2i(bx + 850, by + NUM_CODE * 28 + 24);
    glVertex2i(bx - 12,  by + NUM_CODE * 28 + 24);
    glEnd();
    glColor4f(0.2f, 0.8f, 0.2f, 0.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2i(bx - 12, by - 16);
    glVertex2i(bx + 850, by - 16);
    glVertex2i(bx + 850, by + NUM_CODE * 28 + 24);
    glVertex2i(bx - 12,  by + NUM_CODE * 28 + 24);
    glEnd();

    drawText(bx, by + NUM_CODE * 28 + 6,
             "// OpenGL Setup — GLUT creates the window and starts the render loop",
             com, false);

    charsSeen = 0;
    for (int i = 0; i < NUM_CODE; i++) {
        int len = (int)strlen(CODE_LINES[i]);
        char buf[256] = { 0 };
        if (charsSeen + len <= showChars)
            strncpy(buf, CODE_LINES[i], len);
        else if (charsSeen < showChars)
            strncpy(buf, CODE_LINES[i], showChars - charsSeen);

        float* c = (i == curLine) ? hi : col;
        drawText(bx, by + i * 28, buf, c, false);
        charsSeen += len;
    }

    /* blinking cursor */
    if ((int)(p * 8) % 2 == 0) {
        float wh[3] = { 1, 1, 1 };
        drawText(bx + 4 + (int)strlen(CODE_LINES[curLine]) * 7,
                 by + curLine * 28, "_", wh, false);
    }
}

/* ════════════════════════════════════════════════════════════
   MAIN
════════════════════════════════════════════════════════════ */
void scene1(float t)
{
    drawHeading(20, WIN_HEIGHT - 35,
                "Scene 1 — Drawing Primitives & OpenGL Setup");
    drawText(20, WIN_HEIGHT - 55,
             "Member 1  |  Points  .  Lines (Bresenham)  "
             ".  Circles (Midpoint)  .  Polygons",
             COL_SCENE1, false);

    float gray[3]  = { 0.65f, 0.65f, 0.70f };
    float white[3] = { 1.0f,  1.0f,  1.0f  };

    /* ── 1.0  OpenGL setup  0–15 s ──────────────────────── */
    if (t < 15000.f) {
        float p = t / 15000.f;
        drawCodeAnimation(p);

        /* render-loop cycle diagram */
        if (p > 0.45f) {
            const char* steps[] = { "Clear", "Draw", "Show" };
            float sc[3][3] = {
                { 1.f, .3f, .3f },
                { .4f, .8f, .4f },
                { .4f, .6f, 1.f }
            };
            float cy2 = 200.f;
            for (int i = 0; i < 3; i++) {
                float bx2 = 380.f + i * 200.f;
                glColor3f(sc[i][0], sc[i][1], sc[i][2]);
                glBegin(GL_LINE_LOOP);
                for (int j = 0; j < 24; j++) {
                    float a = j * 3.14159f * 2.f / 24.f;
                    glVertex2f(bx2 + cosf(a) * 40.f,
                               cy2 + sinf(a) * 40.f);
                }
                glEnd();
                drawText((int)(bx2 - 18), (int)(cy2 - 6),
                         steps[i], sc[i], false);

                if (i < 2) {
                    float nx = 380.f + (i + 1) * 200.f;
                    glColor3f(.7f, .7f, .7f);
                    glBegin(GL_LINES);
                    glVertex2f(bx2 + 40.f, cy2);
                    glVertex2f(nx  - 40.f, cy2);
                    glEnd();
                    /* arrowhead */
                    glBegin(GL_TRIANGLES);
                    glVertex2f(nx - 40.f, cy2);
                    glVertex2f(nx - 52.f, cy2 - 7.f);
                    glVertex2f(nx - 52.f, cy2 + 7.f);
                    glEnd();
                }
            }
            /* loop-back arrow */
            glColor3f(.7f, .7f, .7f);
            glBegin(GL_LINE_STRIP);
            glVertex2f(780.f, cy2);
            glVertex2f(840.f, cy2);
            glVertex2f(840.f, 130.f);
            glVertex2f(320.f, 130.f);
            glVertex2f(320.f, cy2);
            glVertex2f(380.f, cy2);
            glEnd();
            drawText(520, 108, "loop ~60 fps", gray, false);
        }
        drawText(20, 60,
                 "Press R to restart from beginning,  Q / ESC to quit",
                 gray, false);
        return;
    }

    /* grid for remaining sub-scenes */
    drawGrid(0.55f);

    /* ── 1.1  Points  15–35 s ───────────────────────────── */
    if (t < 35000.f) {
        float p = (t - 15000.f) / 20000.f;

        /* coordinate axes */
        glColor3f(0.38f, 0.38f, 0.50f);
        glBegin(GL_LINES);
        glVertex2i(0, WIN_HEIGHT / 2); glVertex2i(WIN_WIDTH, WIN_HEIGHT / 2);
        glVertex2i(WIN_WIDTH / 2, 0);  glVertex2i(WIN_WIDTH / 2, WIN_HEIGHT);
        glEnd();

        /* origin */
        glColor3fv(COL_SCENE1);
        glPointSize(10.f);
        glBegin(GL_POINTS);
        glVertex2i(WIN_WIDTH / 2, WIN_HEIGHT / 2);
        glEnd();
        drawText(WIN_WIDTH / 2 + 8, WIN_HEIGHT / 2 + 8, "O (0,0)", gray, false);

        /* additional points appear */
        int ptx[] = { 400, 700, 900, 300, 600 };
        int pty[] = { 400, 300, 500, 250, 550 };
        int show = (int)(p * 6);
        for (int i = 0; i < 5 && i < show - 1; i++) {
            float glow = 0.7f + 0.3f * sinf(t * 0.004f + i);
            glColor3f(COL_SCENE1[0] * glow,
                      COL_SCENE1[1] * glow,
                      COL_SCENE1[2]);
            glPointSize(5.f + i * 1.5f);
            glBegin(GL_POINTS);
            glVertex2i(ptx[i], pty[i]);
            glEnd();
            char cb[32];
            snprintf(cb, sizeof(cb), "(%d,%d)", ptx[i], pty[i]);
            drawText(ptx[i] + 8, pty[i] + 8, cb, gray, false);
        }
        glPointSize(1.f);

        /* glPointSize demo strip */
        float sizes[] = { 1.f, 5.f, 10.f, 18.f };
        const char* sLabels[] = {
            "glPointSize(1)", "glPointSize(5)",
            "glPointSize(10)", "glPointSize(18)"
        };
        for (int i = 0; i < 4; i++) {
            float bx2 = 150.f + i * 200.f;
            float by2 = 110.f;
            if (p > i * 0.18f + 0.1f) {
                glColor3fv(COL_SCENE1);
                glPointSize(sizes[i]);
                glBegin(GL_POINTS);
                glVertex2f(bx2, by2);
                glEnd();
                glPointSize(1.f);
                drawText((int)(bx2 - 48), (int)(by2 - 22),
                         sLabels[i], gray, false);
            }
        }

        drawText(20, 72,
                 "A point is just a coordinate — an (x,y) position on the canvas."
                 "  glPointSize controls how large it renders.",
                 white, false);
    }

    /* ── 1.2  Lines (Bresenham)  35–65 s ───────────────── */
    else if (t < 65000.f) {
        float p = (t - 35000.f) / 30000.f;

        int x0 = 180, y0 = WIN_HEIGHT / 2;
        int x1 = WIN_WIDTH - 180, y1 = WIN_HEIGHT / 2 + 90;
        int totalPx = abs(x1 - x0) + abs(y1 - y0);
        int steps   = (int)(p * (totalPx + 10));

        int decVar = 0;
        bresenhamLine(x0, y0, x1, y1, steps, &decVar);

        /* endpoint labels */
        glColor3fv(COL_SCENE1);
        glPointSize(8.f);
        glBegin(GL_POINTS);
        glVertex2i(x0, y0); glVertex2i(x1, y1);
        glEnd();
        glPointSize(1.f);

        char buf[128];
        snprintf(buf, sizeof(buf), "A(%d,%d)", x0, y0);
        drawText(x0 - 35, y0 + 12, buf, gray, false);
        snprintf(buf, sizeof(buf), "B(%d,%d)", x1, y1);
        drawText(x1 + 6,  y1 + 12, buf, gray, false);

        snprintf(buf, sizeof(buf), "Decision variable  e = %d", decVar);
        drawText(360, WIN_HEIGHT / 2 - 55, buf, COL_SCENE1, false);

        /* pixel-zoom panel (early phase) */
        if (p < 0.38f) {
            int zx = 520, zy = 230, sz = 22;
            int zsteps = (int)(p / 0.38f * 14);

            glColor4f(0.12f, 0.12f, 0.22f, 0.85f);
            glBegin(GL_QUADS);
            glVertex2i(zx - 4,  zy - 4);
            glVertex2i(zx + 14 * sz + 4, zy - 4);
            glVertex2i(zx + 14 * sz + 4, zy + 6 * sz + 4);
            glVertex2i(zx - 4,  zy + 6 * sz + 4);
            glEnd();

            glColor3f(0.28f, 0.28f, 0.40f);
            glBegin(GL_LINES);
            for (int i = 0; i <= 14; i++) {
                glVertex2i(zx + i * sz, zy);
                glVertex2i(zx + i * sz, zy + 6 * sz);
            }
            for (int j = 0; j <= 6; j++) {
                glVertex2i(zx,          zy + j * sz);
                glVertex2i(zx + 14 * sz, zy + j * sz);
            }
            glEnd();

            glColor3fv(COL_SCENE1);
            for (int i = 0; i < zsteps && i < 14; i++) {
                int py2 = (i * 90 / (abs(x1 - x0))) % 6;
                glBegin(GL_QUADS);
                glVertex2i(zx +  i      * sz + 1, zy + py2 * sz + 1);
                glVertex2i(zx + (i + 1) * sz - 1, zy + py2 * sz + 1);
                glVertex2i(zx + (i + 1) * sz - 1, zy + (py2 + 1) * sz - 1);
                glVertex2i(zx +  i      * sz + 1, zy + (py2 + 1) * sz - 1);
                glEnd();
            }
            drawText(zx, zy + 6 * sz + 8,
                     "Pixel grid (zoomed) — one pixel lit per step", gray, false);
        }

        /* three line modes panel (late phase) */
        if (p > 0.68f) {
            float q = (p - 0.68f) / 0.32f;
            const char* mNames[] = {
                "GL_LINES", "GL_LINE_STRIP", "GL_LINE_LOOP"
            };
            for (int m = 0; m < 3 && m < (int)(q * 4); m++) {
                int ox2 = 150 + m * 340;
                int by2 = 160;
                glColor3fv(COL_SCENE1);
                glLineWidth(2.f);
                if (m == 0) {
                    glBegin(GL_LINES);
                    glVertex2i(ox2,      by2);
                    glVertex2i(ox2 + 65, by2 + 45);
                    glVertex2i(ox2 + 85, by2);
                    glVertex2i(ox2 + 150, by2 + 45);
                    glEnd();
                } else if (m == 1) {
                    glBegin(GL_LINE_STRIP);
                    glVertex2i(ox2,       by2);
                    glVertex2i(ox2 + 55,  by2 + 45);
                    glVertex2i(ox2 + 110, by2);
                    glVertex2i(ox2 + 165, by2 + 45);
                    glEnd();
                } else {
                    glBegin(GL_LINE_LOOP);
                    glVertex2i(ox2 + 40, by2 + 55);
                    glVertex2i(ox2,      by2);
                    glVertex2i(ox2 + 80, by2);
                    glEnd();
                }
                glLineWidth(1.f);
                drawText(ox2, by2 - 20, mNames[m], gray, false);
            }
        }

        drawText(20, 72,
                 "Bresenham: integer arithmetic only — no floating point."
                 "  Decision variable chooses the closest pixel at each step.",
                 white, false);
    }

    /* ── 1.3  Circles (Midpoint)  65–90 s ──────────────── */
    else if (t < 90000.f) {
        float p = (t - 65000.f) / 25000.f;

        int cx = WIN_WIDTH / 2, cy = WIN_HEIGHT / 2, r = 155;

        glColor3fv(COL_SCENE1);
        glPointSize(6.f);
        glBegin(GL_POINTS); glVertex2i(cx, cy); glEnd();
        glPointSize(1.f);
        drawText(cx + 6, cy + 6, "centre", gray, false);

        drawOctantLines(cx, cy, r + 22);

        int oct = (int)(p * 9.f);
        if (oct < 1) oct = 1;
        if (oct > 8) oct = 8;
        midpointCircle(cx, cy, r, oct);

        /* octant labels */
        float octAng[] = { 80,35,-10,-55,-100,-145,-190,-235 };
        for (int i = 0; i < oct; i++) {
            float a = octAng[i] * 3.14159f / 180.f;
            char ob[8]; snprintf(ob, sizeof(ob), "O%d", i + 1);
            drawText((int)(cx + cosf(a) * (r + 32)),
                     (int)(cy + sinf(a) * (r + 32)),
                     ob, COL_SCENE1, false);
        }

        char buf[64];
        snprintf(buf, sizeof(buf),
                 "Midpoint Circle Algorithm  —  octant %d / 8", oct);
        drawText(cx - 130, cy - r - 48, buf, COL_SCENE1, false);

        drawText(20, 72,
                 "Midpoint Circle: compute 1 octant, mirror across 8 symmetry axes."
                 "  Eight times the result, one-eighth of the work.",
                 white, false);
    }

    /* ── 1.4  Polygons → house  90–120 s ───────────────── */
    else {
        float p = (t - 90000.f) / 30000.f;

        if (p < 0.35f) {
            /* polygon types */
            float q = p / 0.35f;

            /* --- Triangle --- */
            if (q > 0.0f) {
                float tq = q / 0.33f; if (tq > 1) tq = 1;
                float tvx[3] = { 280,400,340 };
                float tvy[3] = { 190,190,310 };
                int sv = (int)(tq * 4);
                glColor3fv(COL_SCENE1);
                glLineWidth(2.5f);
                if (sv >= 3) {
                    glBegin(GL_LINE_LOOP);
                    glVertex2f(tvx[0],tvy[0]);
                    glVertex2f(tvx[1],tvy[1]);
                    glVertex2f(tvx[2],tvy[2]);
                    glEnd();
                } else if (sv >= 2) {
                    glBegin(GL_LINES);
                    glVertex2f(tvx[0],tvy[0]);
                    glVertex2f(tvx[1],tvy[1]);
                    glEnd();
                }
                glLineWidth(1.f);
                glPointSize(6.f);
                glBegin(GL_POINTS);
                for (int i = 0; i < 3 && i < sv; i++)
                    glVertex2f(tvx[i], tvy[i]);
                glEnd();
                glPointSize(1.f);
                drawText(280, 172, "Triangle (3)", gray, false);
            }

            /* --- Square --- */
            if (q > 0.33f) {
                float sq2 = (q - 0.33f) / 0.33f; if (sq2 > 1) sq2 = 1;
                float svx[4] = { 480,620,620,480 };
                float svy[4] = { 190,190,310,310 };
                int sv2 = (int)(sq2 * 5);
                glColor3fv(COL_SCENE1);
                glLineWidth(2.5f);
                if (sv2 >= 4) {
                    glBegin(GL_LINE_LOOP);
                    for (int i = 0; i < 4; i++)
                        glVertex2f(svx[i], svy[i]);
                    glEnd();
                } else if (sv2 >= 2) {
                    glBegin(GL_LINE_STRIP);
                    for (int i = 0; i < sv2 && i < 4; i++)
                        glVertex2f(svx[i], svy[i]);
                    glEnd();
                }
                glLineWidth(1.f);
                glPointSize(6.f);
                glBegin(GL_POINTS);
                for (int i = 0; i < 4 && i < sv2; i++)
                    glVertex2f(svx[i], svy[i]);
                glEnd();
                glPointSize(1.f);
                drawText(480, 172, "Square (4)", gray, false);
            }

            /* --- Pentagon --- */
            if (q > 0.66f) {
                float pq = (q - 0.66f) / 0.34f; if (pq > 1) pq = 1;
                float pvx[5], pvy[5];
                float pcx = 780.f, pcy = 250.f, pr = 70.f;
                for (int i = 0; i < 5; i++) {
                    float a = -3.14159f / 2.f + i * 2.f * 3.14159f / 5.f;
                    pvx[i] = pcx + cosf(a) * pr;
                    pvy[i] = pcy + sinf(a) * pr;
                }
                int sv3 = (int)(pq * 6);
                glColor3fv(COL_SCENE1);
                glLineWidth(2.5f);
                if (sv3 >= 5) {
                    glBegin(GL_LINE_LOOP);
                    for (int i = 0; i < 5; i++)
                        glVertex2f(pvx[i], pvy[i]);
                    glEnd();
                } else if (sv3 >= 2) {
                    glBegin(GL_LINE_STRIP);
                    for (int i = 0; i < sv3 && i < 5; i++)
                        glVertex2f(pvx[i], pvy[i]);
                    glEnd();
                }
                glLineWidth(1.f);
                glPointSize(6.f);
                glBegin(GL_POINTS);
                for (int i = 0; i < 5 && i < sv3; i++)
                    glVertex2f(pvx[i], pvy[i]);
                glEnd();
                glPointSize(1.f);
                drawText((int)(pcx - 40), (int)(pcy - pr - 18),
                         "Pentagon (5)", gray, false);
            }
        }
        else {
            /* house outline builds up */
            float q = (p - 0.35f) / 0.65f;

            float ox = WIN_WIDTH / 2.f - 110.f;
            float oy = WIN_HEIGHT / 2.f - 90.f;
            float w  = 220.f, h = 150.f, rh = 90.f;

            float pts[6][2] = {
                { ox,           oy },
                { ox + w,       oy },
                { ox + w,       oy + h },
                { ox + w / 2.f, oy + h + rh },
                { ox,           oy + h },
                { ox,           oy }    /* close */
            };

            int totalSeg = 5;
            int sv = (int)(q * (totalSeg + 1));
            if (sv > totalSeg + 1) sv = totalSeg + 1;

            glColor3fv(COL_SCENE1);
            glLineWidth(2.5f);
            glBegin(GL_LINE_STRIP);
            for (int i = 0; i < sv && i <= totalSeg; i++)
                glVertex2fv(pts[i]);
            glEnd();
            glLineWidth(1.f);

            /* vertex dots */
            glPointSize(7.f);
            glBegin(GL_POINTS);
            for (int i = 0; i < sv && i < totalSeg; i++)
                glVertex2fv(pts[i]);
            glEnd();
            glPointSize(1.f);

            drawText((int)ox, (int)(oy - 26),
                     "GL_LINE_LOOP — hollow house polygon", gray, false);

            if (q > 0.85f) {
                drawText(WIN_WIDTH / 2 - 140, (int)(oy - 52),
                         "It looks empty... Scene 2: filling algorithms!",
                         white, false);
            }
        }

        drawText(20, 72,
                 "Polygons: connect 3+ vertices in order with GL_LINE_LOOP."
                 "  Foundation of every 3D model — just vertices in the right order.",
                 white, false);
    }
}