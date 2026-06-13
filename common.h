#pragma once
#ifdef __APPLE__
#  include <GLUT/glut.h>
#else
#  include <GL/glut.h>
#endif
#include <cmath>
#include <cstdio>
#include <cstring>

/* ── Window ─────────────────────────────────────────────── */
static const int WIN_WIDTH  = 1280;
static const int WIN_HEIGHT = 720;

/* ── Scene colours ──────────────────────────────────────── */
static const float COL_SCENE1[3] = { 0.35f, 0.70f, 1.00f };   // blue
static const float COL_SCENE2[3] = { 0.20f, 0.85f, 0.45f };   // green
static const float COL_SCENE3[3] = { 1.00f, 0.72f, 0.10f };   // amber
static const float COL_SCENE4[3] = { 1.00f, 0.28f, 0.32f };   // red
static const float COL_SCENE5[3] = { 0.72f, 0.35f, 1.00f };   // purple
static const float COL_WHITE[3]  = { 1.00f, 1.00f, 1.00f };
static const float COL_GRAY[3]   = { 0.65f, 0.65f, 0.70f };

/* ── Timing ─────────────────────────────────────────────── */
// Each scene runs for SCENE_DUR ms; total ~10 min.
// INTRO=30 s, each scene=120 s, OUTRO=30 s
static const float INTRO_DUR  =  30000.0f;
static const float SCENE_DUR  = 120000.0f;
static const float SCENE5_DUR =   90000.0f;
static const float OUTRO_DUR  =  30000.0f;

/* ── Public helpers ─────────────────────────────────────── */
void drawText   (int x, int y, const char* str,
                 const float col[3], bool big);
void drawHeading(int x, int y, const char* str);
void drawChar   (int x, int y, char c, const float col[3]);

/* ── Scene entry points ─────────────────────────────────── */
void sceneIntro (float t);   // t in [0, INTRO_DUR)
void scene1     (float t);   // t in [0, SCENE_DUR)
void scene2     (float t);
void scene3     (float t);
void scene4     (float t);
void scene5     (float t);
void sceneOutro (float t);   // t in [0, OUTRO_DUR)