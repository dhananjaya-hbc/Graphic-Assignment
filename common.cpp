#include "common.h"

/* ── Tiny bitmap font via GLUT stroke ───────────────────── */
void drawText(int x, int y, const char* str,
              const float col[3], bool big)
{
    if (!str) return;
    glColor3fv(col);
    glRasterPos2i(x, y);
    void* font = big ? GLUT_BITMAP_HELVETICA_18
                     : GLUT_BITMAP_HELVETICA_12;
    for (const char* p = str; *p; ++p)
        glutBitmapCharacter(font, *p);
}

void drawHeading(int x, int y, const char* str)
{
    /* dark backing strip */
    int len = (int)strlen(str);
    glColor4f(0.04f, 0.04f, 0.10f, 0.85f);
    glBegin(GL_QUADS);
    glVertex2i(x - 6,       y - 4);
    glVertex2i(x + len*8+6, y - 4);
    glVertex2i(x + len*8+6, y + 16);
    glVertex2i(x - 6,       y + 16);
    glEnd();
    drawText(x, y, str, COL_WHITE, true);
}