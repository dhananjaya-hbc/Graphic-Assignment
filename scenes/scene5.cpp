/*
  SCENE 5 — 3D Graphics & Animation
  Member 5 | 0-90 seconds

  Phase 1  0-20s  : 3D Transformations  (clean house demo, one axis at a time)
  Phase 2  20-45s : Projection          (ortho vs perspective, clear comparison)
  Phase 3  45-68s : Z-Buffer            (dramatic before/after)
  Phase 4  68-90s : Final animated world
*/
#include "common.h"
#include <cmath>
#include <cstdio>
#include <cstring>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* ═══════════════════════════════════════════════════════════
   MATH HELPERS
═══════════════════════════════════════════════════════════ */
static float smoothstep(float t)
{
    if(t<=0.f) return 0.f;
    if(t>=1.f) return 1.f;
    return t*t*(3.f-2.f*t);
}

static float lerp(float a,float b,float t){ return a+(b-a)*t; }

/* ═══════════════════════════════════════════════════════════
   PURE GEOMETRY — no GLUT solid* calls
═══════════════════════════════════════════════════════════ */

/* Solid box centred at origin */
static void gBox(float W,float H,float D)
{
    float hw=W*.5f,hh=H*.5f,hd=D*.5f;
    /* +Z */
    glBegin(GL_QUADS);
    glVertex3f(-hw,-hh,hd);glVertex3f(hw,-hh,hd);
    glVertex3f(hw,hh,hd);glVertex3f(-hw,hh,hd);
    glEnd();
    /* -Z */
    glBegin(GL_QUADS);
    glVertex3f(hw,-hh,-hd);glVertex3f(-hw,-hh,-hd);
    glVertex3f(-hw,hh,-hd);glVertex3f(hw,hh,-hd);
    glEnd();
    /* -X */
    glBegin(GL_QUADS);
    glVertex3f(-hw,-hh,-hd);glVertex3f(-hw,-hh,hd);
    glVertex3f(-hw,hh,hd);glVertex3f(-hw,hh,-hd);
    glEnd();
    /* +X */
    glBegin(GL_QUADS);
    glVertex3f(hw,-hh,hd);glVertex3f(hw,-hh,-hd);
    glVertex3f(hw,hh,-hd);glVertex3f(hw,hh,hd);
    glEnd();
    /* +Y */
    glBegin(GL_QUADS);
    glVertex3f(-hw,hh,hd);glVertex3f(hw,hh,hd);
    glVertex3f(hw,hh,-hd);glVertex3f(-hw,hh,-hd);
    glEnd();
    /* -Y */
    glBegin(GL_QUADS);
    glVertex3f(-hw,-hh,-hd);glVertex3f(hw,-hh,-hd);
    glVertex3f(hw,-hh,hd);glVertex3f(-hw,-hh,hd);
    glEnd();
}

/* Wire box */
static void gWireBox(float W,float H,float D)
{
    float hw=W*.5f,hh=H*.5f,hd=D*.5f;
    float v[8][3]={
        {-hw,-hh,-hd},{hw,-hh,-hd},{hw,hh,-hd},{-hw,hh,-hd},
        {-hw,-hh,hd},{hw,-hh,hd},{hw,hh,hd},{-hw,hh,hd}
    };
    int e[12][2]={{0,1},{1,2},{2,3},{3,0},{4,5},{5,6},
                  {6,7},{7,4},{0,4},{1,5},{2,6},{3,7}};
    glBegin(GL_LINES);
    for(int i=0;i<12;i++){
        glVertex3fv(v[e[i][0]]);
        glVertex3fv(v[e[i][1]]);
    }
    glEnd();
}

/* Cylinder along Y axis */
static void gCylinder(float r,float h,int seg)
{
    float h2=h*.5f;
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(0,h2,0);
    for(int i=0;i<=seg;i++){
        float a=i*(float)M_PI*2.f/seg;
        glVertex3f(cosf(a)*r,h2,sinf(a)*r);
    }
    glEnd();
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(0,-h2,0);
    for(int i=seg;i>=0;i--){
        float a=i*(float)M_PI*2.f/seg;
        glVertex3f(cosf(a)*r,-h2,sinf(a)*r);
    }
    glEnd();
    glBegin(GL_QUAD_STRIP);
    for(int i=0;i<=seg;i++){
        float a=i*(float)M_PI*2.f/seg;
        float cx=cosf(a)*r,cz=sinf(a)*r;
        glVertex3f(cx,-h2,cz);glVertex3f(cx,h2,cz);
    }
    glEnd();
}

/* Sphere */
static void gSphere(float r,int st,int sl)
{
    for(int i=0;i<st;i++){
        float a0=(float)M_PI*(-0.5f+(float)i/st);
        float a1=(float)M_PI*(-0.5f+(float)(i+1)/st);
        float z0=sinf(a0),z1=sinf(a1);
        float r0=cosf(a0),r1=cosf(a1);
        glBegin(GL_QUAD_STRIP);
        for(int j=0;j<=sl;j++){
            float b=j*(float)M_PI*2.f/sl;
            float cb=cosf(b),sb=sinf(b);
            glVertex3f(r*r1*cb,r*r1*sb,r*z1);
            glVertex3f(r*r0*cb,r*r0*sb,r*z0);
        }
        glEnd();
    }
}

/* Cone along +Y from origin */
static void gCone(float r,float h,int seg)
{
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(0,h,0);
    for(int i=0;i<=seg;i++){
        float a=i*(float)M_PI*2.f/seg;
        glVertex3f(cosf(a)*r,0,sinf(a)*r);
    }
    glEnd();
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(0,0,0);
    for(int i=seg;i>=0;i--){
        float a=i*(float)M_PI*2.f/seg;
        glVertex3f(cosf(a)*r,0,sinf(a)*r);
    }
    glEnd();
}

/* ═══════════════════════════════════════════════════════════
   WORLD OBJECTS
═══════════════════════════════════════════════════════════ */

/* Coordinate axes with coloured tips */
static void drawAxes(float len)
{
    glLineWidth(3.f);
    glBegin(GL_LINES);
    glColor3f(1.f,.2f,.2f); glVertex3f(0,0,0);glVertex3f(len,0,0);
    glColor3f(.2f,1.f,.2f); glVertex3f(0,0,0);glVertex3f(0,len,0);
    glColor3f(.3f,.5f,1.f); glVertex3f(0,0,0);glVertex3f(0,0,len);
    glEnd();
    glLineWidth(1.f);
    /* tips */
    glColor3f(1.f,.3f,.3f);
    glPushMatrix();glTranslatef(len+5,0,0);gBox(5,5,5);glPopMatrix();
    glColor3f(.3f,1.f,.3f);
    glPushMatrix();glTranslatef(0,len+5,0);gBox(5,5,5);glPopMatrix();
    glColor3f(.4f,.6f,1.f);
    glPushMatrix();glTranslatef(0,0,len+5);gBox(5,5,5);glPopMatrix();
}

/* Ground plane with grid */
static void drawGround(float size,float step,
                       float gr,float gg,float gb,
                       float lr,float lg,float lb)
{
    glDisable(GL_CULL_FACE);
    glColor3f(gr,gg,gb);
    glBegin(GL_QUADS);
    glVertex3f(-size,0,-size);glVertex3f(size,0,-size);
    glVertex3f(size,0,size);glVertex3f(-size,0,size);
    glEnd();
    glColor3f(lr,lg,lb);
    glLineWidth(1.f);
    glBegin(GL_LINES);
    for(float i=-size;i<=size;i+=step){
        glVertex3f(i,.05f,-size);glVertex3f(i,.05f,size);
        glVertex3f(-size,.05f,i);glVertex3f(size,.05f,i);
    }
    glEnd();
}

/* ── Beautiful house ─────────────────────────────────────── */
static void drawHouse(float doorAng)
{
    float W=72,H=58,D=58,R=40;

    /* foundation */
    glColor3f(.45f,.38f,.28f);
    glPushMatrix();glTranslatef(0,-3,0);gBox(W*2+8,6,D*2+8);glPopMatrix();

    /* main walls */
    glColor3f(.95f,.85f,.65f);
    glPushMatrix();glTranslatef(0,H*.5f,0);gBox(W*2,H,D*2);glPopMatrix();

    /* darker side wall */
    glColor3f(.80f,.70f,.52f);
    glBegin(GL_QUADS);
    glVertex3f(W+.3f,0,-D);glVertex3f(W+.3f,0,D);
    glVertex3f(W+.3f,H,D);glVertex3f(W+.3f,H,-D);
    glEnd();
    glBegin(GL_QUADS);
    glVertex3f(-W-.3f,0,D);glVertex3f(-W-.3f,0,-D);
    glVertex3f(-W-.3f,H,-D);glVertex3f(-W-.3f,H,D);
    glEnd();

    /* roof */
    glColor3f(.75f,.15f,.18f);
    glBegin(GL_QUADS);
    glVertex3f(-W-8,H,D+8);glVertex3f(0,H+R,D+8);
    glVertex3f(0,H+R,-D-8);glVertex3f(-W-8,H,-D-8);
    glEnd();
    glColor3f(.90f,.20f,.22f);
    glBegin(GL_QUADS);
    glVertex3f(W+8,H,D+8);glVertex3f(W+8,H,-D-8);
    glVertex3f(0,H+R,-D-8);glVertex3f(0,H+R,D+8);
    glEnd();
    glColor3f(.82f,.17f,.20f);
    glBegin(GL_TRIANGLES);
    glVertex3f(-W-8,H,D+8);glVertex3f(W+8,H,D+8);glVertex3f(0,H+R,D+8);
    glEnd();
    glColor3f(.65f,.10f,.14f);
    glBegin(GL_TRIANGLES);
    glVertex3f(-W-8,H,-D-8);glVertex3f(0,H+R,-D-8);glVertex3f(W+8,H,-D-8);
    glEnd();

    /* roof ridge line */
    glColor3f(.50f,.08f,.10f);
    glLineWidth(3.f);
    glBegin(GL_LINES);
    glVertex3f(0,H+R,D+8);glVertex3f(0,H+R,-D-8);
    glEnd();
    glLineWidth(1.f);

    /* left window */
    glColor3f(.20f,.55f,.95f);
    glBegin(GL_QUADS);
    glVertex3f(-W+6,28,D+.5f);glVertex3f(-W+40,28,D+.5f);
    glVertex3f(-W+40,52,D+.5f);glVertex3f(-W+6,52,D+.5f);
    glEnd();
    /* window frame */
    glColor3f(.85f,.75f,.55f);
    glLineWidth(2.f);
    glBegin(GL_LINE_LOOP);
    glVertex3f(-W+6,28,D+.8f);glVertex3f(-W+40,28,D+.8f);
    glVertex3f(-W+40,52,D+.8f);glVertex3f(-W+6,52,D+.8f);
    glEnd();
    glBegin(GL_LINES);
    glVertex3f(-W+23,28,D+.8f);glVertex3f(-W+23,52,D+.8f);
    glVertex3f(-W+6,40,D+.8f);glVertex3f(-W+40,40,D+.8f);
    glEnd();

    /* right window */
    glColor3f(.20f,.55f,.95f);
    glBegin(GL_QUADS);
    glVertex3f(W-40,28,D+.5f);glVertex3f(W-6,28,D+.5f);
    glVertex3f(W-6,52,D+.5f);glVertex3f(W-40,52,D+.5f);
    glEnd();
    glColor3f(.85f,.75f,.55f);
    glBegin(GL_LINE_LOOP);
    glVertex3f(W-40,28,D+.8f);glVertex3f(W-6,28,D+.8f);
    glVertex3f(W-6,52,D+.8f);glVertex3f(W-40,52,D+.8f);
    glEnd();
    glBegin(GL_LINES);
    glVertex3f(W-23,28,D+.8f);glVertex3f(W-23,52,D+.8f);
    glVertex3f(W-40,40,D+.8f);glVertex3f(W-6,40,D+.8f);
    glEnd();
    glLineWidth(1.f);

    /* door frame */
    glColor3f(.35f,.22f,.10f);
    glBegin(GL_QUADS);
    glVertex3f(-18,0,D+.3f);glVertex3f(22,0,D+.3f);
    glVertex3f(22,46,D+.3f);glVertex3f(-18,46,D+.3f);
    glEnd();

    /* door */
    glPushMatrix();
    glTranslatef(-14.f,0.f,D+.6f);
    glRotatef(doorAng,0.f,1.f,0.f);
    glColor3f(.48f,.26f,.10f);
    glBegin(GL_QUADS);
    glVertex3f(0,0,0);glVertex3f(28,0,0);
    glVertex3f(28,44,0);glVertex3f(0,44,0);
    glEnd();
    /* panels */
    glColor3f(.38f,.20f,.08f);
    glBegin(GL_QUADS);
    glVertex3f(3,2,.4f);glVertex3f(25,2,.4f);
    glVertex3f(25,20,.4f);glVertex3f(3,20,.4f);
    glEnd();
    glBegin(GL_QUADS);
    glVertex3f(3,23,.4f);glVertex3f(25,23,.4f);
    glVertex3f(25,41,.4f);glVertex3f(3,41,.4f);
    glEnd();
    /* handle */
    glColor3f(1.f,.85f,.15f);
    glPushMatrix();glTranslatef(22,22,.8f);gBox(2,7,2);glPopMatrix();
    glPopMatrix();

    /* chimney */
    glColor3f(.55f,.45f,.35f);
    glPushMatrix();
    glTranslatef(-30,H+R*.6f,-20);
    gBox(14,R*.5f,12);
    glPopMatrix();

    /* chimney top */
    glColor3f(.45f,.35f,.28f);
    glPushMatrix();
    glTranslatef(-30,H+R*.6f+R*.25f,-20);
    gBox(18,5,16);
    glPopMatrix();
}

/* ── Car with proper wheels ──────────────────────────────── */
static void drawWheel(float spin)
{
    /* tyre */
    glColor3f(.10f,.10f,.10f);
    gCylinder(8.f,7.f,14);
    /* sidewall lighter ring */
    glColor3f(.22f,.22f,.22f);
    gCylinder(8.f,6.6f,14);
    /* hub */
    glColor3f(.62f,.62f,.66f);
    gCylinder(4.2f,7.2f,10);
    /* spokes */
    glColor3f(.55f,.55f,.58f);
    glPushMatrix();glRotatef(spin,0,1,0);
    for(int s=0;s<5;s++){
        glPushMatrix();glRotatef(s*72.f,0,1,0);
        gBox(1.5f,7.4f,1.5f);
        glPopMatrix();
    }
    glPopMatrix();
    /* centre bolt */
    glColor3f(.80f,.80f,.82f);
    gCylinder(1.8f,7.6f,8);
}

static void drawCar(float wheelSpin)
{
    /* lower body */
    glColor3f(.92f,.10f,.12f);
    glPushMatrix();glTranslatef(0,14,0);gBox(64,16,34);glPopMatrix();

    /* upper cabin */
    glColor3f(.98f,.22f,.24f);
    glPushMatrix();glTranslatef(4,29,0);gBox(36,14,28);glPopMatrix();

    /* front slope */
    glColor3f(.85f,.10f,.12f);
    glBegin(GL_QUADS);
    glVertex3f(22,22,-14);glVertex3f(22,22,14);
    glVertex3f(32,14,14);glVertex3f(32,14,-14);
    glEnd();

    /* rear slope */
    glBegin(GL_QUADS);
    glVertex3f(-32,14,-14);glVertex3f(-32,14,14);
    glVertex3f(-22,22,14);glVertex3f(-22,22,-14);
    glEnd();

    /* windshield */
    glColor3f(.25f,.65f,1.f);
    glBegin(GL_QUADS);
    glVertex3f(14,22,13.5f);glVertex3f(22,22,13.5f);
    glVertex3f(32,14,13.5f);glVertex3f(14,14,13.5f);
    glEnd();
    glBegin(GL_QUADS);
    glVertex3f(14,22,-13.5f);glVertex3f(32,14,-13.5f);
    glVertex3f(22,22,-13.5f);glVertex3f(14,14,-13.5f);
    glEnd();

    /* side windows */
    glColor3f(.22f,.62f,1.f);
    glBegin(GL_QUADS);
    glVertex3f(-18,22,14.2f);glVertex3f(16,22,14.2f);
    glVertex3f(16,28,14.2f);glVertex3f(-18,28,14.2f);
    glEnd();
    glBegin(GL_QUADS);
    glVertex3f(-18,22,-14.2f);glVertex3f(-18,28,-14.2f);
    glVertex3f(16,28,-14.2f);glVertex3f(16,22,-14.2f);
    glEnd();

    /* headlights */
    glColor3f(1.f,1.f,.90f);
    glPushMatrix();glTranslatef(32,14, 11);gBox(2,7,8);glPopMatrix();
    glPushMatrix();glTranslatef(32,14,-11);gBox(2,7,8);glPopMatrix();
    /* headlight glow */
    glColor3f(1.f,.95f,.60f);
    glPushMatrix();glTranslatef(33,14, 11);gBox(1,5,6);glPopMatrix();
    glPushMatrix();glTranslatef(33,14,-11);gBox(1,5,6);glPopMatrix();

    /* taillights */
    glColor3f(1.f,.05f,.05f);
    glPushMatrix();glTranslatef(-32,14, 11);gBox(2,7,8);glPopMatrix();
    glPushMatrix();glTranslatef(-32,14,-11);gBox(2,7,8);glPopMatrix();

    /* bumpers */
    glColor3f(.72f,.08f,.10f);
    glPushMatrix();glTranslatef( 33,8,0);gBox(3,8,30);glPopMatrix();
    glPushMatrix();glTranslatef(-33,8,0);gBox(3,8,30);glPopMatrix();

    /* wheels — axis along Z, so rotate 90 around X first */
    float wxArr[]={ 20.f, 20.f,-20.f,-20.f};
    float wzArr[]={ 17.f,-17.f, 17.f,-17.f};
    for(int i=0;i<4;i++){
        glPushMatrix();
        glTranslatef(wxArr[i],8.f,wzArr[i]);
        glRotatef(90.f,1,0,0);   /* stand wheel up */
        glRotatef(wheelSpin,0,0,1);
        drawWheel(wheelSpin);
        glPopMatrix();
    }
}

/* ── Tree ────────────────────────────────────────────────── */
static void drawTree(float x,float z,float scale)
{
    glPushMatrix();
    glTranslatef(x,0,z);
    glScalef(scale,scale,scale);

    /* trunk */
    glColor3f(.40f,.22f,.09f);
    glPushMatrix();glTranslatef(0,22,0);gCylinder(5.5f,44,8);glPopMatrix();

    /* three layers of foliage */
    struct { float y,r,dr,dg,db; } layers[]={
        {42,28,.10f,.54f,.20f},
        {58,22,.12f,.60f,.22f},
        {72,15,.14f,.66f,.25f},
    };
    for(int l=0;l<3;l++){
        glColor3f(layers[l].dr,layers[l].dg,layers[l].db);
        glPushMatrix();
        glTranslatef(0,layers[l].y,0);
        gCone(layers[l].r,layers[l].r*.95f,10);
        glPopMatrix();
    }
    glPopMatrix();
}

/* ── Road ────────────────────────────────────────────────── */
static void drawRoad()
{
    /* asphalt */
    glColor3f(.14f,.14f,.15f);
    glBegin(GL_QUADS);
    glVertex3f(-400,.15f,105);glVertex3f(400,.15f,105);
    glVertex3f(400,.15f,190);glVertex3f(-400,.15f,190);
    glEnd();
    /* white kerb lines */
    glColor3f(.60f,.60f,.62f);
    glBegin(GL_QUADS);
    glVertex3f(-400,.25f,105);glVertex3f(400,.25f,105);
    glVertex3f(400,.25f,110);glVertex3f(-400,.25f,110);
    glEnd();
    glBegin(GL_QUADS);
    glVertex3f(-400,.25f,185);glVertex3f(400,.25f,185);
    glVertex3f(400,.25f,190);glVertex3f(-400,.25f,190);
    glEnd();
    /* dashed centre line */
    glColor3f(1.f,1.f,.78f);
    glLineWidth(4.f);
    glBegin(GL_LINES);
    for(int i=-380;i<380;i+=60){
        glVertex3f((float)i,.35f,147.5f);
        glVertex3f((float)(i+30),.35f,147.5f);
    }
    glEnd();
    glLineWidth(1.f);
}

/* ── Z-buffer scene — sphere in front, cube behind ──────── */
static void drawZScene()
{
    /* SPHERE — closer to camera (z = +50) drawn FIRST */
    glPushMatrix();
    glTranslatef(-10,50,50);
    glColor3f(.12f,.62f,1.f);
    gSphere(44,20,20);
    glPopMatrix();

    /* CUBE — farther from camera (z = -20) drawn SECOND
       Without depth test: cube (drawn later) overwrites sphere → WRONG
       With depth test:    sphere stays visible             → CORRECT */
    glPushMatrix();
    glTranslatef(10,50,-20);
    glColor3f(1.f,.50f,.05f);
    gBox(96,96,96);
    glPopMatrix();
}

/* ── Sky stars (background ambience for final phase) ─────── */
static void drawStars(float t)
{
    glPointSize(2.f);
    glBegin(GL_POINTS);
    for(int i=0;i<120;i++){
        float s=(float)i*1.618f;
        float x=(sinf(s*7.3f))*380.f;
        float y=140.f+(cosf(s*5.1f))*100.f;
        float z=(sinf(s*3.7f))*380.f;
        /* twinkle */
        float tw=.6f+.4f*sinf(t*.003f+s);
        glColor3f(.8f*tw,.85f*tw,1.f*tw);
        glVertex3f(x,y,z);
    }
    glEnd();
    glPointSize(1.f);
}

/* ═══════════════════════════════════════════════════════════
   2D HELPERS
═══════════════════════════════════════════════════════════ */

static void enter2D()
{
    glViewport(0,0,WIN_WIDTH,WIN_HEIGHT);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();glLoadIdentity();
    gluOrtho2D(0,WIN_WIDTH,0,WIN_HEIGHT);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();glLoadIdentity();
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glPointSize(1.f);
    glLineWidth(1.f);
}
static void exit2D()
{
    glMatrixMode(GL_PROJECTION);glPopMatrix();
    glMatrixMode(GL_MODELVIEW); glPopMatrix();
}

static void enter3D(bool persp,
                    double l=-220,double r2=220,
                    double b2=-120,double top2=220)
{
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_SMOOTH);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();glLoadIdentity();
    if(persp)
        gluPerspective(58.0,(double)WIN_WIDTH/(double)WIN_HEIGHT,
                       1.0,6000.0);
    else
        glOrtho(l,r2,b2,top2,-4000.0,4000.0);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();glLoadIdentity();
}

static void enter3DHalf(bool persp,int vpx,int vpw)
{
    glViewport(vpx,0,vpw,WIN_HEIGHT);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_LIGHTING);
    glDisable(GL_CULL_FACE);
    glShadeModel(GL_SMOOTH);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();glLoadIdentity();
    if(persp)
        gluPerspective(58.0,(double)vpw/(double)WIN_HEIGHT,
                       1.0,6000.0);
    else
        glOrtho(-220,220,-120,220,-4000,4000);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();glLoadIdentity();
}

static void exit3D()
{
    glMatrixMode(GL_MODELVIEW); glPopMatrix();
    glMatrixMode(GL_PROJECTION);glPopMatrix();
    glViewport(0,0,WIN_WIDTH,WIN_HEIGHT);
    glDisable(GL_DEPTH_TEST);
    glMatrixMode(GL_MODELVIEW);glLoadIdentity();
}

/* ── Info panel with rounded feel ───────────────────────── */
static void infoPanel(int x,int y,int w,int h,
                      const float* border,
                      float br=.04f,float bg=.04f,float bb=.10f)
{
    glColor4f(br,bg,bb,.92f);
    glBegin(GL_QUADS);
    glVertex2i(x,y);glVertex2i(x+w,y);
    glVertex2i(x+w,y+h);glVertex2i(x,y+h);
    glEnd();
    if(border){
        glColor3fv(border);
        glLineWidth(2.f);
        glBegin(GL_LINE_LOOP);
        glVertex2i(x,y);glVertex2i(x+w,y);
        glVertex2i(x+w,y+h);glVertex2i(x,y+h);
        glEnd();
        glLineWidth(1.f);
    }
}

/* ── 4×4 matrix panel ───────────────────────────────────── */
static void drawMat4(int bx,int by,const char* title,
    float a0,float a1,float a2,float a3,
    float b0,float b1,float b2,float b3,
    float c0,float c1,float c2,float c3,
    float d0,float d1,float d2,float d3,
    const float* col)
{
    infoPanel(bx,by,378,178,col);
    drawText(bx+10,by+160,title,col,false);
    float g[3]={.84f,.84f,.90f};
    char row[80];
#define R(yy,v0,v1,v2,v3)\
    snprintf(row,sizeof(row),"[ %6.2f %6.2f %6.2f %6.2f ]",\
             (double)(v0),(double)(v1),(double)(v2),(double)(v3));\
    drawText(bx+10,by+yy,row,g,false);
    R(130,a0,a1,a2,a3)
    R(106,b0,b1,b2,b3)
    R(82, c0,c1,c2,c3)
    R(58, d0,d1,d2,d3)
#undef R
}

/* ── Animated arc ───────────────────────────────────────── */
static void drawArc2D(float cx,float cy,float r,
                      float startDeg,float endDeg,
                      const float* col,float lw=2.f)
{
    glColor3fv(col);
    glLineWidth(lw);
    glBegin(GL_LINE_STRIP);
    int n=48;
    for(int i=0;i<=n;i++){
        float a=lerp(startDeg,endDeg,(float)i/n)*(float)M_PI/180.f;
        glVertex2f(cx+cosf(a)*r,cy+sinf(a)*r);
    }
    glEnd();
    /* arrowhead */
    float a2=endDeg*(float)M_PI/180.f;
    float ax=cx+cosf(a2)*r,ay=cy+sinf(a2)*r;
    float ta=a2+(float)M_PI*.5f;
    glBegin(GL_TRIANGLES);
    glVertex2f(ax,ay);
    glVertex2f(ax+cosf(ta-.4f)*11,ay+sinf(ta-.4f)*11);
    glVertex2f(ax+cosf(ta+.4f)*11,ay+sinf(ta+.4f)*11);
    glEnd();
    glLineWidth(1.f);
}

/* ═══════════════════════════════════════════════════════════
   PHASE OVERLAYS
═══════════════════════════════════════════════════════════ */

static void overlayPhase1(float t)
{
    /* t = local time 0..20000 */
    float p   = t/20000.f;
    float seg = p*3.f;
    int   ax  = (int)seg; if(ax>2)ax=2;
    float aq  = fmodf(seg,1.f);
    float ang = aq*360.f;

    float red2[3]  ={1.f,.25f,.25f};
    float grn[3]   ={.22f,1.f,.35f};
    float amb[3]   ={1.f,.80f,.18f};
    float gray[3]  ={.65f,.65f,.70f};
    float white[3] ={1.f,1.f,1.f};

    const float* axCol[3]={red2,grn,amb};
    const char*  axName[]={"X","Y","Z"};
    const char*  axDesc[]={
        "X Axis  —  tilts the object forward and backward",
        "Y Axis  —  spins the object left and right",
        "Z Axis  —  rolls the object in the screen plane"
    };

    /* right-side panel */
    infoPanel(WIN_WIDTH-410,110,390,430,COL_SCENE5);

    drawText(WIN_WIDTH-400,524,"3D TRANSFORMATIONS",COL_SCENE5,false);
    drawText(WIN_WIDTH-400,504,"Matrices grow  3×3  →  4×4",gray,false);
    drawText(WIN_WIDTH-400,484,"One extra dimension = Z depth",gray,false);

    /* axis selector */
    for(int i=0;i<3;i++){
        float yp=452.f-i*32.f;
        bool  act=(i==ax);
        if(act){
            glColor4f(axCol[i][0]*.25f,axCol[i][1]*.25f,
                      axCol[i][2]*.25f,.9f);
            glBegin(GL_QUADS);
            glVertex2i(WIN_WIDTH-400,(int)yp-2);
            glVertex2i(WIN_WIDTH-20,(int)yp-2);
            glVertex2i(WIN_WIDTH-20,(int)yp+22);
            glVertex2i(WIN_WIDTH-400,(int)yp+22);
            glEnd();
            glColor3fv(axCol[i]);
            glLineWidth(2.f);
            glBegin(GL_LINE_LOOP);
            glVertex2i(WIN_WIDTH-400,(int)yp-2);
            glVertex2i(WIN_WIDTH-20,(int)yp-2);
            glVertex2i(WIN_WIDTH-20,(int)yp+22);
            glVertex2i(WIN_WIDTH-400,(int)yp+22);
            glEnd();
            glLineWidth(1.f);
        }
        char lb[32];
        snprintf(lb,sizeof(lb),"  Rotate %s",axName[i]);
        drawText(WIN_WIDTH-396,(int)yp+2,lb,act?axCol[i]:gray,false);
    }

    /* angle arc diagram */
    float arcCx=WIN_WIDTH-215.f, arcCy=295.f, arcR=55.f;
    glColor4f(.08f,.08f,.15f,.8f);
    glBegin(GL_QUADS);
    glVertex2f(arcCx-75,arcCy-75);glVertex2f(arcCx+75,arcCy-75);
    glVertex2f(arcCx+75,arcCy+75);glVertex2f(arcCx-75,arcCy+75);
    glEnd();
    /* grey reference circle */
    glColor3f(.28f,.28f,.38f);
    glLineWidth(1.f);
    glBegin(GL_LINE_LOOP);
    for(int i=0;i<36;i++){
        float a=i*(float)M_PI*2.f/36.f;
        glVertex2f(arcCx+cosf(a)*arcR,arcCy+sinf(a)*arcR);
    }
    glEnd();
    /* coloured sweep */
    if(ang>1.f)
        drawArc2D(arcCx,arcCy,arcR,0,ang,axCol[ax],3.f);
    /* angle text */
    char astr[24]; snprintf(astr,sizeof(astr),"%.0f°",ang);
    drawText((int)(arcCx-12),(int)(arcCy-8),astr,axCol[ax],false);

    /* 4×4 matrix */
    float c=cosf(aq*2.f*(float)M_PI);
    float s=sinf(aq*2.f*(float)M_PI);
    if(ax==0)
        drawMat4(WIN_WIDTH-410,110,"  Rx  —  Rotation around X axis",
            1,0,0,0, 0,c,-s,0, 0,s,c,0, 0,0,0,1,red2);
    else if(ax==1)
        drawMat4(WIN_WIDTH-410,110,"  Ry  —  Rotation around Y axis",
            c,0,s,0, 0,1,0,0, -s,0,c,0, 0,0,0,1,grn);
    else
        drawMat4(WIN_WIDTH-410,110,"  Rz  —  Rotation around Z axis",
            c,-s,0,0, s,c,0,0, 0,0,1,0, 0,0,0,1,amb);

    /* bottom description */
    infoPanel(18,52,WIN_WIDTH-440,72,nullptr);
    drawText(28,110,axDesc[ax],axCol[ax],false);
    drawText(28,88,
        "Multiply the 4×4 matrix by every vertex coordinate"
        " → object moves without recomputing geometry.",white,false);
    drawText(28,66,
        "Chain transforms: T × R × S  applied in one matrix multiplication.",
        gray,false);
}

static void overlayPhase2(float t)
{
    float gray[3] ={.65f,.65f,.70f};
    float white[3]={1.f,1.f,1.f};

    /* divider */
    glColor4f(.35f,.35f,.55f,.8f);
    glLineWidth(2.f);
    glBegin(GL_LINES);
    glVertex2i(WIN_WIDTH/2,50);
    glVertex2i(WIN_WIDTH/2,WIN_HEIGHT-65);
    glEnd();
    glLineWidth(1.f);

    /* left panel */
    infoPanel(WIN_WIDTH/4-155,WIN_HEIGHT-162,310,92,COL_SCENE5);
    drawText(WIN_WIDTH/4-135,WIN_HEIGHT-96,"ORTHOGRAPHIC",COL_SCENE5,false);
    drawText(WIN_WIDTH/4-148,WIN_HEIGHT-118,
             "Parallel lines stay parallel",gray,false);
    drawText(WIN_WIDTH/4-130,WIN_HEIGHT-138,
             "Distances are preserved",gray,false);
    drawText(WIN_WIDTH/4-110,WIN_HEIGHT-156,
             "CAD / Engineering",white,false);

    /* right panel */
    infoPanel(3*WIN_WIDTH/4-155,WIN_HEIGHT-162,310,92,COL_SCENE5);
    drawText(3*WIN_WIDTH/4-112,WIN_HEIGHT-96,"PERSPECTIVE",COL_SCENE5,false);
    drawText(3*WIN_WIDTH/4-138,WIN_HEIGHT-118,
             "Far objects appear smaller",gray,false);
    drawText(3*WIN_WIDTH/4-148,WIN_HEIGHT-138,
             "Lines converge to vanishing point",gray,false);
    drawText(3*WIN_WIDTH/4-98,WIN_HEIGHT-156,
             "Games / Films",white,false);

    /* bottom explanation */
    infoPanel(18,50,WIN_WIDTH-36,68,nullptr);
    drawText(28,104,
        "ORTHOGRAPHIC: project by dropping Z  →  no perspective distortion."
        "  glOrtho() sets left/right/bottom/top/near/far planes.",
        white,false);
    drawText(28,80,
        "PERSPECTIVE: divide X,Y by Z depth  →  far = smaller."
        "  gluPerspective(fov, aspect, near, far) creates the frustum.",
        gray,false);

    (void)t;
}

static void overlayPhase3(float t)
{
    float gray[3] ={.65f,.65f,.70f};
    float white[3]={1.f,1.f,1.f};
    float red2[3] ={1.f,.25f,.25f};
    float grn[3]  ={.18f,1.f,.35f};

    glColor4f(.35f,.35f,.55f,.8f);
    glLineWidth(2.f);
    glBegin(GL_LINES);
    glVertex2i(WIN_WIDTH/2,50);
    glVertex2i(WIN_WIDTH/2,WIN_HEIGHT-65);
    glEnd();
    glLineWidth(1.f);

    /* left — NO depth */
    infoPanel(WIN_WIDTH/4-165,WIN_HEIGHT-172,330,102,red2,
              .18f,.03f,.03f);
    drawText(WIN_WIDTH/4-148,WIN_HEIGHT-95,"NO DEPTH TEST",red2,false);
    drawText(WIN_WIDTH/4-158,WIN_HEIGHT-118,
             "Draw order decides visibility",gray,false);
    drawText(WIN_WIDTH/4-152,WIN_HEIGHT-140,
             "Cube drawn AFTER sphere",gray,false);
    drawText(WIN_WIDTH/4-155,WIN_HEIGHT-160,
             "→ cube wrongly covers sphere",red2,false);

    /* right — WITH depth */
    infoPanel(3*WIN_WIDTH/4-165,WIN_HEIGHT-172,330,102,grn,
              .03f,.18f,.03f);
    drawText(3*WIN_WIDTH/4-110,WIN_HEIGHT-95,"Z-BUFFER ON",grn,false);
    drawText(3*WIN_WIDTH/4-155,WIN_HEIGHT-118,
             "Same draw order, depth tested",gray,false);
    drawText(3*WIN_WIDTH/4-148,WIN_HEIGHT-140,
             "GPU compares depth per pixel",gray,false);
    drawText(3*WIN_WIDTH/4-140,WIN_HEIGHT-160,
             "→ sphere stays in front",grn,false);

    /* bottom */
    infoPanel(18,50,WIN_WIDTH-36,78,nullptr);
    drawText(28,116,
        "Both panels draw in the SAME order: sphere first (front, z=+50),"
        " cube second (back, z=-20).",white,false);
    drawText(28,94,
        "WITHOUT depth test: later draw overwrites — cube covers sphere (WRONG).",
        red2,false);
    drawText(28,70,
        "WITH Z-buffer: glEnable(GL_DEPTH_TEST) — GPU tests depth per pixel."
        "  Closest surface always wins.  No sorting needed.",grn,false);

    (void)t;
}

static void overlayPhase4(float t)
{
    float gray[3] ={.65f,.65f,.70f};
    float white[3]={1.f,1.f,1.f};

    infoPanel(18,82,WIN_WIDTH-36,56,nullptr);
    drawText(28,126,
        "ANIMATION LOOP  —  all five concepts working simultaneously"
        " at 60 fps.",white,false);
    drawText(28,104,
        "Draw primitives  →  fill surfaces  →  apply transforms"
        "  →  clip to viewport  →  z-test  →  display.",gray,false);
    drawText(28,82,
        "Camera orbits scene.  Door opens (rotation).  "
        "Car drives (translation).  Trees (scale).  "
        "Z-buffer handles depth every frame.",gray,false);

    /* animated render-loop ticker */
    float local=t;
    const char* steps[]={"Clear","Transform","Project","Clip","Z-test","Display"};
    const float sc[6][3]={
        {1.f,.30f,.30f},{.40f,.90f,.40f},{.40f,.60f,1.f},
        {1.f,.80f,.20f},{1.f,.50f,.10f},{.70f,.40f,1.f}
    };
    int active=(int)(local/420.f)%6;
    int bx0=28,by0=54,bw=178,bh=26;
    for(int i=0;i<6;i++){
        bool act=(i==active);
        float br2=act?sc[i][0]*.35f:.06f;
        float bg2=act?sc[i][1]*.35f:.06f;
        float bb2=act?sc[i][2]*.35f:.06f;
        infoPanel(bx0+i*(bw+4),by0,bw,bh,
                  act?sc[i]:nullptr,br2,bg2,bb2);
        drawText(bx0+i*(bw+4)+8,by0+7,steps[i],
                 act?sc[i]:gray,false);
        if(i<5){
            glColor3f(.42f,.42f,.55f);
            glBegin(GL_TRIANGLES);
            int ax2=bx0+(i+1)*(bw+4)-6;
            glVertex2i(ax2,by0+13);
            glVertex2i(ax2-8,by0+5);
            glVertex2i(ax2-8,by0+21);
            glEnd();
        }
    }
}

/* ═══════════════════════════════════════════════════════════
   SCENE 5 MAIN
═══════════════════════════════════════════════════════════ */

void scene5(float t)
{
    /* ── clear ──────────────────────────────────────────── */
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

    /* dark background */
    enter2D();
    glColor3f(.04f,.04f,.10f);
    glBegin(GL_QUADS);
    glVertex2i(0,0);glVertex2i(WIN_WIDTH,0);
    glVertex2i(WIN_WIDTH,WIN_HEIGHT);glVertex2i(0,WIN_HEIGHT);
    glEnd();
    exit2D();

    /* ═══════════════════════════════════════════════════
       PHASE 1  0-20s  3D Transformations
    ═══════════════════════════════════════════════════ */
    if(t < 20000.f)
    {
        float local=t;
        float seg=(local/20000.f)*3.f;
        int   ax =(int)seg; if(ax>2)ax=2;
        float aq =fmodf(seg,1.f);
        float ang=aq*360.f;

        enter3D(true);
        gluLookAt(250,148,345, 0,35,0, 0,1,0);
        glEnable(GL_DEPTH_TEST);

        drawGround(380,28, .09f,.17f,.11f, .21f,.29f,.24f);
        drawAxes(108.f);

        glPushMatrix();
        if(ax==0)      glRotatef(ang,1,0,0);
        else if(ax==1) glRotatef(ang,0,1,0);
        else           glRotatef(ang,0,0,1);
        float sc=1.f+.06f*sinf(local*.0025f);
        glScalef(sc,sc,sc);
        drawHouse(0.f);
        glPopMatrix();

        exit3D();

        enter2D();
        drawHeading(20,WIN_HEIGHT-35,"Scene 5 — 3D Graphics & Animation");
        drawText(20,WIN_HEIGHT-55,
            "Member 5  |  3D Transforms . Projection . Z-Buffer . Animation",
            COL_SCENE5,false);
        overlayPhase1(local);
        exit2D();
    }

    /* ═══════════════════════════════════════════════════
       PHASE 2  20-45s  Projection
    ═══════════════════════════════════════════════════ */
    else if(t < 45000.f)
    {
        float local=t-20000.f;
        float spin =local*.018f;

        int hw=WIN_WIDTH/2;

        /* LEFT — orthographic */
        glClear(GL_DEPTH_BUFFER_BIT);
        enter3DHalf(false,0,hw);
        gluLookAt(220,115,300, 0,35,0, 0,1,0);
        glEnable(GL_DEPTH_TEST);
        drawGround(360,28, .09f,.17f,.11f, .21f,.29f,.24f);
        /* three cubes at different depths */
        glPushMatrix();glRotatef(spin,0,1,0);
        glColor3f(.55f,.18f,.92f);
        glPushMatrix();glTranslatef(-58,35,78);gBox(38,38,38);glPopMatrix();
        glColor3f(.70f,.30f,1.f);
        glPushMatrix();glTranslatef(0,35,0);gBox(38,38,38);glPopMatrix();
        glColor3f(.85f,.52f,1.f);
        glPushMatrix();glTranslatef(58,35,-78);gBox(38,38,38);glPopMatrix();
        drawAxes(72.f);
        glPopMatrix();
        exit3D();

        /* RIGHT — perspective */
        glClear(GL_DEPTH_BUFFER_BIT);
        enter3DHalf(true,hw,hw);
        gluLookAt(220,115,300, 0,35,0, 0,1,0);
        glEnable(GL_DEPTH_TEST);
        drawGround(360,28, .09f,.17f,.11f, .21f,.29f,.24f);
        glPushMatrix();glRotatef(spin,0,1,0);
        glColor3f(.55f,.18f,.92f);
        glPushMatrix();glTranslatef(-58,35,78);gBox(38,38,38);glPopMatrix();
        glColor3f(.70f,.30f,1.f);
        glPushMatrix();glTranslatef(0,35,0);gBox(38,38,38);glPopMatrix();
        glColor3f(.85f,.52f,1.f);
        glPushMatrix();glTranslatef(58,35,-78);gBox(38,38,38);glPopMatrix();
        drawAxes(72.f);
        glPopMatrix();
        exit3D();

        glViewport(0,0,WIN_WIDTH,WIN_HEIGHT);

        enter2D();
        drawHeading(20,WIN_HEIGHT-35,"Scene 5 — 3D Graphics & Animation");
        drawText(20,WIN_HEIGHT-55,
            "Member 5  |  3D Transforms . Projection . Z-Buffer . Animation",
            COL_SCENE5,false);
        overlayPhase2(local);
        exit2D();
    }

    /* ═══════════════════════════════════════════════════
       PHASE 3  45-68s  Z-Buffer
    ═══════════════════════════════════════════════════ */
    else if(t < 68000.f)
    {
        float local =t-45000.f;
        float wobble=sinf(local*.0008f)*25.f;
        int hw=WIN_WIDTH/2;

        /* LEFT — NO depth test
           Draw sphere FIRST (front), then cube (back).
           Without depth test: cube painted last overwrites sphere. */
        glClear(GL_DEPTH_BUFFER_BIT);
        enter3DHalf(true,0,hw);
        gluLookAt(wobble*.3f,130,310, 0,40,0, 0,1,0);
        glDisable(GL_DEPTH_TEST);
        drawGround(360,28, .09f,.17f,.11f, .21f,.29f,.24f);
        drawZScene();   /* sphere first, cube second */
        exit3D();

        /* RIGHT — WITH depth test
           Same draw order, depth test ON → correct result */
        glClear(GL_DEPTH_BUFFER_BIT);
        enter3DHalf(true,hw,hw);
        gluLookAt(wobble*.3f,130,310, 0,40,0, 0,1,0);
        glEnable(GL_DEPTH_TEST);
        drawGround(360,28, .09f,.17f,.11f, .21f,.29f,.24f);
        drawZScene();   /* same order, now correct */
        exit3D();

        glViewport(0,0,WIN_WIDTH,WIN_HEIGHT);

        enter2D();
        drawHeading(20,WIN_HEIGHT-35,"Scene 5 — 3D Graphics & Animation");
        drawText(20,WIN_HEIGHT-55,
            "Member 5  |  3D Transforms . Projection . Z-Buffer . Animation",
            COL_SCENE5,false);
        overlayPhase3(local);
        exit2D();
    }

    /* ═══════════════════════════════════════════════════
       PHASE 4  68-90s  Final World
    ═══════════════════════════════════════════════════ */
    else
    {
        float local   =t-68000.f;
        float camAngle=local*.00034f;
        float camR    =405.f;
        float camX    =sinf(camAngle)*camR;
        float camZ    =cosf(camAngle)*camR;

        enter3D(true);
        gluLookAt(camX,175,camZ, 0,34,24, 0,1,0);
        glEnable(GL_DEPTH_TEST);

        /* sky stars */
        glDisable(GL_DEPTH_TEST);
        drawStars(local);
        glEnable(GL_DEPTH_TEST);

        drawGround(400,28, .09f,.17f,.11f, .21f,.29f,.24f);
        drawRoad();

        /* trees */
        drawTree(-200,-118,1.00f);
        drawTree( 200,-128,1.10f);
        drawTree(-248,  68,.90f);
        drawTree( 248,  52,1.05f);
        drawTree(-160,-205,.82f);
        drawTree( 160,-198,.96f);
        drawTree(-310,-60,.78f);
        drawTree( 310,-50,.88f);

        /* house — door smoothly opens */
        float door=0.f;
        if(local>1000.f){
            float dp=(local-1000.f)/3500.f;
            if(dp>1.f)dp=1.f;
            door=-88.f*smoothstep(dp);
        }
        glPushMatrix();
        glTranslatef(0,0,-42);
        drawHouse(door);
        glPopMatrix();

        /* car — wheel spin tied to speed */
        float speed=.072f;
        float carX=-380.f+fmodf(local*speed,760.f);
        float wSpin=local*speed*11.f;
        glPushMatrix();
        /* lift car so wheels (radius 8) sit on ground */
        glTranslatef(carX,8.f,147.f);
        drawCar(wSpin);
        glPopMatrix();

        exit3D();

        enter2D();
        drawHeading(20,WIN_HEIGHT-35,"Scene 5 — 3D Graphics & Animation");
        drawText(20,WIN_HEIGHT-55,
            "Member 5  |  3D Transforms . Projection . Z-Buffer . Animation",
            COL_SCENE5,false);
        overlayPhase4(local);
        exit2D();
    }
}