#include "common.h"
#include <cstring>
#include <cstdio>
#include <cmath>

void sceneOutro(float t)
{
    float p = t / 30000.f;
    if (p > 1.f) p = 1.f;

    float white[3] = { 1.f, 1.f, 1.f };
    float gray[3]  = { 0.62f, 0.62f, 0.68f };

    /* ── 5 concept nodes ──────────────────────────────── */
    static const float C1[3] = { .35f, .70f, 1.f  };
    static const float C2[3] = { .20f, .85f, .45f };
    static const float C3[3] = { 1.f,  .72f, .10f };
    static const float C4[3] = { 1.f,  .28f, .32f };
    static const float C5[3] = { .72f, .35f, 1.f  };

    struct Node {
        const char* title;
        const char* line1;
        const char* line2;
        const float* col;
    } nodes[] = {
        { "Drawing\nPrimitives",   "Points . Lines",    "Circles . Polygons",       C1 },
        { "Filling\nAlgorithms",   "Boundary . Flood",  "Scan-Line",                C2 },
        { "2D\nTransformations",   "Translate . Rotate","Scale . Reflect . Shear",  C3 },
        { "Viewing &\nClipping",   "Window . Viewport", "Cohen-S . Liang-B",        C4 },
        { "3D Graphics\n& Anim.",  "Transforms . Proj", "Z-Buffer . Animation",     C5 },
    };
    int N = 5;

    float startX = 60.f, nodeW = 220.f, nodeH = 190.f;
    float gap    = (WIN_WIDTH - startX * 2.f - nodeW * N) / (N - 1);
    float nodeY  = 390.f;

    int show = (int)(p * (N + 1.5f));
    if (show > N) show = N;

    for (int i = 0; i < show; i++) {
        float bx = startX + i * (nodeW + gap);
        float fadeIn = (p - (float)i / (N + 1.5f)) / 0.14f;
        if (fadeIn > 1.f) fadeIn = 1.f;
        if (fadeIn < 0.f) fadeIn = 0.f;

        /* filled background */
        glColor4f(nodes[i].col[0] * .25f,
                  nodes[i].col[1] * .25f,
                  nodes[i].col[2] * .25f,
                  fadeIn * 0.92f);
        glBegin(GL_QUADS);
        glVertex2f(bx, nodeY);
        glVertex2f(bx + nodeW, nodeY);
        glVertex2f(bx + nodeW, nodeY + nodeH);
        glVertex2f(bx, nodeY + nodeH);
        glEnd();

        /* border */
        glColor3fv(nodes[i].col);
        glLineWidth(2.5f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(bx, nodeY);
        glVertex2f(bx + nodeW, nodeY);
        glVertex2f(bx + nodeW, nodeY + nodeH);
        glVertex2f(bx, nodeY + nodeH);
        glEnd();
        glLineWidth(1.f);

        /* title (split on \n) */
        const char* tl = nodes[i].title;
        int nl = (int)strcspn(tl, "\n");
        char buf[48] = { 0 };
        strncpy(buf, tl, nl);
        drawText((int)(bx + 8), (int)(nodeY + nodeH - 22), buf,
                 nodes[i].col, false);
        if (tl[nl])
            drawText((int)(bx + 8), (int)(nodeY + nodeH - 40),
                     tl + nl + 1, nodes[i].col, false);

        /* algorithm lines */
        drawText((int)(bx + 8), (int)(nodeY + 90),
                 nodes[i].line1, gray, false);
        drawText((int)(bx + 8), (int)(nodeY + 68),
                 nodes[i].line2, gray, false);

        /* member label */
        char mb[8]; snprintf(mb, sizeof(mb), "M%d", i + 1);
        drawText((int)(bx + nodeW / 2.f - 8), (int)(nodeY + 30),
                 mb, nodes[i].col, false);

        /* arrow to next */
        if (i < show - 1) {
            float ax0 = bx + nodeW;
            float ax1 = bx + nodeW + gap;
            float ay2 = nodeY + nodeH / 2.f;
            glColor3fv(nodes[i].col);
            glLineWidth(2.f);
            glBegin(GL_LINES);
            glVertex2f(ax0, ay2); glVertex2f(ax1 - 8.f, ay2);
            glEnd();
            glBegin(GL_TRIANGLES);
            glVertex2f(ax1,        ay2);
            glVertex2f(ax1 - 14.f, ay2 - 7.f);
            glVertex2f(ax1 - 14.f, ay2 + 7.f);
            glEnd();
            glLineWidth(1.f);
        }
    }

    /* ── final title ─────────────────────────────────── */
    if (p > 0.72f) {
        float a2 = (p - 0.72f) / 0.28f;
        glColor4f(1.f, 1.f, 1.f, a2);
        drawText(WIN_WIDTH / 2 - 238, (int)(nodeY - 55),
                 "Computer Graphics — From a Point to a World",
                 white, true);
    }

    /* ── credits ─────────────────────────────────────── */
    if (p > 0.86f) {
        float a3 = (p - 0.86f) / 0.14f;
        float gc[3] = { a3 * .65f, a3 * .65f, a3 * .70f };
        drawText(WIN_WIDTH / 2 - 210, 155,
                 "University of Moratuwa  |  Computer Graphics", gc, false);
        drawText(WIN_WIDTH / 2 - 115, 125,
                 "OpenGL / GLUT Project", gc, false);
    }

    /* ── Prof. Pixel bow ─────────────────────────────── */
    if (p > 0.58f) {
        float pp = (p - 0.58f) / 0.42f;
        float px2 = WIN_WIDTH * 0.5f;
        float py2 = 280.f;
        float bow = sinf(pp * 3.14159f) * (-38.f);

        glColor3f(1.f, 0.92f, 0.60f);
        glLineWidth(2.5f);

        /* head */
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 20; i++) {
            float a = i * 3.14159f * 2.f / 20.f;
            glVertex2f(px2 + cosf(a) * 13.f, py2 + 52.f + sinf(a) * 13.f);
        }
        glEnd();

        /* torso — tilted for bow */
        glPushMatrix();
        glTranslatef(px2, py2 + 40.f, 0);
        glRotatef(bow, 0, 0, 1);
        glBegin(GL_LINES);
        glVertex2f(0, 0); glVertex2f(0, -40.f);
        glEnd();
        glPopMatrix();

        /* straight standing torso (dim) */
        glColor3f(0.5f, 0.46f, 0.30f);
        glBegin(GL_LINES);
        glVertex2f(px2, py2); glVertex2f(px2, py2 + 40.f);
        glEnd();

        /* hat */
        glColor3f(0.20f, 0.20f, 0.20f);
        glBegin(GL_QUADS);
        glVertex2f(px2 - 17.f, py2 + 63.f);
        glVertex2f(px2 + 17.f, py2 + 63.f);
        glVertex2f(px2 + 11.f, py2 + 84.f);
        glVertex2f(px2 - 11.f, py2 + 84.f);
        glEnd();
        glLineWidth(1.f);

        if (pp > 0.45f)
            drawText((int)(px2 - 58), (int)(py2 - 22),
                     "See you next render!", white, false);
    }
}