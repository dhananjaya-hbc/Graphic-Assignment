#include "common.h"
#include <cmath>
#include <cstring>
#include <cstdio>

static void drawProfPixel(float cx, float cy, float scale,
                          float legSwing, float glassRot)
{
    glLineWidth(2.5f);
    glColor3f(1.0f, 0.92f, 0.60f);

    /* body */
    glBegin(GL_LINES);
    glVertex2f(cx, cy);
    glVertex2f(cx, cy + 40.f * scale);
    glEnd();

    /* head */
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 20; i++) {
        float a = i * 3.14159f * 2.f / 20.f;
        glVertex2f(cx + cosf(a) * 14.f * scale,
                   cy + (52.f + sinf(a) * 14.f) * scale);
    }
    glEnd();

    /* glasses */
    glPushMatrix();
    glTranslatef(cx, cy + 52.f * scale, 0);
    glRotatef(glassRot, 0, 0, 1);
    for (int side = -1; side <= 1; side += 2) {
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 16; i++) {
            float a = i * 3.14159f * 2.f / 16.f;
            glVertex2f(side * 8.f * scale + cosf(a) * 6.f * scale,
                       sinf(a) * 5.f * scale);
        }
        glEnd();
    }
    glPopMatrix();

    /* arms */
    float armAng = 0.3f;
    float ax = sinf(armAng) * 20.f * scale;
    float ay = cosf(armAng) * 20.f * scale;
    glBegin(GL_LINES);
    glVertex2f(cx, cy + 30.f * scale);
    glVertex2f(cx +  ax, cy + 30.f * scale - ay);
    glVertex2f(cx, cy + 30.f * scale);
    glVertex2f(cx + -ax, cy + 30.f * scale - ay);
    glEnd();

    /* legs */
    float lx = sinf(legSwing) * 18.f * scale;
    glBegin(GL_LINES);
    glVertex2f(cx, cy);
    glVertex2f(cx +  lx, cy - 30.f * scale);
    glVertex2f(cx, cy);
    glVertex2f(cx + -lx, cy - 30.f * scale);
    glEnd();

    /* hat */
    glColor3f(0.20f, 0.20f, 0.20f);
    glBegin(GL_QUADS);
    glVertex2f(cx - 18.f * scale, cy + 64.f * scale);
    glVertex2f(cx + 18.f * scale, cy + 64.f * scale);
    glVertex2f(cx + 12.f * scale, cy + 86.f * scale);
    glVertex2f(cx - 12.f * scale, cy + 86.f * scale);
    glEnd();
    glBegin(GL_LINES);
    glVertex2f(cx - 22.f * scale, cy + 64.f * scale);
    glVertex2f(cx + 22.f * scale, cy + 64.f * scale);
    glEnd();

    glLineWidth(1.f);
}

void sceneIntro(float t)
{
    float white[3] = { 1.f, 1.f, 1.f };
    float gray[3]  = { 0.6f, 0.6f, 0.65f };

    float cx = WIN_WIDTH  / 2.f;
    float cy = WIN_HEIGHT / 2.f;

    /* ── 0–4 s: glowing point ─────────────────────────── */
    if (t < 4000.f) {
        float p  = t / 4000.f;
        float sz = 4.f + p * 20.f;
        glColor3f(0.4f + p * 0.6f, 0.8f, 1.f);
        glPointSize(sz);
        glBegin(GL_POINTS);
        glVertex2f(cx, cy);
        glEnd();
        glPointSize(1.f);
        drawText((int)cx + 22, (int)cy + 10,
                 "glVertex2f — a single point", gray, false);
    }

    /* ── 4–8 s: point → line ──────────────────────────── */
    else if (t < 8000.f) {
        float p  = (t - 4000.f) / 4000.f;
        float ax = cx - 180.f, ay = cy;
        float bx = ax + p * 360.f;

        glColor3f(0.4f, 0.8f, 1.f);
        glLineWidth(2.5f);
        glBegin(GL_LINES);
        glVertex2f(ax, ay); glVertex2f(bx, ay);
        glEnd();
        glLineWidth(1.f);

        glPointSize(8.f);
        glBegin(GL_POINTS);
        glVertex2f(ax, ay); glVertex2f(bx, ay);
        glEnd();
        glPointSize(1.f);

        drawText((int)ax - 10, (int)ay - 22, "A", gray, false);
        drawText((int)bx +  6, (int)ay - 22, "B", gray, false);
    }

    /* ── 8–14 s: line → square ────────────────────────── */
    else if (t < 14000.f) {
        float p = (t - 8000.f) / 6000.f;
        float s = 120.f;
        float vx[4] = { cx-s, cx+s, cx+s, cx-s };
        float vy[4] = { cy-s, cy-s, cy+s, cy+s };

        glColor3f(0.4f, 0.8f, 1.f);
        glLineWidth(2.5f);
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i < 4; i++) {
            float seg0 = i * 0.25f;
            if (p < seg0) break;
            float sp = (p - seg0) / 0.25f;
            if (sp > 1.f) sp = 1.f;
            glVertex2f(vx[i], vy[i]);
            int ni = (i + 1) % 4;
            glVertex2f(vx[i] + (vx[ni] - vx[i]) * sp,
                       vy[i] + (vy[ni] - vy[i]) * sp);
        }
        glEnd();
        glLineWidth(1.f);
    }

    /* ── 14–18 s: square fills ────────────────────────── */
    else if (t < 18000.f) {
        float p = (t - 14000.f) / 4000.f;
        float s = 120.f;

        glColor3f(0.14f, 0.40f, 0.68f);
        float fillH = p * 2.f * s;
        glBegin(GL_QUADS);
        glVertex2f(cx - s + 1, cy - s + 1);
        glVertex2f(cx + s - 1, cy - s + 1);
        glVertex2f(cx + s - 1, cy - s + 1 + fillH);
        glVertex2f(cx - s + 1, cy - s + 1 + fillH);
        glEnd();

        glColor3f(0.4f, 0.8f, 1.f);
        glLineWidth(2.f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(cx - s, cy - s); glVertex2f(cx + s, cy - s);
        glVertex2f(cx + s, cy + s); glVertex2f(cx - s, cy + s);
        glEnd();
        glLineWidth(1.f);
    }

    /* ── 18–24 s: title letters ───────────────────────── */
    else if (t < 24000.f) {
        float p = (t - 18000.f) / 6000.f;
        float s = 120.f;

        /* keep filled square */
        glColor3f(0.14f, 0.40f, 0.68f);
        glBegin(GL_QUADS);
        glVertex2f(cx-s,cy-s); glVertex2f(cx+s,cy-s);
        glVertex2f(cx+s,cy+s); glVertex2f(cx-s,cy+s);
        glEnd();
        glColor3f(0.4f,0.8f,1.f);
        glLineWidth(2.f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(cx-s,cy-s); glVertex2f(cx+s,cy-s);
        glVertex2f(cx+s,cy+s); glVertex2f(cx-s,cy+s);
        glEnd();
        glLineWidth(1.f);

        const char* title = "COMPUTER GRAPHICS";
        int len  = (int)strlen(title);
        int show = (int)(p * (len + 2));
        if (show > len) show = len;
        char buf[32] = { 0 };
        strncpy(buf, title, show);
        drawText((int)(cx - 162), (int)(cy + 185), buf, white, true);
    }

    /* ── 24–28 s: subtitle ────────────────────────────── */
    else if (t < 28000.f) {
        float p = (t - 24000.f) / 4000.f;
        drawText((int)(cx - 162), (int)(cy + 185),
                 "COMPUTER GRAPHICS", white, true);

        float sc[3] = { p * 0.7f, p * 0.7f, p * 0.75f };
        drawText((int)(cx - 170), (int)(cy + 158),
                 "A Teaching Film  |  University of Moratuwa", sc, false);

        /* render loop diagram */
        if (p > 0.3f) {
            const char* steps[] = { "Clear", "Draw", "Show" };
            float cols[3][3] = {
                {1.f,.3f,.3f}, {.4f,.8f,.4f}, {.4f,.6f,1.f}
            };
            float rcy = cy + 20.f;
            for (int i = 0; i < 3; i++) {
                float rx = cx - 200.f + i * 200.f;
                glColor3f(cols[i][0], cols[i][1], cols[i][2]);
                glBegin(GL_LINE_LOOP);
                for (int j = 0; j < 24; j++) {
                    float a = j * 3.14159f * 2.f / 24.f;
                    glVertex2f(rx + cosf(a) * 38.f, rcy + sinf(a) * 38.f);
                }
                glEnd();
                drawText((int)(rx - 16), (int)(rcy - 6),
                         steps[i], cols[i], false);
                if (i < 2) {
                    glColor3f(.7f,.7f,.7f);
                    glBegin(GL_LINES);
                    glVertex2f(rx + 38.f, rcy);
                    glVertex2f(rx + 162.f, rcy);
                    glEnd();
                }
            }
            drawText((int)(cx - 38), (int)(rcy - 60),
                     "~60 fps loop", gray, false);
        }
    }

    /* ── 28–30 s: Prof. Pixel walks in ───────────────── */
    else {
        float p = (t - 28000.f) / 2000.f;
        drawText((int)(cx - 162), (int)(cy + 185),
                 "COMPUTER GRAPHICS", white, true);
        drawText((int)(cx - 170), (int)(cy + 158),
                 "A Teaching Film  |  University of Moratuwa", gray, false);

        float px2 = -80.f + p * (cx - 60.f);
        float swing = sinf(p * 22.f) * 0.4f;
        drawProfPixel(px2, cy - 130.f, 1.0f, swing, 0.f);

        if (p > 0.65f) {
            drawText((int)(px2 + 45), (int)(cy - 20),
                     "Welcome! Shall we begin?", white, false);
        }
    }
}