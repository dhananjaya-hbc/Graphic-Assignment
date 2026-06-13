#include "common.h"
#include <cstdlib>
#include <cstdio>

/* ── Global state ───────────────────────────────────────── */
static float g_time   = 0.0f;   // ms within current scene
static int   g_lastMs = 0;
static int   g_scene  = 0;      // 0=intro, 1-5=scenes, 6=outro
static bool  g_paused = false;

/* ── Scene durations (ms) ───────────────────────────────── */
static const float SCENE_DURATION[] = {
    INTRO_DUR,    // 0  intro   30 s
    SCENE_DUR,    // 1  scene1 120 s
    SCENE_DUR,    // 2  scene2 120 s
    SCENE_DUR,    // 3  scene3 120 s
    SCENE_DUR,    // 4  scene4 120 s
    SCENE5_DUR,   // 5  scene5  90 s
    OUTRO_DUR,    // 6  outro   30 s
};

static const int NUM_SCENES = 7;   // 0..6

static const char* SCENE_NAMES[] = {
    "INTRO  — Opening",
    "SCENE 1 — Drawing Primitives & OpenGL Setup",
    "SCENE 2 — Filling Algorithms",
    "SCENE 3 — 2D Transformations",
    "SCENE 4 — Viewing & Clipping",
    "SCENE 5 — 3D Graphics & Animation",
    "OUTRO  — Closing",
};

/* ── 2D ortho setup ─────────────────────────────────────── */
static void enter2D()
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WIN_WIDTH, 0, WIN_HEIGHT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glViewport(0, 0, WIN_WIDTH, WIN_HEIGHT);
}

/* ── Dark gradient background ───────────────────────────── */
static void drawBackground()
{
    glBegin(GL_QUADS);
    glColor3f(0.04f, 0.04f, 0.10f); glVertex2i(0, 0);
    glColor3f(0.04f, 0.04f, 0.10f); glVertex2i(WIN_WIDTH, 0);
    glColor3f(0.08f, 0.08f, 0.18f); glVertex2i(WIN_WIDTH, WIN_HEIGHT);
    glColor3f(0.08f, 0.08f, 0.18f); glVertex2i(0, WIN_HEIGHT);
    glEnd();
}

/* ── HUD: scene selector bar at the bottom ──────────────── */
static void drawHUD()
{
    /* ensure we are in 2D before drawing HUD */
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, WIN_WIDTH, 0, WIN_HEIGHT);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);

    /* semi-transparent bar */
    glColor4f(0.04f, 0.04f, 0.10f, 0.88f);
    glBegin(GL_QUADS);
    glVertex2i(0,  0);
    glVertex2i(WIN_WIDTH, 0);
    glVertex2i(WIN_WIDTH, 44);
    glVertex2i(0,  44);
    glEnd();

    /* top border line */
    glColor3f(0.25f, 0.25f, 0.40f);
    glBegin(GL_LINES);
    glVertex2i(0, 44); glVertex2i(WIN_WIDTH, 44);
    glEnd();

    /* scene buttons  0 1 2 3 4 5 6 */
    const char* labels[] = {
        "[0]Intro",
        "[1]Primitives",
        "[2]Fill",
        "[3]Transform",
        "[4]Clip",
        "[5]3D/Anim",
        "[6]Outro"
    };
    const float* cols[] = {
        COL_WHITE,
        COL_SCENE1,
        COL_SCENE2,
        COL_SCENE3,
        COL_SCENE4,
        COL_SCENE5,
        COL_WHITE,
    };

    int btnW = WIN_WIDTH / NUM_SCENES;

    for (int i = 0; i < NUM_SCENES; i++) {
        int bx = i * btnW;
        int bx2 = bx + btnW;

        /* highlight active scene */
        if (i == g_scene) {
            glColor4f(cols[i][0] * 0.25f,
                      cols[i][1] * 0.25f,
                      cols[i][2] * 0.25f,
                      0.95f);
            glBegin(GL_QUADS);
            glVertex2i(bx + 1, 1);
            glVertex2i(bx2 - 1, 1);
            glVertex2i(bx2 - 1, 43);
            glVertex2i(bx + 1, 43);
            glEnd();

            /* bright top bar for active */
            glColor3fv(cols[i]);
            glLineWidth(3.f);
            glBegin(GL_LINES);
            glVertex2i(bx + 1, 43);
            glVertex2i(bx2 - 1, 43);
            glEnd();
            glLineWidth(1.f);
        }

        /* separator */
        glColor3f(0.22f, 0.22f, 0.35f);
        glBegin(GL_LINES);
        glVertex2i(bx2, 0); glVertex2i(bx2, 44);
        glEnd();

        /* label */
        const float* lc = (i == g_scene) ? cols[i] : COL_GRAY;
        drawText(bx + 6, 14, labels[i], lc, false);
    }

    /* progress bar for current scene */
    float dur = SCENE_DURATION[g_scene];
    float prg = (dur > 0.f) ? (g_time / dur) : 0.f;
    if (prg > 1.f) prg = 1.f;

    int barX  = g_scene * btnW + 1;
    int barW  = btnW - 2;
    int fillW = (int)(prg * barW);

    glColor3f(0.18f, 0.18f, 0.28f);
    glBegin(GL_QUADS);
    glVertex2i(barX, 2);
    glVertex2i(barX + barW, 2);
    glVertex2i(barX + barW, 6);
    glVertex2i(barX, 6);
    glEnd();

    if (fillW > 0) {
        glColor3fv((g_scene >= 1 && g_scene <= 5)
                   ? cols[g_scene] : COL_WHITE);
        glBegin(GL_QUADS);
        glVertex2i(barX, 2);
        glVertex2i(barX + fillW, 2);
        glVertex2i(barX + fillW, 6);
        glVertex2i(barX, 6);
        glEnd();
    }

    /* pause indicator */
    if (g_paused) {
        float yc[3] = { 1.f, 1.f, 0.3f };
        drawText(WIN_WIDTH - 90, 14, "  PAUSED", yc, false);
    }

    /* time display */
    char tbuf[32];
    int sec = (int)(g_time / 1000.f);
    int mn  = sec / 60; sec %= 60;
    snprintf(tbuf, sizeof(tbuf), "%d:%02d", mn, sec);
    drawText(WIN_WIDTH - 58, 28, tbuf, COL_GRAY, false);

    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);  glPopMatrix();
}

/* ── Display ────────────────────────────────────────────── */
static void display()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float t = g_time;

    switch (g_scene) {
        case 0:
            enter2D();
            drawBackground();
            sceneIntro(t);
            break;
        case 1:
            enter2D();
            drawBackground();
            scene1(t);
            break;
        case 2:
            enter2D();
            drawBackground();
            scene2(t);
            break;
        case 3:
            enter2D();
            drawBackground();
            scene3(t);
            break;
        case 4:
            enter2D();
            drawBackground();
            scene4(t);
            break;
        case 5:
            /* scene5 manages its own 3D/2D switching */
            scene5(t);
            break;
        case 6:
            enter2D();
            drawBackground();
            sceneOutro(t);
            break;
        default:
            enter2D();
            drawBackground();
            break;
    }

    /* HUD always on top */
    drawHUD();

    glutSwapBuffers();
}

/* ── Auto-advance to next scene ─────────────────────────── */
static void advanceIfDone()
{
    float dur = SCENE_DURATION[g_scene];
    if (g_time >= dur) {
        if (g_scene < NUM_SCENES - 1) {
            g_scene++;
            g_time = 0.f;
        } else {
            /* loop back to intro */
            g_scene = 0;
            g_time  = 0.f;
        }
    }
}

/* ── Timer (~60 fps) ────────────────────────────────────── */
static void timer(int)
{
    int ms = glutGet(GLUT_ELAPSED_TIME);
    int dt = ms - g_lastMs;
    g_lastMs = ms;

    if (!g_paused) {
        if (dt > 200) dt = 200;     /* clamp big pauses */
        g_time += (float)dt;
        advanceIfDone();
    }

    glutPostRedisplay();
    glutTimerFunc(16, timer, 0);
}

/* ── Jump to scene ──────────────────────────────────────── */
static void jumpTo(int scene)
{
    if (scene < 0) scene = 0;
    if (scene >= NUM_SCENES) scene = NUM_SCENES - 1;
    g_scene = scene;
    g_time  = 0.f;
}

/* ── Keyboard ───────────────────────────────────────────── */
static void keyboard(unsigned char k, int, int)
{
    switch (k) {
        /* scene select */
        case '0': jumpTo(0); break;
        case '1': jumpTo(1); break;
        case '2': jumpTo(2); break;
        case '3': jumpTo(3); break;
        case '4': jumpTo(4); break;
        case '5': jumpTo(5); break;
        case '6': jumpTo(6); break;

        /* navigation */
        case 'n': case 'N':   /* next scene */
            jumpTo(g_scene + 1); break;
        case 'b': case 'B':   /* back / previous scene */
            jumpTo(g_scene - 1); break;

        /* playback */
        case 'r': case 'R':   /* restart current scene */
            g_time = 0.f; break;
        case ' ':             /* pause / resume */
            g_paused = !g_paused;
            g_lastMs = glutGet(GLUT_ELAPSED_TIME);
            break;

        /* quit */
        case 'q': case 'Q':
        case 27:              /* ESC */
            exit(0);
    }
}

/* ── Special keys (arrow keys) ──────────────────────────── */
static void specialKey(int k, int, int)
{
    switch (k) {
        case GLUT_KEY_RIGHT: jumpTo(g_scene + 1); break;
        case GLUT_KEY_LEFT:  jumpTo(g_scene - 1); break;
        case GLUT_KEY_UP:
            /* skip forward 10 s */
            g_time += 10000.f;
            advanceIfDone();
            break;
        case GLUT_KEY_DOWN:
            /* skip back 10 s */
            g_time -= 10000.f;
            if (g_time < 0.f) g_time = 0.f;
            break;
    }
}

/* ── Main ───────────────────────────────────────────────── */
int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WIN_WIDTH, WIN_HEIGHT);
    glutCreateWindow("Computer Graphics — Prof. Pixel's Classroom");

    glClearColor(0.04f, 0.04f, 0.10f, 1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_POINT_SMOOTH);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKey);

    g_lastMs = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(16, timer, 0);
    glutMainLoop();
    return 0;
}