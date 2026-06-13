#include "common.h"

static const float house[10] = {
    0, 0, 60, 0, 60, 40, 30, 70, 0, 40
};

static void drawHouseShape(const float* pts, const float* color) {
    int i;
    glColor3fv(color);
    glLineWidth(2.5f);
    glBegin(GL_LINE_LOOP);
    for (i = 0; i < 5; i++)
        glVertex2f(pts[i*2], pts[i*2+1]);
    glEnd();
    glLineWidth(1.0f);
}

static void transformHouse(float* out, const float* in,
    float m00, float m01, float m02,
    float m10, float m11, float m12) {
    int i;
    for (i = 0; i < 5; i++) {
        float x = in[i*2], y = in[i*2+1];
        out[i*2]   = m00*x + m01*y + m02;
        out[i*2+1] = m10*x + m11*y + m12;
    }
}

void scene3(float t) {
    drawHeading(20, WIN_HEIGHT - 35, "Scene 3 - 2D Transformations");
    drawText(20, WIN_HEIGHT - 55,
             "Member 3  |  Translate . Rotate . Scale . Reflect . Shear",
             COL_SCENE3, false);

    float phase = fmodf(t, 11000.0f);
    float cx = 640.0f, cy = 360.0f;
    float result[10];

    glColor3f(0.4f, 0.4f, 0.5f);
    glBegin(GL_LINES);
    glVertex2f(cx - 250, cy); glVertex2f(cx + 250, cy);
    glVertex2f(cx, cy - 200); glVertex2f(cx, cy + 200);
    glEnd();

    float offx = cx - 30.0f, offy = cy - 35.0f;

    if (phase < 2200.0f) {
        float tx = (float)sin(phase * 0.003) * 120.0f;
        transformHouse(result, house, 1,0,tx+offx, 0,1,offy);
        drawHouseShape(result, COL_SCENE3);
        drawText((int)cx - 80, (int)cy + 180, "Translation T(tx,ty)", COL_SCENE3, false);
    }
    else if (phase < 4400.0f) {
        float a = (phase - 2200.0f) * 0.001f;
        float c = (float)cos(a), s = (float)sin(a);
        transformHouse(result, house, c,-s,offx, s,c,offy);
        drawHouseShape(result, COL_SCENE3);
        drawText((int)cx - 80, (int)cy + 180, "Rotation R(theta)", COL_SCENE3, false);
    }
    else if (phase < 6600.0f) {
        float s = 1.0f + 0.5f * (float)sin((phase-4400.0f) * 0.003);
        transformHouse(result, house, s,0,offx, 0,s,offy);
        drawHouseShape(result, COL_SCENE3);
        drawText((int)cx - 80, (int)cy + 180, "Scaling S(sx,sy)", COL_SCENE3, false);
    }
    else if (phase < 8800.0f) {
        transformHouse(result, house, 1,0,offx, 0,-1,cy);
        drawHouseShape(result, COL_SCENE3);
        float ghost[10];
        transformHouse(ghost, house, 1,0,offx, 0,1,offy);
        float dim[3] = {0.3f, 0.3f, 0.3f};
        drawHouseShape(ghost, dim);
        glEnable(GL_LINE_STIPPLE);
        glLineStipple(2, 0xAAAA);
        glColor3f(0.6f, 0.6f, 0.6f);
        glBegin(GL_LINES);
        glVertex2f(cx - 200, cy); glVertex2f(cx + 200, cy);
        glEnd();
        glDisable(GL_LINE_STIPPLE);
        drawText((int)cx - 80, (int)cy + 180, "Reflection across X-axis", COL_SCENE3, false);
    }
    else {
        float shx = 0.6f * (float)sin((phase - 8800.0f) * 0.003);
        transformHouse(result, house, 1,shx,offx, 0,1,offy);
        drawHouseShape(result, COL_SCENE3);
        drawText((int)cx - 80, (int)cy + 180, "Shearing (shx)", COL_SCENE3, false);
    }
}