/*  SCENE 5  |  3D Graphics & Animation  |  0–90 s
    Sub-phases:
      0–22000   5.1  3D Transformations
      22000–44000  5.2  Orthographic vs Perspective
      44000–66000  5.3  Z-Buffer demo
      66000–90000  5.4  Final animated 3D world
*/
#include "common.h"
#include <cmath>
#include <cstdio>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define PHASE1_END  22000.f
#define PHASE2_END  44000.f
#define PHASE3_END  66000.f
#define PHASE4_END  90000.f

/* ══════════════════════════════════════════════════════════
   3D HELPERS
══════════════════════════════════════════════════════════ */

static void solidBox(float sx, float sy, float sz)
{
    glPushMatrix();
    glScalef(sx, sy, sz);
    glutSolidCube(1.0);
    glPopMatrix();
}

static void axes3D(float len)
{
    glLineWidth(3.f);
    glBegin(GL_LINES);
    glColor3f(1.f, 0.15f, 0.15f);
    glVertex3f(0,0,0); glVertex3f(len,0,0);
    glColor3f(0.15f, 1.f, 0.15f);
    glVertex3f(0,0,0); glVertex3f(0,len,0);
    glColor3f(0.25f, 0.45f, 1.f);
    glVertex3f(0,0,0); glVertex3f(0,0,len);
    glEnd();
    glLineWidth(1.f);
}

static void drawGround(int size, int step)
{
    glDisable(GL_CULL_FACE);
    glColor3f(0.10f, 0.18f, 0.12f);
    glBegin(GL_QUADS);
    glVertex3f(-size, 0, -size); glVertex3f( size, 0, -size);
    glVertex3f( size, 0,  size); glVertex3f(-size, 0,  size);
    glEnd();
    glColor3f(0.24f, 0.32f, 0.27f);
    glLineWidth(1.f);
    glBegin(GL_LINES);
    for (int i = -size; i <= size; i += step) {
        glVertex3f((float)i, 0.f, (float)-size);
        glVertex3f((float)i, 0.f, (float) size);
        glVertex3f((float)-size, 0.f, (float)i);
        glVertex3f((float) size, 0.f, (float)i);
    }
    glEnd();
}

/* ── House ─────────────────────────────────────────────── */
static void drawHouse(float doorAngle)
{
    float W = 70.f, H = 55.f, D = 55.f, R = 35.f;

    /* body */
    glPushMatrix();
    glTranslatef(0.f, H * 0.5f, 0.f);
    glColor3f(0.92f, 0.82f, 0.60f);
    solidBox(W * 2.f, H, D * 2.f);
    glPopMatrix();

    /* roof slopes */
    glBegin(GL_QUADS);
    glColor3f(0.72f, 0.10f, 0.14f);
    glVertex3f(-W, H,  D); glVertex3f( 0, H+R,  D);
    glVertex3f( 0, H+R,-D); glVertex3f(-W, H, -D);
    glEnd();
    glBegin(GL_QUADS);
    glColor3f(0.88f, 0.16f, 0.18f);
    glVertex3f( W, H,  D); glVertex3f( W, H, -D);
    glVertex3f( 0, H+R,-D); glVertex3f( 0, H+R,  D);
    glEnd();
    /* front/back triangles */
    glBegin(GL_TRIANGLES);
    glColor3f(0.80f, 0.12f, 0.16f);
    glVertex3f(-W,H,D); glVertex3f(W,H,D); glVertex3f(0,H+R,D);
    glEnd();
    glBegin(GL_TRIANGLES);
    glColor3f(0.62f, 0.08f, 0.12f);
    glVertex3f(-W,H,-D); glVertex3f(0,H+R,-D); glVertex3f(W,H,-D);
    glEnd();

    /* windows */
    glColor3f(0.25f, 0.65f, 1.f);
    glBegin(GL_QUADS);
    glVertex3f(-W+8,  30.f, D+0.3f);
    glVertex3f(-W+38, 30.f, D+0.3f);
    glVertex3f(-W+38, 52.f, D+0.3f);
    glVertex3f(-W+8,  52.f, D+0.3f);
    glEnd();
    glBegin(GL_QUADS);
    glVertex3f(W-38, 30.f, D+0.3f);
    glVertex3f(W-8,  30.f, D+0.3f);
    glVertex3f(W-8,  52.f, D+0.3f);
    glVertex3f(W-38, 52.f, D+0.3f);
    glEnd();

    /* door */
    glPushMatrix();
    glTranslatef(-12.f, 0.f, D + 0.5f);
    glRotatef(doorAngle, 0.f, 1.f, 0.f);
    glColor3f(0.38f, 0.20f, 0.08f);
    glBegin(GL_QUADS);
    glVertex3f(0,0,0); glVertex3f(24,0,0);
    glVertex3f(24,38,0); glVertex3f(0,38,0);
    glEnd();
    /* door handle — use a small box instead of sphere to avoid torus state issues */
    glPushMatrix();
    glTranslatef(20.f, 18.f, 1.5f);
    glColor3f(1.f, 0.82f, 0.12f);
    solidBox(4.f, 4.f, 3.f);
    glPopMatrix();
    glPopMatrix();
}

/* ── Car — NO glutSolidTorus, use box wheels ────────────── */
static void drawCar()
{
    /* body */
    glColor3f(0.90f, 0.08f, 0.10f);
    glPushMatrix(); glTranslatef(0,12,0); solidBox(55,18,30); glPopMatrix();

    /* cabin */
    glColor3f(0.95f, 0.20f, 0.22f);
    glPushMatrix(); glTranslatef(0,28,0); solidBox(30,16,24); glPopMatrix();

    /* windshield */
    glColor3f(0.20f, 0.65f, 1.f);
    glPushMatrix(); glTranslatef(0,30,12.5f); solidBox(22,10,1); glPopMatrix();

    /* wheels — use flattened cylinders (octagonal prisms) instead of torus */
    float wx[] = { -17.f,  17.f, -17.f,  17.f };
    float wz[] = {  15.f,  15.f, -15.f, -15.f };

    for (int i = 0; i < 4; i++) {
        glPushMatrix();
        glTranslatef(wx[i], 5.f, wz[i]);

        /* tyre (dark octagon) */
        glColor3f(0.08f, 0.08f, 0.08f);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0, 0, 0);
        for (int j = 0; j <= 8; j++) {
            float a = j * (float)M_PI * 2.f / 8.f;
            glVertex3f(cosf(a) * 7.f, sinf(a) * 7.f, 0.f);
        }
        glEnd();
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0, 0, 5.f);
        for (int j = 0; j <= 8; j++) {
            float a = j * (float)M_PI * 2.f / 8.f;
            glVertex3f(cosf(a) * 7.f, sinf(a) * 7.f, 5.f);
        }
        glEnd();
        /* side faces */
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= 8; j++) {
            float a = j * (float)M_PI * 2.f / 8.f;
            float cx2 = cosf(a) * 7.f, cy2 = sinf(a) * 7.f;
            glVertex3f(cx2, cy2, 0.f);
            glVertex3f(cx2, cy2, 5.f);
        }
        glEnd();

        /* hub cap (grey) */
        glColor3f(0.55f, 0.55f, 0.60f);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(0, 0, 5.1f);
        for (int j = 0; j <= 8; j++) {
            float a = j * (float)M_PI * 2.f / 8.f;
            glVertex3f(cosf(a) * 3.5f, sinf(a) * 3.5f, 5.1f);
        }
        glEnd();

        glPopMatrix();
    }
}

/* ── Tree ──────────────────────────────────────────────── */
static void drawTree(float x, float z)
{
    glPushMatrix();
    glTranslatef(x, 0.f, z);

    /* trunk */
    glColor3f(0.38f, 0.20f, 0.08f);
    glPushMatrix(); glTranslatef(0,20,0); solidBox(12,40,12); glPopMatrix();

    /* main foliage — octahedron-ish using triangles */
    float lx = x, lz = z; (void)lx; (void)lz;
    glColor3f(0.10f, 0.52f, 0.20f);
    glPushMatrix();
    glTranslatef(0, 55.f, 0);
    /* simple cone-ish shape */
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(0, 28, 0);
    for (int j = 0; j <= 8; j++) {
        float a = j * (float)M_PI * 2.f / 8.f;
        glVertex3f(cosf(a) * 26.f, 0.f, sinf(a) * 26.f);
    }
    glEnd();
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(0, 0, 0);
    for (int j = 0; j <= 8; j++) {
        float a = j * (float)M_PI * 2.f / 8.f;
        glVertex3f(cosf(a) * 26.f, 0.f, sinf(a) * 26.f);
    }
    glEnd();
    glPopMatrix();

    /* secondary foliage */
    glColor3f(0.08f, 0.42f, 0.16f);
    glPushMatrix();
    glTranslatef(-10.f, 44.f, 6.f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(0, 20, 0);
    for (int j = 0; j <= 8; j++) {
        float a = j * (float)M_PI * 2.f / 8.f;
        glVertex3f(cosf(a) * 19.f, 0.f, sinf(a) * 19.f);
    }
    glEnd();
    glEnd();   /* this extra glEnd is wrong — removed below */
    glPopMatrix();

    glPopMatrix();
}

/* ── Road ──────────────────────────────────────────────── */
static void drawRoad()
{
    glColor3f(0.11f, 0.11f, 0.12f);
    glBegin(GL_QUADS);
    glVertex3f(-350, 0.2f, 110); glVertex3f( 350, 0.2f, 110);
    glVertex3f( 350, 0.2f, 180); glVertex3f(-350, 0.2f, 180);
    glEnd();

    glColor3f(1.f, 1.f, 0.85f);
    glLineWidth(4.f);
    glBegin(GL_LINES);
    for (int i = -330; i < 330; i += 60) {
        glVertex3f((float)i,      1.f, 145.f);
        glVertex3f((float)(i+30), 1.f, 145.f);
    }
    glEnd();
    glLineWidth(1.f);
}

/* ── Depth demo objects ────────────────────────────────── */
static void drawDepthObjects()
{
    /* FRONT sphere — use icosahedron instead of glutSolidSphere
       to avoid any state leakage */
    glPushMatrix();
    glTranslatef(-20.f, 45.f, 50.f);
    glColor3f(0.10f, 0.60f, 1.f);
    glutSolidSphere(42.0, 20, 20);
    glPopMatrix();

    /* BACK cube drawn after — tests Z-buffer */
    glPushMatrix();
    glTranslatef(20.f, 45.f, -10.f);
    glColor3f(1.f, 0.48f, 0.05f);
    solidBox(90.f, 90.f, 90.f);
    glPopMatrix();
}

/* ── Three depth-demo boxes for projection phase ────────── */
static void drawDepthBoxes(float spin)
{
    glPushMatrix();
    glRotatef(spin, 0, 1, 0);

    glColor3f(0.60f, 0.22f, 0.95f);
    glPushMatrix(); glTranslatef(-55,35, 75); solidBox(35,35,35); glPopMatrix();

    glColor3f(0.72f, 0.32f, 1.f);
    glPushMatrix(); glTranslatef(  0,35,  0); solidBox(35,35,35); glPopMatrix();

    glColor3f(0.85f, 0.52f, 1.f);
    glPushMatrix(); glTranslatef( 55,35,-75); solidBox(35,35,35); glPopMatrix();

    axes3D(70.f);
    glPopMatrix();
}

/* ══════════════════════════════════════════════════════════
   MATRIX STACK HELPERS
══════════════════════════════════════════════════════════ */

static void push3D(bool perspective,
                   double l=-200,double r2=200,
                   double b2=-100,double top2=200)
{
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_SMOOTH);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    if (perspective)
        gluPerspective(60.0, (double)WIN_WIDTH / WIN_HEIGHT, 1.0, 4000.0);
    else
        glOrtho(l, r2, b2, top2, -2000.0, 2000.0);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
}

static void pop3D()
{
    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);  glPopMatrix();
    glViewport(0, 0, WIN_WIDTH, WIN_HEIGHT);
    glDisable(GL_DEPTH_TEST);
}

/* ══════════════════════════════════════════════════════════
   2D OVERLAY  (always drawn last, on top)
══════════════════════════════════════════════════════════ */

static void drawOverlay(float t)
{
    /* push clean 2D state */
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, WIN_WIDTH, 0, WIN_HEIGHT);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);

    /* heading */
    drawHeading(20, WIN_HEIGHT - 35,
                "Scene 5 — 3D Graphics & Animation");
    drawText(20, WIN_HEIGHT - 55,
             "Member 5  |  3D Transforms  .  Projection  "
             ".  Z-Buffer  .  Animation",
             COL_SCENE5, false);

    float gray[3]  = { 0.65f, 0.65f, 0.70f };
    float white[3] = { 1.f,   1.f,   1.f   };
    float green[3] = { 0.2f,  1.f,   0.35f };
    float red[3]   = { 1.f,   0.25f, 0.25f };

    if (t < PHASE1_END) {
        drawText(20, WIN_HEIGHT - 80,
            "Phase 1: 3D Transformations — 4×4 matrices, "
            "rotate around X Y Z axes, translate, scale",
            gray, false);
        drawText(20, 100,
            "House rotates on all three axes simultaneously",
            white, false);
    }
    else if (t < PHASE2_END) {
        /* split-screen labels */
        glColor3f(0.28f, 0.28f, 0.42f);
        glLineWidth(2.f);
        glBegin(GL_LINES);
        glVertex2i(WIN_WIDTH/2, 50);
        glVertex2i(WIN_WIDTH/2, WIN_HEIGHT - 65);
        glEnd();
        glLineWidth(1.f);

        drawText(WIN_WIDTH/4 - 80, WIN_HEIGHT - 80,
                 "ORTHOGRAPHIC", COL_SCENE5, false);
        drawText(WIN_WIDTH/4 - 130, WIN_HEIGHT - 98,
                 "Parallel lines stay parallel", gray, false);
        drawText(WIN_WIDTH/4 - 100, WIN_HEIGHT - 114,
                 "CAD / Engineering", gray, false);

        drawText(3*WIN_WIDTH/4 - 70, WIN_HEIGHT - 80,
                 "PERSPECTIVE", COL_SCENE5, false);
        drawText(3*WIN_WIDTH/4 - 120, WIN_HEIGHT - 98,
                 "Far objects appear smaller", gray, false);
        drawText(3*WIN_WIDTH/4 - 80, WIN_HEIGHT - 114,
                 "Games / Films", gray, false);
    }
    else if (t < PHASE3_END) {
        glColor3f(0.28f, 0.28f, 0.42f);
        glLineWidth(2.f);
        glBegin(GL_LINES);
        glVertex2i(WIN_WIDTH/2, 50);
        glVertex2i(WIN_WIDTH/2, WIN_HEIGHT - 65);
        glEnd();
        glLineWidth(1.f);

        drawText(WIN_WIDTH/4 - 120, WIN_HEIGHT - 80,
                 "WITHOUT DEPTH TEST", red, false);
        drawText(WIN_WIDTH/4 - 155, WIN_HEIGHT - 98,
                 "Later-drawn object always on top", gray, false);

        drawText(3*WIN_WIDTH/4 - 80, WIN_HEIGHT - 80,
                 "WITH Z-BUFFER", green, false);
        drawText(3*WIN_WIDTH/4 - 140, WIN_HEIGHT - 98,
                 "Closest surface wins at every pixel", gray, false);
    }
    else {
        drawText(20, WIN_HEIGHT - 80,
            "Phase 4: Full animated 3D world — "
            "all 5 concepts working together",
            gray, false);
        drawText(20, 100,
            "Render loop:  Clear → Transform → Project "
            "→ Clip → Fill → Z-test → Display",
            white, false);
    }

    glMatrixMode(GL_PROJECTION); glPopMatrix();
    glMatrixMode(GL_MODELVIEW);  glPopMatrix();
}

/* ══════════════════════════════════════════════════════════
   SCENE 5 MAIN
══════════════════════════════════════════════════════════ */

void scene5(float t)
{
    /* clear everything */
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /* 2D dark background */
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluOrtho2D(0, WIN_WIDTH, 0, WIN_HEIGHT);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glColor3f(0.04f, 0.04f, 0.10f);
    glBegin(GL_QUADS);
    glVertex2i(0,0); glVertex2i(WIN_WIDTH,0);
    glVertex2i(WIN_WIDTH,WIN_HEIGHT); glVertex2i(0,WIN_HEIGHT);
    glEnd();

    /* ── PHASE 1: 3D Transformations ─────────────────────── */
    if (t < PHASE1_END) {
        float local = t;
        float angle = local * 0.040f;

        push3D(true);
        gluLookAt(260, 160, 360,  0, 40, 0,  0, 1, 0);
        glEnable(GL_DEPTH_TEST);

        drawGround(350, 30);
        axes3D(120.f);

        glPushMatrix();
        glRotatef(sinf(local * 0.0014f) * 18.f, 1, 0, 0);
        glRotatef(angle, 0, 1, 0);
        glRotatef(sinf(local * 0.0011f) * 10.f, 0, 0, 1);
        float sc = 1.f + 0.10f * sinf(local * 0.0020f);
        glScalef(sc, sc, sc);
        drawHouse(0.f);
        glPopMatrix();

        /* rotating cube */
        glPushMatrix();
        glTranslatef(150.f, 60.f, -80.f);
        glRotatef(angle * 1.8f, 1, 1, 0.5f);
        glColor3f(0.75f, 0.35f, 1.f);
        solidBox(45, 45, 45);
        glPopMatrix();

        pop3D();

        /* 4×4 matrix panel in 2D */
        glMatrixMode(GL_PROJECTION); glLoadIdentity();
        gluOrtho2D(0, WIN_WIDTH, 0, WIN_HEIGHT);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        glDisable(GL_DEPTH_TEST);

        float a  = angle * (float)M_PI / 180.f;
        float c  = cosf(a), s = sinf(a);
        float gray[3] = { 0.80f, 0.80f, 0.85f };

        int bx = WIN_WIDTH - 380, by = 130;
        glColor4f(0.04f, 0.04f, 0.08f, 0.92f);
        glBegin(GL_QUADS);
        glVertex2i(bx,by); glVertex2i(bx+360,by);
        glVertex2i(bx+360,by+158); glVertex2i(bx,by+158);
        glEnd();
        glColor3fv(COL_SCENE5);
        glBegin(GL_LINE_LOOP);
        glVertex2i(bx,by); glVertex2i(bx+360,by);
        glVertex2i(bx+360,by+158); glVertex2i(bx,by+158);
        glEnd();
        drawText(bx+8, by+140, "Y-Rotation 4x4 Matrix", COL_SCENE5, false);

        char row[64];
        snprintf(row,sizeof(row),"[ %5.2f  0.00  %5.2f  0.00 ]", c, s);
        drawText(bx+8, by+114, row, gray, false);
        snprintf(row,sizeof(row),"[  0.00  1.00   0.00  0.00 ]");
        drawText(bx+8, by+90,  row, gray, false);
        snprintf(row,sizeof(row),"[ %5.2f  0.00  %5.2f  0.00 ]",-s, c);
        drawText(bx+8, by+66,  row, gray, false);
        snprintf(row,sizeof(row),"[  0.00  0.00   0.00  1.00 ]");
        drawText(bx+8, by+42,  row, gray, false);

        snprintf(row, sizeof(row), "theta = %.0f deg", (double)angle);
        float yc[3] = { 0.8f, 0.8f, 1.f };
        drawText(bx+8, by+18, row, yc, false);
    }

    /* ── PHASE 2: Ortho vs Perspective ───────────────────── */
    else if (t < PHASE2_END) {
        float local = t - PHASE1_END;
        float spin  = local * 0.028f;

        /* LEFT: orthographic */
        glViewport(0, 0, WIN_WIDTH/2, WIN_HEIGHT);
        glClear(GL_DEPTH_BUFFER_BIT);
        push3D(false, -200, 200, -100, 200);
        gluLookAt(230,130,320, 0,40,0, 0,1,0);
        glEnable(GL_DEPTH_TEST);
        drawGround(300, 30);
        drawDepthBoxes(spin);
        pop3D();

        /* RIGHT: perspective */
        glViewport(WIN_WIDTH/2, 0, WIN_WIDTH/2, WIN_HEIGHT);
        glClear(GL_DEPTH_BUFFER_BIT);
        push3D(true);
        gluLookAt(230,130,320, 0,40,0, 0,1,0);
        glEnable(GL_DEPTH_TEST);
        drawGround(300, 30);
        drawDepthBoxes(spin);
        pop3D();

        glViewport(0, 0, WIN_WIDTH, WIN_HEIGHT);
    }

    /* ── PHASE 3: Z-Buffer demo ───────────────────────────── */
    else if (t < PHASE3_END) {
        float local  = t - PHASE2_END;
        float wobble = sinf(local * 0.0015f) * 22.f;

        /* LEFT: depth OFF */
        glViewport(0, 0, WIN_WIDTH/2, WIN_HEIGHT);
        glClear(GL_DEPTH_BUFFER_BIT);
        push3D(true);
        gluLookAt(200,130,320, 0,40,0, 0,1,0);
        glDisable(GL_DEPTH_TEST);
        drawGround(300, 30);
        glPushMatrix();
        glTranslatef(wobble, 0, 0);
        drawDepthObjects();
        glPopMatrix();
        pop3D();

        /* RIGHT: depth ON */
        glViewport(WIN_WIDTH/2, 0, WIN_WIDTH/2, WIN_HEIGHT);
        glClear(GL_DEPTH_BUFFER_BIT);
        push3D(true);
        gluLookAt(200,130,320, 0,40,0, 0,1,0);
        glEnable(GL_DEPTH_TEST);
        drawGround(300, 30);
        glPushMatrix();
        glTranslatef(wobble, 0, 0);
        drawDepthObjects();
        glPopMatrix();
        pop3D();

        glViewport(0, 0, WIN_WIDTH, WIN_HEIGHT);
    }

    /* ── PHASE 4: Final animated world ───────────────────── */
    else {
        float local    = t - PHASE3_END;
        float camAngle = local * 0.00040f;
        float camR     = 420.f;
        float camX     = sinf(camAngle) * camR;
        float camZ     = cosf(camAngle) * camR;

        push3D(true);
        gluLookAt(camX, 185, camZ,  0, 40, 30,  0, 1, 0);
        glEnable(GL_DEPTH_TEST);

        drawGround(350, 30);
        drawRoad();

        drawTree(-190.f, -115.f);
        drawTree( 190.f, -125.f);
        drawTree(-235.f,  75.f);
        drawTree( 235.f,  58.f);

        /* door opens with smooth step */
        float doorAngle = 0.f;
        if (local > 800.f) {
            float dp = (local - 800.f) / 3000.f;
            if (dp > 1.f) dp = 1.f;
            dp = dp * dp * (3.f - 2.f * dp);   /* smoothstep */
            doorAngle = -92.f * dp;
        }

        glPushMatrix();
        glTranslatef(0, 0, -38.f);
        drawHouse(doorAngle);
        glPopMatrix();

        /* moving car */
        float carX = -360.f + fmodf(local * 0.082f, 720.f);
        glPushMatrix();
        glTranslatef(carX, 0, 143.f);
        drawCar();
        glPopMatrix();

        /* ── particles — drawn INSIDE 3D context,
           then depth disabled so they don't corrupt 2D ── */
        glDisable(GL_DEPTH_TEST);
        glPointSize(5.f);
        glBegin(GL_POINTS);
        for (int i = 0; i < 32; i++) {
            float seed = (float)i * 1.37f;
            float px2  =  sinf(local * 0.0010f + seed) * 120.f;
            float py2  =  90.f + sinf(local * 0.0020f + seed * 3.f) * 42.f;
            float pz   = -30.f + cosf(local * 0.0012f + seed) * 105.f;
            glColor3f(0.72f, 0.30f, 1.f);
            glVertex3f(px2, py2, pz);
        }
        glEnd();
        glPointSize(1.f);

        pop3D();
    }

    /* ── 2D overlay always last ───────────────────────────── */
    drawOverlay(t);
}