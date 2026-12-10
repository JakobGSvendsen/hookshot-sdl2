// Hookshot for TrimUI Brick Pro (stock firmware), SDL2. Right stick moves the paddle.
// Physics ported from the original Flash game's ActionScript (30 steps/s, field 300x200, depth 75).
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define LW 1024
#define LH 768
#define FW 150.f
#define FH 100.f
#define PW2 30.f
#define PH2 20.f
#define BR 15.f
#define DEP 75.f
#define S 3.2f
static SDL_Renderer *rd;
static const float cx = LW / 2, cy = LH / 2 + 20;
static const float LS[10] = {17,14,11,9,7,5,3.5f,2.75f,2,1}, LV[10] = {2,2.33f,2.66f,3,3.33f,3.66f,4,4.33f,4.66f,6}, LC[10] = {25,22.5f,20,17.5f,15,12.5f,10,10,10,10};
static float sc(float z) { return 1.f - (2.f / (float)M_PI) * atanf(z / 31.066f); }
static float cl(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static void col(int r, int g, int b, int a) { SDL_SetRenderDrawColor(rd, r, g, b, a); }
static void frect(float x, float y, float w, float h) { SDL_Rect f = {(int)x, (int)y, (int)w, (int)h}; SDL_RenderFillRect(rd, &f); }
static void srect(float x, float y, float w, float h, int t) { frect(x, y, w, t); frect(x, y + h - t, w, t); frect(x, y, t, h); frect(x + w - t, y, t, h); }
static void disc(float x, float y, float r) { int ri = (int)r; for (int j = -ri; j <= ri; j++) { int w = (int)sqrtf((float)(ri * ri - j * j)); SDL_RenderDrawLine(rd, (int)x - w, (int)y + j, (int)x + w, (int)y + j); } }
static int classic = 0, sway = 0, btnLook = 4, btnCam = 5;   // look: modern or classic; sway: optional 3D camera (modern look only)
static float vpx = 0, vpy = 0;                               // far-end shift for the 3D camera; zero when it is off
static float PX(float x, float s) { return cx + x * S * s + vpx * (1 - s); }
static float PY(float y, float s) { return cy + y * S * s + vpy * (1 - s); }
static void box(float z, int t) { float s = sc(z); srect(PX(-FW, s), PY(-FH, s), 2 * FW * S * s, 2 * FH * S * s, t); }
static void saveOpts(void) { FILE *f = fopen("settings.txt", "w"); if (f) { fprintf(f, "%d %d", classic, sway); fclose(f); } }

static const char *CH = "0123456789ABCDEGHILMNOPRSTUVWY :";
static const unsigned char GL[32][5] = {{7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},{7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7},
 {2,5,7,5,5},{6,5,6,5,6},{7,4,4,4,7},{6,5,5,5,6},{7,4,7,4,7},{7,4,5,5,7},{5,5,7,5,5},{7,2,2,2,7},{4,4,4,4,7},{5,7,7,5,5},{6,5,5,5,5},{7,5,5,5,7},{7,5,7,4,4},
 {6,5,6,5,5},{7,4,7,1,7},{7,2,2,2,2},{5,5,5,5,7},{5,5,5,5,2},{5,5,7,7,5},{5,5,2,2,2},{0,0,0,0,0},{0,2,0,2,0}};
static void text(const char *s, int x, int y, int z, int center) {
  int n = (int)strlen(s); if (center) x -= (n * 4 * z - z) / 2;
  for (int i = 0; i < n; i++) { const char *p = strchr(CH, s[i]); int g = p ? (int)(p - CH) : 30;
    for (int r = 0; r < 5; r++) for (int c = 0; c < 3; c++) if (GL[g][r] & (4 >> c)) frect(x + (i * 4 + c) * z, y + r * z, z, z); }
}

typedef struct { float x, y, vx, vy, tx, ty; } Pad;
static Pad me, cpu;
static struct { float x, y, z, vx, vy, vz, cx, cy, ang; } b;
static struct { float mx, my, cx, cy, bx, by, bz; } p0;
#define NH 14
static float hist[NH][3]; static int nh = 0;
static float flz = 0, flt = 9;
// paddle corner lights: who 0 = player, 1 = computer; q 0 UL, 1 UR, 2 BL, 3 BR, 4 centre (rule from the original: 7 / 5 unit dead zone)
static struct { int q, age; } pf[2] = {{-1, 99}, {-1, 99}};
static int quadOf(float dx, float dy) { if (dx < -7) return dy < 0 ? 0 : 2; if (dx > 7) return dy < 0 ? 1 : 3; if (dy < -5) return dx < 0 ? 0 : 1; if (dy > 5) return dx < 0 ? 2 : 3; return 4; }
static void lightPad(int who, Pad *p) { pf[who].q = quadOf(b.x - p->x, b.y - p->y); pf[who].age = 0; }
static float litQ(int who, int q) { if (pf[who].age > 12) return 0; return pf[who].q == q ? fmaxf(0, 1 - pf[who].age / 10.f) : fmaxf(0, 1 - pf[who].age / 5.f) * .62f; }
static char toastS[24] = ""; static int toastT = 0;
enum { READY, PLAY, WAIT, OVER, WIN };
static int state = READY, level = 1, pl = 5, el = 3, score = 0, best = 0, wt = 0, bonus = 3000, bt = 10, hs = 100, cbn = 50, sbn = 150, abn = 100, msg = 0;
static float sp(void) { return LV[level - 1]; }
static float sk(void) { return LS[level - 1]; }
static float ca(void) { return LC[level - 1]; }
static void saveBest(void) { if (score > best) { best = score; FILE *f = fopen("best.txt", "w"); if (f) { fprintf(f, "%d", best); fclose(f); } } }
static void snap(void) { p0.mx = me.x; p0.my = me.y; p0.cx = cpu.x; p0.cy = cpu.y; p0.bx = b.x; p0.by = b.y; p0.bz = b.z; }
static void toast(const char *s) { snprintf(toastS, sizeof toastS, "%s", s); toastT = 30; }
static int hit(Pad *p) { return fabsf(b.x - p->x) < PW2 + BR && fabsf(b.y - p->y) < PH2 + BR; }
static void ballReset(void) { memset(&b, 0, sizeof b); nh = 0; snap(); }
static void award(void) {
  score += hs; hs = hs - 10 < 0 ? 0 : hs - 10;
  float ax = fabsf(b.cx), ay = fabsf(b.cy); int t = 0;
  if (ax > .1f) t = ay > .1f ? 2 : 1; else if (ay > .05f || ax > .05f) t = 1;
  if (t == 2) { score += sbn; sbn = sbn - 15 < 0 ? 0 : sbn - 15; toast("SUPER CURVE"); }
  else if (t == 1) { score += cbn; cbn = cbn - 5 < 0 ? 0 : cbn - 5; toast("CURVE"); }
  if (fabsf(b.x - me.x) <= 7 && fabsf(b.y - me.y) <= 5) { score += abn; abn = abn - 10 < 0 ? 0 : abn - 10; toast("ACCURACY"); }
}
static void restart(void) { level = 1; pl = 5; el = 3; score = 0; hs = 100; cbn = 50; sbn = 150; abn = 100; bonus = 3000; bt = 10; msg = 0; ballReset(); state = READY; }
static void fire(void) {
  if (state == OVER || state == WIN) { restart(); return; }
  if (state != READY || !hit(&me)) return;
  b.vz = sp(); b.cx = -me.vx / ca(); b.cy = -me.vy / ca();
  if (fabsf(b.cx) < .01f) b.cx = me.x < 0 ? .01f : -.01f;
  if (fabsf(b.cy) < .01f) b.cy = me.y > 0 ? -.01f : .01f;
  lightPad(0, &me); award(); state = PLAY;
}
static void nextState(void) {
  if (pl < 1) state = OVER;
  else if (el < 1) { score += bonus; if (level >= 10) state = WIN; else { level++; el = 3; hs = 100; cbn = 50; sbn = 150; abn = 100; bonus = 3000; bt = 10; msg = 1; ballReset(); state = READY; } }
  else { msg = 0; ballReset(); state = READY; }
  saveBest();
}
static void stopBall(void) { b.vx = b.vy = b.vz = b.cx = b.cy = 0; state = WAIT; wt = 30; }
static void bump(float z) { flz = z; flt = 0; nh = 0; }

static void step(void) {
  snap(); pf[0].age++; pf[1].age++;
  float ox = me.x, oy = me.y;
  me.x -= (me.x - me.tx) / 1.5f; me.y -= (me.y - me.ty) / 1.5f;
  me.x = cl(me.x, -FW + PW2, FW - PW2); me.y = cl(me.y, -FH + PH2, FH - PH2); me.vx = me.x - ox; me.vy = me.y - oy;
  if (toastT > 0) toastT--;
  if (state == WAIT) { if (--wt <= 0) nextState(); return; }
  if (state != PLAY) return;
  ox = cpu.x; oy = cpu.y; int tg = b.vz > 0; float g = tg ? sk() : 15.f;
  cpu.x -= (cpu.x - (tg ? b.x : 0)) / g; cpu.y -= (cpu.y - (tg ? b.y : 0)) / g;
  cpu.x = cl(cpu.x, -FW + PW2, FW - PW2); cpu.y = cl(cpu.y, -FH + PH2, FH - PH2); cpu.vx = cpu.x - ox; cpu.vy = cpu.y - oy;
  b.vx += b.cx; b.vy += b.cy; b.z += b.vz; b.x += b.vx; b.y += b.vy; b.cx /= 1.004f; b.cy /= 1.004f;
  b.ang += (b.cx + b.cy) * 40 / 30.f + .1f;
  if (b.y - BR < -FH) { b.y = -FH + BR; b.cy /= 1.2f; b.vy = -b.vy; } else if (b.y + BR > FH) { b.y = FH - BR; b.cy /= 1.2f; b.vy = -b.vy; }
  if (b.x - BR < -FW) { b.x = -FW + BR; b.cx /= 1.2f; b.vx = -b.vx; } else if (b.x + BR > FW) { b.x = FW - BR; b.cx /= 1.2f; b.vx = -b.vx; }
  if (b.z > DEP) {
    if (hit(&cpu)) { b.z = DEP; b.cx = cpu.vx / ca(); b.cy = cpu.vy / ca(); b.vz = -b.vz; lightPad(1, &cpu); bump(DEP); }
    else { el--; stopBall(); }
  } else if (b.z < 0) {
    if (hit(&me)) { b.z = 0; b.cx = -me.vx / ca(); b.cy = -me.vy / ca(); b.vz = -b.vz; lightPad(0, &me); award(); bump(0); }
    else { pl--; stopBall(); }
  }
  if (state == PLAY && bonus > 0 && --bt < 0) { bt = 10; bonus -= 25; }
  if (nh == NH) { memmove(hist[0], hist[1], sizeof(float) * 3 * (NH - 1)); nh--; }
  hist[nh][0] = b.x; hist[nh][1] = b.y; hist[nh][2] = b.z; nh++;
}

static void paddle(float x, float y, float z, int r, int g, int bl, int who) {
  float s = sc(z), w = PW2 * S * s, h = PH2 * S * s, px = PX(x, s), py = PY(y, s);
  col(r, g, bl, 50); frect(px - w, py - h, 2 * w, 2 * h);
  for (int q = 0; q < 4; q++) { float a = litQ(who, q); if (a > .01f) { col(255, 255, 255, (int)(a * 210)); frect((q & 1) ? px : px - w, (q & 2) ? py : py - h, w, h); } }
  col(r, g, bl, 255); srect(px - w, py - h, 2 * w, 2 * h, 4);
  SDL_RenderDrawLine(rd, px - w, py, px + w, py); SDL_RenderDrawLine(rd, px, py - h, px, py + h);
  float cl = (pf[who].q == 4 && pf[who].age <= 12) ? fmaxf(0, 1 - pf[who].age / 10.f) : 0;
  col(255, 255, 255, (int)(90 + 165 * cl)); srect(px - w * .2f, py - h * .2f, w * .4f, h * .4f, 2);
}

// ---- classic look: flat green wireframe modelled on the original ----
static int rrIn(int j, int h, int r) {
  if (r <= 0) return 0;
  if (j < r) { float d = r - j - .5f; return (int)ceilf(r - sqrtf(fmaxf(0, r * r - d * d))); }
  if (j >= h - r) { float d = j - (h - r) + .5f; return (int)ceilf(r - sqrtf(fmaxf(0, r * r - d * d))); }
  return 0;
}
static void rrFill(float fx, float fy, float fw, float fh, float fr) {
  int x = (int)fx, y = (int)fy, w = (int)fw, h = (int)fh, r = (int)fr;
  for (int j = 0; j < h; j++) { int in = rrIn(j, h, r); SDL_RenderDrawLine(rd, x + in, y + j, x + w - 1 - in, y + j); }
}
static void rrStroke(float fx, float fy, float fw, float fh, float fr, float ft) {
  int x = (int)fx, y = (int)fy, w = (int)fw, h = (int)fh, r = (int)fr, t = ft < 1 ? 1 : (int)ft;
  for (int j = 0; j < h; j++) {
    int o = rrIn(j, h, r);
    if (j < t || j >= h - t) SDL_RenderDrawLine(rd, x + o, y + j, x + w - 1 - o, y + j);
    else { int i = t + rrIn(j - t, h - 2 * t, r > t ? r - t : 0); SDL_RenderDrawLine(rd, x + o, y + j, x + i - 1, y + j); SDL_RenderDrawLine(rd, x + w - i, y + j, x + w - 1 - o, y + j); }
  }
}
static void rrQuad(float fx, float fy, float fw, float fh, float fr, int q) {
  int x = (int)fx, y = (int)fy, w = (int)fw, h = (int)fh, r = (int)fr, hw = w / 2, hh = h / 2;
  for (int j = (q & 2) ? hh : 0; j < ((q & 2) ? h : hh); j++) {
    int in = rrIn(j, h, r), x0 = (q & 1) ? x + hw : x + in, x1 = (q & 1) ? x + w - 1 - in : x + hw - 1;
    SDL_RenderDrawLine(rd, x0, y + j, x1, y + j);
  }
}
static void padC(float x, float y, float z, int who) {
  float s = sc(z), k = s * S, w = PW2 * k, h = PH2 * k, px = PX(x, s), py = PY(y, s), lx = px - w, ty = py - h, rad = 5 * k;
  col(255, 255, 255, 89); rrFill(lx, ty, 2 * w, 2 * h, rad);
  for (int q = 0; q < 4; q++) { float al = litQ(who, q); if (al > .01f) { col(255, 255, 255, (int)(al * 255)); rrQuad(lx, ty, 2 * w, 2 * h, rad, q); } }
  int t = (int)(k * .5f); if (t < 1) t = 1;
  if (who) col(160, 32, 32, 255); else col(0, 0, 122, 255);
  frect(lx + 3, py - t / 2.f, 2 * w - 6, t); frect(px - t / 2.f, ty + 3, t, 2 * h - 6);
  float cl2 = (pf[who].q == 4 && pf[who].age <= 12) ? fmaxf(0, 1 - pf[who].age / 10.f) : 0;
  if (who) { col(208, 48, 48, 255); rrStroke(px - 5 * k, py - 3.2f * k, 10 * k, 6.4f * k, 3.2f * k, k); }
  else { col(255, 255, 255, (int)(255 * (.15f + .7f * cl2))); rrFill(px - 6 * k, py - 4 * k, 12 * k, 8 * k, 3 * k); col(74, 111, 224, 255); rrStroke(px - 6 * k, py - 4 * k, 12 * k, 8 * k, 3 * k, 1.6f * k); }
  if (who) col(208, 48, 48, 255); else col(0, 21, 138, 255);
  rrStroke(lx, ty, 2 * w, 2 * h, rad, who ? k : 2.6f * k);
}
static void ballC(float bx, float by, float r) {
  static const int CC[5][3] = {{79,184,144},{111,232,114},{150,250,130},{190,255,170},{253,255,250}};
  static const float RR[5] = {1.f, .85f, .62f, .4f, .2f};
  for (int i = 0; i < 5; i++) { col(CC[i][0], CC[i][1], CC[i][2], 255); float off = (1 - RR[i]) * .7f; disc(bx + r * off, by - r * off, r * RR[i]); }
}
static float fx_(float rx) { return cx - FW * S + rx * S; }
static float fy_(float ry) { return cy - FH * S + ry * S; }
static void textR(const char *t, float rx, float ry, int z) { int n = (int)strlen(t); text(t, (int)(fx_(rx) - (n * 4 * z - z)), (int)(fy_(ry) - 2.5f * z), z, 0); }
static float lerpf(float a, float c, float t) { return a + (c - a) * t; }
static void overlay(int cls) {
  if (state == READY || state == OVER || state == WIN) {
    if (cls) col(255, 255, 255, 255); else col(233, 227, 255, 255);
    const char *h = state == OVER ? "GAME OVER" : state == WIN ? "YOU WIN" : msg ? "NEXT LEVEL" : "HOOKSHOT";
    text(h, LW / 2, 300, 9, 1); if (cls) col(160, 255, 255, 255); else col(191, 179, 238, 255);
    text(state == READY ? "COVER THE BALL AND PRESS A" : "PRESS A TO PLAY", LW / 2, 380, 4, 1);
    if (state == READY) { text(cls ? "L1 MODERN LOOK" : "L1 CLASSIC LOOK", LW / 2, LH - 60, 3, 1); if (!cls) text(sway ? "R1 3D CAMERA OFF" : "R1 3D CAMERA ON", LW / 2, LH - 36, 3, 1); }
  }
}
static void drawClassic(float a) {
  vpx = vpy = 0;
  col(0, 0, 0, 255); SDL_RenderClear(rd);
  col(0, 232, 92, 255); for (int i = 8; i >= 1; i--) box(i / 8.f * DEP, 1);
  for (int i = 0; i < 4; i++) { float sx = i & 1 ? 1 : -1, sy = i & 2 ? 1 : -1; for (int o = 0; o < 2; o++) SDL_RenderDrawLine(rd, cx + sx * FW * S, cy + sy * FH * S + o, cx + sx * FW * S * sc(DEP), cy + sy * FH * S * sc(DEP) + o); }
  col(119, 255, 252, 255); box(0, 3);
  padC(lerpf(p0.cx, cpu.x, a), lerpf(p0.cy, cpu.y, a), DEP, 1);
  float bx0 = lerpf(p0.bx, b.x, a), by0 = lerpf(p0.by, b.y, a), bz = cl(lerpf(p0.bz, b.z, a), 0, DEP), s = sc(bz);
  col(89, 200, 216, 255); box(bz, 2);
  ballC(PX(bx0, s), PY(by0, s), BR * S * s);
  padC(lerpf(p0.mx, me.x, a), lerpf(p0.my, me.y, a), 0, 0);
  char t[40]; col(0, 255, 255, 255);
  snprintf(t, sizeof t, "SCORE: %d", score); text(t, (int)fx_(24), (int)(fy_(8.5f) - 7), 3, 0);
  snprintf(t, sizeof t, "LEVEL: %d", level); textR(t, 265, 8.5f, 3);
  snprintf(t, sizeof t, "BONUS: %d", bonus); textR(t, 277.5f, 192, 3);
  for (int i = 0; i < el - 1; i++) { col(224, 24, 24, 255); disc(fx_(45 + 7.5f * i), fy_(23), 3 * S); col(255, 208, 208, 200); disc(fx_(45 + 7.5f * i) - 2, fy_(23) - 2, 3 * S * .4f); }
  for (int i = 0; i < pl - 1; i++) { col(32, 32, 224, 255); disc(fx_(255 - 7.f * i), fy_(23), 3 * S); col(208, 216, 255, 200); disc(fx_(255 - 7.f * i) - 2, fy_(23) - 2, 3 * S * .4f); }
  if (toastT > 0) { col(255, 255, 255, 255); text(toastS, LW / 2, (int)fy_(192) - 10, 4, 1); }
  overlay(1);
  SDL_RenderPresent(rd);
}
static void draw(float a) {
  if (classic) { drawClassic(a); return; }
  vpx = sway ? -lerpf(p0.mx, me.x, a) * S * .18f : 0; vpy = sway ? -lerpf(p0.my, me.y, a) * S * .12f : 0;
  col(18, 10, 36, 255); SDL_RenderClear(rd);
  for (int i = 0; i < 8; i++) { float s = sc(i / 8.f * DEP); col(i % 2 ? 40 - i : 48 - i, 26 - i, 74 - i * 3, 255); frect(PX(-FW, s), PY(-FH, s), 2 * FW * S * s, 2 * FH * S * s); }
  for (int i = 0; i <= 8; i++) { col(143, 124, 240, 90 + 20 * (8 - i)); box(i / 8.f * DEP, i < 4 ? 2 : 1); }
  col(143, 124, 240, 120);
  for (int i = 0; i < 4; i++) { float sx = i & 1 ? 1 : -1, sy = i & 2 ? 1 : -1; SDL_RenderDrawLine(rd, PX(sx * FW, 1), PY(sy * FH, 1), PX(sx * FW, sc(DEP)), PY(sy * FH, sc(DEP))); }
  paddle(lerpf(p0.cx, cpu.x, a), lerpf(p0.cy, cpu.y, a), DEP, 255, 92, 138, 1);
  float bx0 = lerpf(p0.bx, b.x, a), by0 = lerpf(p0.by, b.y, a), bz = cl(lerpf(p0.bz, b.z, a), 0, DEP), s = sc(bz), rr = BR * S * s;
  col(255, 180, 60, 255); box(bz, 3);
  float W4[4][2] = {{-FW, by0}, {FW, by0}, {bx0, -FH}, {bx0, FH}};
  for (int i = 0; i < 4; i++) { col(255, 180, 60, 70); disc(PX(W4[i][0], s), PY(W4[i][1], s), rr * .9f); }
  if (state == PLAY) for (int i = 0; i < nh; i++) { float f = (i + 1) / (float)NH, ss = sc(cl(hist[i][2], 0, DEP)); col(255, 180, 60, (int)(80 * f)); disc(PX(hist[i][0], ss), PY(hist[i][1], ss), BR * S * ss * (.3f + .7f * f)); }
  float bx = PX(bx0, s), by = PY(by0, s);
  for (int k = 3; k >= 1; k--) { col(255, 170, 50, 22); disc(bx, by, rr * (1 + k * .5f)); }
  col(255, 180, 60, 255); disc(bx, by, rr);
  col(255, 243, 201, 150); disc(bx - rr * .3f, by - rr * .3f, rr * .45f);
  col(122, 59, 0, 255); { float dx = cosf(b.ang) * rr * .85f, dy = sinf(b.ang) * rr * .85f; for (int o = -1; o <= 1; o++) SDL_RenderDrawLine(rd, bx - dx + o, by - dy, bx + dx + o, by + dy); }
  if (flt < .35f) { float k = flt / .35f; col(255, 255, 255, (int)(255 * (1 - k))); box(flz + (flz > 0 ? -1 : 1) * k * 8, 5); }
  paddle(lerpf(p0.mx, me.x, a), lerpf(p0.my, me.y, a), 0, 77, 225, 210, 0);
  char t[40]; col(233, 227, 255, 255);
  snprintf(t, sizeof t, "LEVEL %d", level); text(t, 20, 18, 4, 0);
  snprintf(t, sizeof t, "SCORE %d", score); text(t, LW - 20 - ((int)strlen(t) * 16 - 4), 18, 4, 0);
  for (int i = 0; i < 5; i++) { if (i < pl) col(77, 225, 210, 255); else col(58, 45, 92, 255); disc(LW / 2 - 90 + i * 20, 30, 7); }
  for (int i = 0; i < 3; i++) { if (i < el) col(255, 92, 138, 255); else col(58, 45, 92, 255); disc(LW / 2 + 40 + i * 20, 30, 7); }
  if (toastT > 0) { col(255, 180, 60, 255); text(toastS, LW / 2, 90, 6, 1); }
  overlay(0);
  SDL_RenderPresent(rd);
}

int main(void) {
  int dbg = getenv("CB_DEBUG") != NULL;
  int rsx = 3, rsy = 4;   // evdev layout: 0/1 left stick, 2 = L2, 3/4 right stick, 5 = R2 (override with CB_RSX / CB_RSY)
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK) < 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
  SDL_Window *w = SDL_CreateWindow("Hookshot", 0, 0, LW, LH, SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_SHOWN);
  rd = SDL_CreateRenderer(w, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (!rd) rd = SDL_CreateRenderer(w, -1, SDL_RENDERER_SOFTWARE);
  if (!rd) { fprintf(stderr, "Renderer: %s\n", SDL_GetError()); return 1; }
  SDL_SetRenderDrawBlendMode(rd, SDL_BLENDMODE_BLEND); SDL_RenderSetLogicalSize(rd, LW, LH); SDL_ShowCursor(0);
  SDL_Joystick *joy = SDL_NumJoysticks() > 0 ? SDL_JoystickOpen(0) : NULL;
  if (joy) fprintf(stderr, "Joystick: %s, axes %d, buttons %d\n", SDL_JoystickName(joy), SDL_JoystickNumAxes(joy), SDL_JoystickNumButtons(joy));
  if (joy && SDL_JoystickNumAxes(joy) < 5) { rsx = 2; rsy = 3; }   // pads without trigger axes
  if (getenv("CB_RSX")) rsx = atoi(getenv("CB_RSX"));
  if (getenv("CB_RSY")) rsy = atoi(getenv("CB_RSY"));
  FILE *f = fopen("best.txt", "r"); if (f) { if (fscanf(f, "%d", &best) != 1) best = 0; fclose(f); }
  f = fopen("settings.txt", "r"); if (f) { if (fscanf(f, "%d %d", &classic, &sway) != 2) classic = sway = 0; fclose(f); }
  if (getenv("CB_BTN_LOOK")) btnLook = atoi(getenv("CB_BTN_LOOK"));
  if (getenv("CB_BTN_CAM")) btnCam = atoi(getenv("CB_BTN_CAM"));
  restart();
  int run = 1; Uint32 last = SDL_GetTicks(); float acc = 0; const float TAU = 1.f / 30.f;
  while (run) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_QUIT) run = 0;
      else if (e.type == SDL_JOYBUTTONDOWN) { if (dbg) fprintf(stderr, "button %d\n", e.jbutton.button); int bt2 = e.jbutton.button; if (bt2 <= 3) fire(); else if (bt2 == btnLook) { classic = !classic; saveOpts(); } else if (bt2 == btnCam) { sway = !sway; saveOpts(); } else if (bt2 == 6 || bt2 == 7) run = 0; }
      else if (e.type == SDL_JOYAXISMOTION && dbg && abs(e.jaxis.value) > 8000) fprintf(stderr, "axis %d = %d\n", e.jaxis.axis, e.jaxis.value);
      else if (e.type == SDL_KEYDOWN) { if (e.key.keysym.sym == SDLK_ESCAPE) run = 0; else if (e.key.keysym.sym == SDLK_SPACE) fire(); else if (e.key.keysym.sym == SDLK_g) { classic = !classic; saveOpts(); } else if (e.key.keysym.sym == SDLK_c) { sway = !sway; saveOpts(); } }
      else if (e.type == SDL_MOUSEBUTTONDOWN) fire();
      else if (e.type == SDL_MOUSEMOTION) { me.tx = cl((e.motion.x - cx) / S, -FW + PW2, FW - PW2); me.ty = cl((e.motion.y - cy) / S, -FH + PH2, FH - PH2); }
    }
    if (joy) {
      float ax = SDL_JoystickGetAxis(joy, rsx) / 32767.f, ay = SDL_JoystickGetAxis(joy, rsy) / 32767.f;
      if (fabsf(ax) < .1f) ax = 0;
      if (fabsf(ay) < .1f) ay = 0;
      me.tx = cl(ax * 1.15f, -1, 1) * (FW - PW2); me.ty = cl(ay * 1.15f, -1, 1) * (FH - PH2);
    }
    Uint32 now = SDL_GetTicks(); float dt = cl((now - last) / 1000.f, .001f, .1f); last = now;
    acc += dt; while (acc >= TAU) { step(); acc -= TAU; if (flt < 9) flt += TAU; }
    draw(acc / TAU); SDL_Delay(1);
  }
  SDL_Quit(); return 0;
}
