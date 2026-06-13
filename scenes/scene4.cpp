/*  SCENE 4  |  Viewing & Clipping  |  0–120 s
    Sub-phases:
      0–30000   4.1 Window & Viewport (world zooms out, window/viewport appear)
      30000–60000  4.2 Window-to-Viewport mapping (point P maps, formula shown)
      60000–90000  4.3 Cohen-Sutherland (3 test lines, region codes, step-by-step)
      90000–120000 4.4 Liang-Barsky (parametric, t_enter/t_leave)
*/
#include "common.h"
#include <cmath>
#include <cstdio>
#include <cstring>

/* ── Region codes ──────────────────────────────────────────── */
enum { INSIDE=0,LEFT=1,RIGHT=2,BOTTOM=4,TOP=8 };

static int regionCode(float x,float y,
    float xmin,float xmax,float ymin,float ymax)
{
    int c=INSIDE;
    if(x<xmin) c|=LEFT;
    if(x>xmax) c|=RIGHT;
    if(y<ymin) c|=BOTTOM;
    if(y>ymax) c|=TOP;
    return c;
}

static int cohenSutherland(float x0,float y0,float x1,float y1,
    float xmin,float xmax,float ymin,float ymax,
    float*ox0,float*oy0,float*ox1,float*oy1)
{
    int c0=regionCode(x0,y0,xmin,xmax,ymin,ymax);
    int c1=regionCode(x1,y1,xmin,xmax,ymin,ymax);
    for(int iter=0;iter<20;iter++){
        if(!(c0|c1)){*ox0=x0;*oy0=y0;*ox1=x1;*oy1=y1;return 1;}
        if(c0&c1) return 0;
        int co=c0?c0:c1;
        float x=0,y=0;
        if(co&TOP)         {x=x0+(x1-x0)*(ymax-y0)/(y1-y0);y=ymax;}
        else if(co&BOTTOM) {x=x0+(x1-x0)*(ymin-y0)/(y1-y0);y=ymin;}
        else if(co&RIGHT)  {y=y0+(y1-y0)*(xmax-x0)/(x1-x0);x=xmax;}
        else               {y=y0+(y1-y0)*(xmin-x0)/(x1-x0);x=xmin;}
        if(co==c0){x0=x;y0=y;c0=regionCode(x0,y0,xmin,xmax,ymin,ymax);}
        else      {x1=x;y1=y;c1=regionCode(x1,y1,xmin,xmax,ymin,ymax);}
    }
    return 0;
}

static int liangBarsky(float x0,float y0,float x1,float y1,
    float xmin,float xmax,float ymin,float ymax,
    float*ox0,float*oy0,float*ox1,float*oy1)
{
    float dx=x1-x0,dy=y1-y0;
    float p[4]={-dx,dx,-dy,dy};
    float q[4]={x0-xmin,xmax-x0,y0-ymin,ymax-y0};
    float tE=0,tL=1;
    for(int i=0;i<4;i++){
        if(p[i]==0){if(q[i]<0)return 0;}
        else{
            float r=q[i]/p[i];
            if(p[i]<0){if(r>tL)return 0;if(r>tE)tE=r;}
            else       {if(r<tE)return 0;if(r<tL)tL=r;}
        }
    }
    *ox0=x0+tE*dx;*oy0=y0+tE*dy;
    *ox1=x0+tL*dx;*oy1=y0+tL*dy;
    return 1;
}

/* ── Window/Viewport rectangles ─────────────────────────────── */
static const float WX0=100,WX1=760,WY0=120,WY1=580;  /* window  */
static const float VX0=820,VX1=1230,VY0=160,VY1=540; /* viewport */

static void drawRect(float x0,float y0,float x1,float y1,
                     const float* col,float lw,bool stipple)
{
    glColor3fv(col);
    glLineWidth(lw);
    if(stipple){ glEnable(GL_LINE_STIPPLE); glLineStipple(2,0xF0F0); }
    glBegin(GL_LINE_LOOP);
    glVertex2f(x0,y0);glVertex2f(x1,y0);
    glVertex2f(x1,y1);glVertex2f(x0,y1);
    glEnd();
    if(stipple) glDisable(GL_LINE_STIPPLE);
    glLineWidth(1.f);
}

/* W→V mapping */
static void wToV(float wx,float wy,float*vx,float*vy){
    *vx=VX0+(wx-WX0)/(WX1-WX0)*(VX1-VX0);
    *vy=VY0+(wy-WY0)/(WY1-WY0)*(VY1-VY0);
}

/* Draw simple world (houses + tree) inside window */
static void drawWorld(float alpha)
{
    glColor4f(0.5f,0.75f,0.5f,alpha);
    /* ground */
    glBegin(GL_QUADS);
    glVertex2f(WX0,WY0); glVertex2f(WX1,WY0);
    glVertex2f(WX1,WY0+80); glVertex2f(WX0,WY0+80);
    glEnd();
    /* house 1 */
    glColor4f(0.9f,0.8f,0.6f,alpha);
    glBegin(GL_QUADS);
    glVertex2f(200,WY0+80); glVertex2f(340,WY0+80);
    glVertex2f(340,WY0+190); glVertex2f(200,WY0+190);
    glEnd();
    glColor4f(0.85f,0.25f,0.25f,alpha);
    glBegin(GL_TRIANGLES);
    glVertex2f(200,WY0+190); glVertex2f(340,WY0+190); glVertex2f(270,WY0+260);
    glEnd();
    /* house 2 */
    glColor4f(0.8f,0.85f,0.65f,alpha);
    glBegin(GL_QUADS);
    glVertex2f(450,WY0+80); glVertex2f(580,WY0+80);
    glVertex2f(580,WY0+170); glVertex2f(450,WY0+170);
    glEnd();
    glColor4f(0.75f,0.20f,0.20f,alpha);
    glBegin(GL_TRIANGLES);
    glVertex2f(450,WY0+170); glVertex2f(580,WY0+170); glVertex2f(515,WY0+230);
    glEnd();
    /* tree */
    glColor4f(0.38f,0.22f,0.1f,alpha);
    glBegin(GL_QUADS);
    glVertex2f(660,WY0+80); glVertex2f(675,WY0+80);
    glVertex2f(675,WY0+160); glVertex2f(660,WY0+160);
    glEnd();
    glColor4f(0.15f,0.6f,0.25f,alpha);
    glBegin(GL_TRIANGLES);
    glVertex2f(650,WY0+160); glVertex2f(685,WY0+160); glVertex2f(668,WY0+230);
    glEnd();
}

/* Draw region code labels */
static void drawRegionCodes(float xmin,float xmax,float ymin,float ymax)
{
    float gray[3]={0.55f,0.55f,0.60f};
    /* 9 regions */
    struct { float x,y; const char* code; } regions[]={
        {xmin-65,ymax+15,"1001"},{xmin+30,ymax+15,"1000"},{xmax+5,ymax+15,"1010"},
        {xmin-65,(ymin+ymax)/2,"0001"},{xmin+30,(ymin+ymax)/2,"0000"},{xmax+5,(ymin+ymax)/2,"0010"},
        {xmin-65,ymin-15,"0101"},{xmin+30,ymin-15,"0100"},{xmax+5,ymin-15,"0110"},
    };
    for(int i=0;i<9;i++)
        drawText((int)regions[i].x,(int)regions[i].y,regions[i].code,gray,false);
}

void scene4(float t)
{
    drawHeading(20, WIN_HEIGHT-35, "Scene 4 — Viewing & Clipping");
    drawText(20, WIN_HEIGHT-55,
             "Member 4  |  Window/Viewport  .  W→V Mapping  .  Cohen-Sutherland  .  Liang-Barsky",
             COL_SCENE4, false);

    float white[3]={1,1,1};
    float gray[3]={0.65f,0.65f,0.70f};
    float blue[3]={0.4f,0.6f,1.f};
    float orange[3]={1.f,0.6f,0.1f};
    float yellow[3]={1.f,1.f,0.25f};
    float green[3]={0.2f,1.f,0.4f};
    float pink[3]={1.f,0.3f,0.5f};
    float red[3]={1.f,0.2f,0.2f};

    /* ── 4.1  Window & Viewport  0–30 s ─────────────────── */
    if(t < 30000.f) {
        float p=t/30000.f;

        /* world fades in */
        float wa=p<0.3f?p/0.3f:1.f;
        drawWorld(wa);

        /* window rectangle (blue dashed) appears at p=0.4 */
        if(p>0.4f){
            float a2=(p-0.4f)/0.3f; if(a2>1) a2=1;
            glColor4f(blue[0],blue[1],blue[2],a2);
            glLineWidth(2.5f);
            glEnable(GL_LINE_STIPPLE); glLineStipple(2,0xF0F0);
            glBegin(GL_LINE_LOOP);
            glVertex2f(WX0,WY0);glVertex2f(WX1,WY0);
            glVertex2f(WX1,WY1);glVertex2f(WX0,WY1);
            glEnd();
            glDisable(GL_LINE_STIPPLE);
            glLineWidth(1.f);
            drawText((int)WX0,(int)WY1+8,"Window (World Space)",blue,false);
        }

        /* viewport (orange solid) appears at p=0.7 */
        if(p>0.7f){
            float a3=(p-0.7f)/0.3f; if(a3>1) a3=1;
            glColor4f(orange[0],orange[1],orange[2],a3);
            glLineWidth(2.5f);
            glBegin(GL_LINE_LOOP);
            glVertex2f(VX0,VY0);glVertex2f(VX1,VY0);
            glVertex2f(VX1,VY1);glVertex2f(VX0,VY1);
            glEnd();
            glLineWidth(1.f);
            drawText((int)VX0,(int)VY1+8,"Viewport (Screen Space)",orange,false);

            /* connecting arrow */
            glColor4f(0.8f,0.8f,0.8f,a3);
            glLineWidth(2.f);
            glBegin(GL_LINES);
            glVertex2f((WX0+WX1)/2,WY1);
            glVertex2f((VX0+VX1)/2,VY1+20);
            glEnd();
            glLineWidth(1.f);
        }

        drawText(20,80,
            "Window = region of world to display. Viewport = region of screen to fill. Completely independent.",
            white,false);
    }

    /* ── 4.2  Window→Viewport Mapping  30–60 s ──────────── */
    else if(t < 60000.f) {
        float p=(t-30000.f)/30000.f;

        drawWorld(0.5f);
        drawRect(WX0,WY0,WX1,WY1,blue,2.f,true);
        drawRect(VX0,VY0,VX1,VY1,orange,2.f,false);
        drawText((int)WX0,(int)WY1+8,"Window",blue,false);
        drawText((int)VX0,(int)VY1+8,"Viewport",orange,false);

        /* animated point P */
        float px=WX0+50+(WX1-WX0-100)*fmodf(p*0.8f,1.f);
        float py=WY0+50+(WY1-WY0-100)*0.5f;
        float vpx,vpy; wToV(px,py,&vpx,&vpy);

        /* P in window */
        glColor3fv(yellow);
        glPointSize(10.f);
        glBegin(GL_POINTS); glVertex2f(px,py); glEnd();
        glPointSize(1.f);
        drawText((int)px+6,(int)py+6,"P",yellow,false);

        /* mapping arrow */
        if(p>0.1f){
            glColor3f(0.8f,0.8f,0.4f);
            glLineWidth(2.f);
            glEnable(GL_LINE_STIPPLE);glLineStipple(2,0xEEEE);
            glBegin(GL_LINES);
            glVertex2f(px,py); glVertex2f(vpx,vpy);
            glEnd();
            glDisable(GL_LINE_STIPPLE);
            glLineWidth(1.f);

            glColor3fv(green);
            glPointSize(10.f);
            glBegin(GL_POINTS); glVertex2f(vpx,vpy); glEnd();
            glPointSize(1.f);
            drawText((int)vpx+6,(int)vpy+6,"P'",green,false);
        }

        /* formula panel */
        int fpx=800,fpy=80;
        glColor4f(0.05f,0.05f,0.08f,0.9f);
        glBegin(GL_QUADS);
        glVertex2i(fpx,fpy);glVertex2i(fpx+420,fpy);
        glVertex2i(fpx+420,fpy+110);glVertex2i(fpx,fpy+110);
        glEnd();
        glColor3fv(COL_SCENE4);
        glBegin(GL_LINE_LOOP);
        glVertex2i(fpx,fpy);glVertex2i(fpx+420,fpy);
        glVertex2i(fpx+420,fpy+110);glVertex2i(fpx,fpy+110);
        glEnd();
        drawText(fpx+8,fpy+90,"Window → Viewport Mapping:",COL_SCENE4,false);
        char buf[128];
        snprintf(buf,sizeof(buf),"Vx = (Px-Wxmin)/(Wxmax-Wxmin)*(Vxmax-Vxmin)+Vxmin");
        drawText(fpx+8,fpy+65,buf,white,false);
        snprintf(buf,sizeof(buf),"Px=%.0f  → Vx=%.0f",px,vpx);
        drawText(fpx+8,fpy+40,buf,yellow,false);
        snprintf(buf,sizeof(buf),"Py=%.0f  → Vy=%.0f",py,vpy);
        drawText(fpx+8,fpy+16,buf,yellow,false);

        drawText(20,80,
            "W→V Mapping: proportional scaling. Same fraction of window becomes same fraction of viewport.",
            white,false);
    }

    /* ── 4.3  Cohen-Sutherland  60–90 s ─────────────────── */
    else if(t < 90000.f) {
        float p=(t-60000.f)/30000.f;

        /* clipping rect */
        float cxmin=200,cxmax=700,cymin=150,cymax=530;
        drawRect(cxmin,cymin,cxmax,cymax,blue,2.5f,false);
        drawText((int)cxmin,(int)cymax+8,"Clip Window",blue,false);
        drawRegionCodes(cxmin,cxmax,cymin,cymax);

        /* three test lines */
        struct Line { float x0,y0,x1,y1; const char* label; } lines[]={
            {250,300,600,450,"Trivially ACCEPTED (both 0000)"},
            {50,50,150,80,  "Trivially REJECTED (share bit)"},
            {100,400,900,300,"CLIPPED — one endpoint outside"},
        };

        int show=(int)(p*4);
        if(show>3) show=3;

        for(int i=0;i<show;i++){
            auto& L=lines[i];
            int c0=regionCode(L.x0,L.y0,cxmin,cxmax,cymin,cymax);
            int c1=regionCode(L.x1,L.y1,cxmin,cxmax,cymin,cymax);

            /* draw full line dim */
            glColor3f(0.5f,0.5f,0.2f);
            glBegin(GL_LINES);
            glVertex2f(L.x0,L.y0); glVertex2f(L.x1,L.y1);
            glEnd();

            if(i==0){
                /* accepted */
                glColor3fv(green);
                glLineWidth(3.f);
                glBegin(GL_LINES);
                glVertex2f(L.x0,L.y0); glVertex2f(L.x1,L.y1);
                glEnd();
                glLineWidth(1.f);
            } else if(i==1){
                /* rejected — big X */
                glColor3fv(red);
                float mx=(L.x0+L.x1)/2,my=(L.y0+L.y1)/2;
                glLineWidth(3.f);
                glBegin(GL_LINES);
                glVertex2f(mx-12,my-12);glVertex2f(mx+12,my+12);
                glVertex2f(mx+12,my-12);glVertex2f(mx-12,my+12);
                glEnd();
                glLineWidth(1.f);
            } else if(i==2){
                /* clipped */
                float cx2,cy2,cx3,cy3;
                if(cohenSutherland(L.x0,L.y0,L.x1,L.y1,
                                   cxmin,cxmax,cymin,cymax,
                                   &cx2,&cy2,&cx3,&cy3)){
                    glColor3fv(green);
                    glLineWidth(3.f);
                    glBegin(GL_LINES);
                    glVertex2f(cx2,cy2); glVertex2f(cx3,cy3);
                    glEnd();
                    glLineWidth(1.f);
                    /* intersection marks */
                    glColor3fv(yellow);
                    glPointSize(8.f);
                    glBegin(GL_POINTS);
                    glVertex2f(cx2,cy2); glVertex2f(cx3,cy3);
                    glEnd();
                    glPointSize(1.f);
                }
            }

            /* region codes at endpoints */
            auto codeStr=[](int c,char* b){
                b[0]='0'+(c>>3&1);b[1]='0'+(c>>2&1);
                b[2]='0'+(c>>1&1);b[3]='0'+(c&1);b[4]=0;
            };
            char b0[8],b1[8];
            codeStr(c0,b0); codeStr(c1,b1);
            glColor3fv(yellow);
            glPointSize(6.f);
            glBegin(GL_POINTS);
            glVertex2f(L.x0,L.y0); glVertex2f(L.x1,L.y1);
            glEnd();
            glPointSize(1.f);
            drawText((int)L.x0+4,(int)L.y0+4,b0,yellow,false);
            drawText((int)L.x1+4,(int)L.y1+4,b1,yellow,false);

            /* label */
            const float* lc=(i==0)?green:(i==1)?red:COL_SCENE4;
            drawText(20,80-i*22,L.label,lc,false);
        }

        /* algorithm box */
        int apx=730,apy=260;
        glColor4f(0.05f,0.05f,0.08f,0.88f);
        glBegin(GL_QUADS);
        glVertex2i(apx,apy);glVertex2i(apx+500,apy);
        glVertex2i(apx+500,apy+250);glVertex2i(apx,apy+250);
        glEnd();
        glColor3fv(COL_SCENE4);
        glBegin(GL_LINE_LOOP);
        glVertex2i(apx,apy);glVertex2i(apx+500,apy);
        glVertex2i(apx+500,apy+250);glVertex2i(apx,apy+250);
        glEnd();
        drawText(apx+8,apy+230,"Cohen-Sutherland Algorithm",COL_SCENE4,false);
        drawText(apx+8,apy+200,"1. Assign 4-bit code to each endpoint",gray,false);
        drawText(apx+8,apy+175,"   0001=left 0010=right 0100=below 1000=above",gray,false);
        drawText(apx+8,apy+150,"2. Both 0000 → trivially ACCEPT",green,false);
        drawText(apx+8,apy+125,"3. Codes share set bit → trivially REJECT",red,false);
        drawText(apx+8,apy+100,"4. Else: find intersection with boundary",white,false);
        drawText(apx+8,apy+75, "   clip endpoint to intersection",white,false);
        drawText(apx+8,apy+50, "5. Repeat until ACCEPT or REJECT",white,false);
    }

    /* ── 4.4  Liang-Barsky  90–120 s ────────────────────── */
    else {
        float p=(t-90000.f)/30000.f;

        float cxmin=180,cxmax=680,cymin=150,cymax=520;
        drawRect(cxmin,cymin,cxmax,cymax,blue,2.5f,false);
        drawText((int)cxmin,(int)cymax+8,"Clip Window",blue,false);

        /* animated parametric line */
        float lx0=cxmin-100+sinf(p*3.14159f)*60;
        float ly0=cymin+50+cosf(p*2.1f)*80;
        float lx1=cxmax+80+sinf(p*2.3f)*50;
        float ly1=cymax-50+sinf(p*1.7f)*70;

        /* full line dim */
        glColor3f(0.5f,0.5f,0.2f);
        glLineWidth(1.5f);
        glBegin(GL_LINES);
        glVertex2f(lx0,ly0); glVertex2f(lx1,ly1);
        glEnd();
        glLineWidth(1.f);

        /* parametric markers */
        glColor3fv(yellow);
        glPointSize(8.f);
        glBegin(GL_POINTS);
        glVertex2f(lx0,ly0); glVertex2f(lx1,ly1);
        glEnd();
        glPointSize(1.f);
        drawText((int)lx0-26,(int)ly0-16,"P0 (t=0)",yellow,false);
        drawText((int)lx1+4,(int)ly1+4,  "P1 (t=1)",yellow,false);

        /* Liang-Barsky result */
        float ox0,oy0,ox1,oy1;
        int ok=liangBarsky(lx0,ly0,lx1,ly1,
                           cxmin,cxmax,cymin,cymax,
                           &ox0,&oy0,&ox1,&oy1);

        if(ok){
            float tE=sqrtf((ox0-lx0)*(ox0-lx0)+(oy0-ly0)*(oy0-ly0))/
                     sqrtf((lx1-lx0)*(lx1-lx0)+(ly1-ly0)*(ly1-ly0));
            float tL=sqrtf((ox1-lx0)*(ox1-lx0)+(oy1-ly0)*(oy1-ly0))/
                     sqrtf((lx1-lx0)*(lx1-lx0)+(ly1-ly0)*(ly1-ly0));

            /* t_enter highlight */
            glColor3f(1.f,0.5f,0.1f);
            glPointSize(10.f);
            glBegin(GL_POINTS); glVertex2f(ox0,oy0); glEnd();
            glPointSize(1.f);
            char buf[64]; snprintf(buf,sizeof(buf),"t_enter=%.2f",tE);
            drawText((int)ox0+6,(int)oy0+6,buf,orange,false);

            /* t_leave highlight */
            glColor3f(0.2f,1.f,0.4f);
            glPointSize(10.f);
            glBegin(GL_POINTS); glVertex2f(ox1,oy1); glEnd();
            glPointSize(1.f);
            snprintf(buf,sizeof(buf),"t_leave=%.2f",tL);
            drawText((int)ox1+6,(int)oy1+6,buf,green,false);

            /* valid range bar on line */
            glColor3fv(green);
            glLineWidth(4.f);
            glBegin(GL_LINES);
            glVertex2f(ox0,oy0); glVertex2f(ox1,oy1);
            glEnd();
            glLineWidth(1.f);

            float* oc=(float*)orange;(void)oc;
        }

        /* formula panel */
        int fpx=700,fpy=80;
        glColor4f(0.05f,0.05f,0.08f,0.9f);
        glBegin(GL_QUADS);
        glVertex2i(fpx,fpy);glVertex2i(fpx+550,fpy);
        glVertex2i(fpx+550,fpy+220);glVertex2i(fpx,fpy+220);
        glEnd();
        glColor3fv(pink);
        glBegin(GL_LINE_LOOP);
        glVertex2i(fpx,fpy);glVertex2i(fpx+550,fpy);
        glVertex2i(fpx+550,fpy+220);glVertex2i(fpx,fpy+220);
        glEnd();
        drawText(fpx+8,fpy+200,"Liang-Barsky Algorithm",pink,false);
        drawText(fpx+8,fpy+175,"P(t) = P0 + t*(P1-P0),  t ∈ [0,1]",white,false);
        drawText(fpx+8,fpy+150,"Solve 4 inequalities (one per boundary):",gray,false);
        drawText(fpx+8,fpy+125,"  p[i]*t ≤ q[i]  where p,q depend on dx,dy",gray,false);
        drawText(fpx+8,fpy+100,"If p[i]<0: t_enter = max(t_enter, q[i]/p[i])",white,false);
        drawText(fpx+8,fpy+75, "If p[i]>0: t_leave = min(t_leave, q[i]/p[i])",white,false);
        drawText(fpx+8,fpy+50, "t_enter < t_leave → visible segment",green,false);
        drawText(fpx+8,fpy+25, "Advantage: fewer intersections than C-S",pink,false);

        /* comparison */
        drawText(20,80,"Cohen-Sutherland: geometry-based outcode. Liang-Barsky: parametric — fewer intersection calculations.",white,false);
    }
}