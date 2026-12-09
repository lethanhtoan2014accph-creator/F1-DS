// F1 Racing 3D for Nintendo DS - built with BlocksDS / libnds
// Designed from handwritten notes: real cars, tuning, drivers, tracks by
// country, cups, team management, weather + tyres, gearbox, commentator,
// crowd, marshals, random events, multiplayer / vs CPU / tournament / training.

#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define PI      3.14159265f
#define NSEG    160
#define NCARS   6
#define NTRK    5
#define TS      0.25f
#define HALFW   7.0f

enum { MODE_VS, MODE_TOUR, MODE_TRAIN, MODE_MP };

// ------------------------------------------------------------------ data
typedef struct { const char *name, *style; int top, acc, hnd, brk; u8 r, g, b; } CarDef;
static const CarDef carDefs[3] = {
    { "Ferrari",     "Italian classic", 8, 8, 7, 7, 215, 25, 25 },
    { "Lamborghini", "Raging bull",     9, 7, 6, 6, 240, 190, 0 },
    { "Bugatti",     "Hyper speed",    10, 6, 5, 6, 25, 70, 210 },
};

typedef struct { const char *name, *trait; float acc, hnd, brk, tire; u8 r, g, b; } Driver;
static const Driver drivers[4] = {
    { "Luca Fiore", "Quick starter", 1.2f, 0.0f, 0.0f, 1.00f, 255, 255, 255 },
    { "Kenji Sato", "Cornering ace", 0.0f, 1.2f, 0.0f, 1.00f, 255, 120, 0 },
    { "Max Brandt", "Late braker",   0.0f, 0.0f, 1.2f, 1.00f, 30, 30, 30 },
    { "Minh Tran",  "Tyre saver",    0.0f, 0.3f, 0.0f, 0.65f, 255, 230, 0 },
};

static const char *aiName[5] = { "Falcon", "Arrow", "Dragon", "Lion", "Viper" };
static const u8 aiCol[5][3] = { {200,30,30}, {190,190,205}, {30,90,220}, {230,180,30}, {40,170,60} };

static const u8 paintCol[7][3] = { {0,0,0}, {230,30,30}, {250,120,0}, {240,220,0}, {40,190,60}, {40,110,240}, {170,50,220} };
static const char *paintName[7] = { "Stock", "Red", "Orange", "Yellow", "Green", "Blue", "Purple" };

typedef struct { const char *name, *country; float R, a1, p1, a2, p2, a3, p3; } TrackDef;
static const TrackDef trackDefs[NTRK] = {
    { "Monza",       "Italy",   300, 0.10f, 0.0f, 0.06f, 1.0f, 0.02f, 0.5f },
    { "Monaco",      "Monaco",  200, 0.18f, 0.5f, 0.12f, 2.0f, 0.05f, 1.0f },
    { "Suzuka",      "Japan",   260, 0.16f, 1.2f, 0.10f, 0.3f, 0.04f, 2.2f },
    { "Hanoi",       "Vietnam", 240, 0.14f, 2.0f, 0.12f, 1.1f, 0.03f, 0.7f },
    { "Silverstone", "UK",      280, 0.12f, 0.8f, 0.08f, 2.5f, 0.05f, 1.6f },
};

static const char *cupNames[3] = { "Bronze Cup (3 GP)", "Silver Cup (4 GP)", "World Champ (5 GP)" };
static const int cupLen[3] = { 3, 4, 5 };
static const int cupTracks[3][5] = { {0, 1, 2, -1, -1}, {3, 0, 2, 1, -1}, {0, 1, 2, 3, 4} };
static const int ptsTable[NCARS] = { 10, 8, 6, 4, 2, 1 };
static const int prizeTable[NCARS] = { 400, 300, 220, 150, 100, 50 };

static const char *tireName[3] = { "SOFT", "HARD", "WET" };
static const char *wxName[3] = { "Sunny", "Cloudy", "Rain" };
static const char *speedName[3] = { "Slow", "Normal", "Fast" };
static const float speedMul[3] = { 0.85f, 1.0f, 1.15f };

// ------------------------------------------------------------------ state
static int selCar = 0, selDriver = 0, selTrack = 0, selTire = 0, selWeather = 3;
static int selSpeed = 1, gearAuto = 1, selLaps = 3, selCup = 0, paint = 0, wingSize = 1;
static int money = 500, upg[4];   // engine, handling, brakes, pit crew
static int haveStand = 0, lastPts[NCARS], lastLen = 0;
static char lastCup[24] = "";

typedef struct {
    float x, z, h, spd, prog, wear, lat, lane, topv, accv, hndv, brkv, skill, tireWear;
    int idx, completed, cp, tire, gear, pitTimer, finished, finishT, pitReq, nextTire;
    int isPlayer, lapStart, bestLap, lastLap;
    u8 cr, cg, cb, wr, wg, wb, hr, hg, hb;
} Car;

static Car cars[NCARS];
static int nCars = NCARS;
static int raceFrame, raceLaps, finCount, weather, wxDynamic, pitFramesPlayer;
static int finalOrder[NCARS], trackId, cheer;
static int dIdx = -1, dTimer = 0; static float dLat = 0;
static unsigned seedCtr = 1;
static float px[NSEG], pz[NSEG], rxv[NSEG], rzv[NSEG], segLen[NSEG], ahead[NSEG];
static char msg[5][33];
static float drop[40][2];

// ------------------------------------------------------------------ helpers
static void say(const char *who, const char *t)
{
    memmove(msg[0], msg[1], 33 * 4);
    snprintf(msg[4], 33, "%s: %s", who, t);
}

static float wrapA(float a)
{
    while (a > PI) a -= 2 * PI;
    while (a < -PI) a += 2 * PI;
    return a;
}

static void fmtTime(char *b, int frames)
{
    int cs = frames * 100 / 60;
    snprintf(b, 12, "%d:%02d.%02d", cs / 6000, (cs / 100) % 60, cs % 100);
}

static const char *carName(int i) { return i == 0 ? drivers[selDriver].name : aiName[i - 1]; }

static void waitA(void)
{
    while (1) { swiWaitForVBlank(); scanKeys(); if (keysDown() & (KEY_A | KEY_START)) break; }
}

// ------------------------------------------------------------------ track
static void buildTrack(int t)
{
    const TrackDef *d = &trackDefs[t];
    for (int i = 0; i < NSEG; i++) {
        float th = 2 * PI * i / NSEG;
        float r = d->R * (1 + d->a1 * cosf(2 * th + d->p1) + d->a2 * cosf(3 * th + d->p2) + d->a3 * cosf(5 * th + d->p3));
        px[i] = r * cosf(th);
        pz[i] = r * sinf(th);
    }
    float hd[NSEG], k[NSEG];
    for (int i = 0; i < NSEG; i++) {
        int j = (i + 1) % NSEG;
        float dx = px[j] - px[i], dz = pz[j] - pz[i];
        float l = sqrtf(dx * dx + dz * dz);
        segLen[i] = l;
        hd[i] = atan2f(dx, dz);
        rxv[i] = -dz / l;
        rzv[i] = dx / l;
    }
    for (int i = 0; i < NSEG; i++)
        k[i] = fabsf(wrapA(hd[(i + 1) % NSEG] - hd[i])) / segLen[i];
    for (int i = 0; i < NSEG; i++) {
        float m = 0;
        for (int o = 0; o < 8; o++) if (k[(i + o) % NSEG] > m) m = k[(i + o) % NSEG];
        ahead[i] = m;
    }
}

// ------------------------------------------------------------------ drawing
static void vx(float x, float y, float z) { glVertex3v16(floattov16(x), floattov16(y), floattov16(z)); }

static void qd(float ax, float az, float bx, float bz, float cx, float cz, float dx, float dz,
               float y, float mx, float mz)
{
    vx((ax - mx) * TS, y * TS, (az - mz) * TS);
    vx((bx - mx) * TS, y * TS, (bz - mz) * TS);
    vx((cx - mx) * TS, y * TS, (cz - mz) * TS);
    vx((dx - mx) * TS, y * TS, (dz - mz) * TS);
}

static void box(float cx, float cy, float cz, float hx, float hy, float hz, int r, int g, int b)
{
    static const s8 F[5][4][3] = {
        { {-1, 1, -1}, {-1, 1, 1}, {1, 1, 1}, {1, 1, -1} },
        { {-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1} },
        { {-1, -1, -1}, {-1, 1, -1}, {1, 1, -1}, {1, -1, -1} },
        { {-1, -1, -1}, {-1, -1, 1}, {-1, 1, 1}, {-1, 1, -1} },
        { {1, -1, -1}, {1, 1, -1}, {1, 1, 1}, {1, -1, 1} } };
    static const u8 SH[5] = { 100, 82, 60, 72, 72 };
    glPushMatrix();
    glTranslatef(cx, cy, cz);
    glScalef(hx, hy, hz);
    glBegin(GL_QUADS);
    for (int f = 0; f < 5; f++) {
        glColor3b(r * SH[f] / 100, g * SH[f] / 100, b * SH[f] / 100);
        for (int v = 0; v < 4; v++)
            glVertex3v16(F[f][v][0] * 4096, F[f][v][1] * 4096, F[f][v][2] * 4096);
    }
    glEnd();
    glPopMatrix(1);
}

static void drawCarModel(float x, float z, float h, const u8 *body, const u8 *wing, const u8 *helm, int wsz)
{
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(h * 180.0f / PI, 0, 1, 0);
    box(0, 0.5f, 0, 0.55f, 0.27f, 2.0f, body[0], body[1], body[2]);
    box(0, 0.95f, -0.3f, 0.28f, 0.25f, 0.45f, helm[0], helm[1], helm[2]);
    box(0, 0.3f, 2.35f, 1.1f, 0.07f, 0.35f, wing[0], wing[1], wing[2]);
    box(0, 1.0f, -2.1f, 0.9f, 0.18f + 0.12f * wsz, 0.12f, wing[0], wing[1], wing[2]);
    box(-1.0f, 0.4f, 1.5f, 0.2f, 0.4f, 0.45f, 25, 25, 25);
    box(1.0f, 0.4f, 1.5f, 0.2f, 0.4f, 0.45f, 25, 25, 25);
    box(-1.05f, 0.45f, -1.5f, 0.25f, 0.45f, 0.5f, 25, 25, 25);
    box(1.05f, 0.45f, -1.5f, 0.25f, 0.45f, 0.5f, 25, 25, 25);
    glPopMatrix(1);
}

static void playerColors(u8 *body, u8 *wing, u8 *helm)
{
    if (paint) { body[0] = paintCol[paint][0]; body[1] = paintCol[paint][1]; body[2] = paintCol[paint][2]; }
    else { body[0] = carDefs[selCar].r; body[1] = carDefs[selCar].g; body[2] = carDefs[selCar].b; }
    wing[0] = wing[1] = wing[2] = 240;
    helm[0] = drivers[selDriver].r; helm[1] = drivers[selDriver].g; helm[2] = drivers[selDriver].b;
}

static void drawCar(const Car *c, int wsz)
{
    u8 b[3] = { c->cr, c->cg, c->cb }, w[3] = { c->wr, c->wg, c->wb }, h[3] = { c->hr, c->hg, c->hb };
    drawCarModel(c->x, c->z, c->h, b, w, h, wsz);
}

static void begin3D(int wx, float fov)
{
    static const u8 sky[3][3] = { {9, 20, 31}, {15, 17, 20}, {9, 10, 13} };
    glClearColor(sky[wx][0], sky[wx][1], sky[wx][2], 31);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(fov, 256.0f / 192.0f, 1.0f, 500.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void drawGround(float cx, float cz, int wx, float y)
{
    static const u8 g[3][3] = { {40, 150, 40}, {35, 120, 40}, {25, 85, 35} };
    glPushMatrix();
    glTranslatef(cx, y, cz);
    glScalef(450, 1, 450);
    glBegin(GL_QUADS);
    glColor3b(g[wx][0], g[wx][1], g[wx][2]);
    glVertex3v16(-4096, 0, -4096); glVertex3v16(-4096, 0, 4096);
    glVertex3v16(4096, 0, 4096);   glVertex3v16(4096, 0, -4096);
    glEnd();
    glPopMatrix(1);
}

static void drawSeg(int i, int wx)
{
    int j = (i + 1) % NSEG;
    float mx = (px[i] + px[j]) * 0.5f, mz = (pz[i] + pz[j]) * 0.5f;
    float lx0 = px[i] - rxv[i] * HALFW, lz0 = pz[i] - rzv[i] * HALFW;
    float rx0 = px[i] + rxv[i] * HALFW, rz0 = pz[i] + rzv[i] * HALFW;
    float lx1 = px[j] - rxv[j] * HALFW, lz1 = pz[j] - rzv[j] * HALFW;
    float rx1 = px[j] + rxv[j] * HALFW, rz1 = pz[j] + rzv[j] * HALFW;
    float kl0x = px[i] - rxv[i] * (HALFW + 1.8f), kl0z = pz[i] - rzv[i] * (HALFW + 1.8f);
    float kl1x = px[j] - rxv[j] * (HALFW + 1.8f), kl1z = pz[j] - rzv[j] * (HALFW + 1.8f);
    float kr0x = px[i] + rxv[i] * (HALFW + 1.8f), kr0z = pz[i] + rzv[i] * (HALFW + 1.8f);
    float kr1x = px[j] + rxv[j] * (HALFW + 1.8f), kr1z = pz[j] + rzv[j] * (HALFW + 1.8f);
    glPushMatrix();
    glTranslatef(mx, 0, mz);
    glScalef(1.0f / TS, 1.0f / TS, 1.0f / TS);
    glBegin(GL_QUADS);
    int base = (wx == 2 ? 50 : 92) + ((i & 1) ? 6 : 0);
    if (i == 0) glColor3b(245, 245, 245); else glColor3b(base, base, base + 5);
    qd(lx0, lz0, lx1, lz1, rx1, rz1, rx0, rz0, 0, mx, mz);
    if (i & 1) glColor3b(210, 25, 25); else glColor3b(240, 240, 240);
    qd(kl0x, kl0z, kl1x, kl1z, lx1, lz1, lx0, lz0, 0.05f, mx, mz);
    qd(rx0, rz0, rx1, rz1, kr1x, kr1z, kr0x, kr0z, 0.05f, mx, mz);
    glEnd();
    glPopMatrix(1);
}

static void drawScenery(int ci, int frame)
{
    for (int i = ci - 8; i < ci + 45; i++) {
        int k = (i + NSEG * 4) % NSEG;
        if (k % 3 == 0) {                       // crowd stands (cheering = bobbing)
            for (int s = -1; s <= 1; s += 2) {
                float ox = px[k] + rxv[k] * s * (HALFW + 15), oz = pz[k] + rzv[k] * s * (HALFW + 15);
                int c = (k * 7 + (s > 0)) % 5;
                static const u8 pal[5][3] = { {230, 60, 60}, {240, 230, 60}, {70, 120, 240}, {250, 250, 250}, {240, 140, 40} };
                float bob = cheer > 0 ? 0.5f * sinf(frame * 0.35f + k) + 0.5f : 0;
                box(ox, 1.2f + bob, oz, 2.0f, 1.2f, 2.0f, pal[c][0], pal[c][1], pal[c][2]);
            }
        }
        if (k % 11 == 5) {                      // marshals / security
            float s = (k & 1) ? 1.0f : -1.0f;
            box(px[k] + rxv[k] * s * (HALFW + 4), 0.8f, pz[k] + rzv[k] * s * (HALFW + 4), 0.3f, 0.8f, 0.3f, 255, 110, 0);
        }
    }
}

static void drawRain(void)
{
    glPushMatrix();
    glLoadIdentity();
    glBegin(GL_QUADS);
    glColor3b(170, 190, 255);
    for (int i = 0; i < 40; i++) {
        drop[i][1] -= 0.2f;
        if (drop[i][1] < -2.2f) { drop[i][1] = 2.2f; drop[i][0] = ((rand() % 480) - 240) / 100.0f; }
        float z = -(2.5f + (i % 3));
        vx(drop[i][0], drop[i][1], z); vx(drop[i][0] + 0.012f, drop[i][1], z);
        vx(drop[i][0] + 0.012f, drop[i][1] - 0.35f, z); vx(drop[i][0], drop[i][1] - 0.35f, z);
    }
    glEnd();
    glPopMatrix(1);
}

static void drawPreview(float ang, int showGround)
{
    u8 b[3], w[3], h[3];
    playerColors(b, w, h);
    begin3D(0, 55);
    gluLookAt(0, 2.8f, -9, 0, 0.6f, 0, 0, 1, 0);
    if (showGround) drawGround(0, 0, 1, -0.1f);
    drawCarModel(0, 0, ang, b, w, h, wingSize);
    glFlush(GL_WBUFFERING);
}

// ------------------------------------------------------------------ menus
static int pick(const char *title, const char **items, int n, int sel, int back)
{
    float ang = 0.5f;
    while (1) {
        scanKeys();
        u32 d = keysDown();
        if (d & KEY_UP) sel = (sel + n - 1) % n;
        if (d & KEY_DOWN) sel = (sel + 1) % n;
        if (d & KEY_A) return sel;
        if ((d & KEY_B) && back) return -1;
        ang += 0.02f;
        seedCtr++;
        drawPreview(ang, 1);
        consoleClear();
        printf("\n  %s\n  --------------------\n\n", title);
        for (int i = 0; i < n; i++) printf(" %c %s\n", i == sel ? '>' : ' ', items[i]);
        printf("\n\n  UP/DOWN + A    B: back\n");
        swiWaitForVBlank();
    }
}

static void valueStr(char *o, int row, int mode)
{
    switch (row) {
    case 0: snprintf(o, 28, "%s", carDefs[selCar].name); break;
    case 1: snprintf(o, 28, "%s", drivers[selDriver].name); break;
    case 2:
        if (mode == MODE_TOUR) snprintf(o, 28, "%s", cupNames[selCup]);
        else snprintf(o, 28, "%s/%s", trackDefs[selTrack].name, trackDefs[selTrack].country);
        break;
    case 3: snprintf(o, 28, "%s", tireName[selTire]); break;
    case 4: snprintf(o, 28, "%s", selWeather == 3 ? "Random" : wxName[selWeather]); break;
    case 5: snprintf(o, 28, "%s", speedName[selSpeed]); break;
    case 6: snprintf(o, 28, "%s", gearAuto ? "Automatic" : "Manual"); break;
    case 7: snprintf(o, 28, "%d", selLaps); break;
    default: o[0] = 0;
    }
}

static int setupScreen(int mode)
{
    static const char *label[9] = { "Car   ", "Driver", "Track ", "Tyre  ", "Weather", "Speed ", "Gears ", "Laps  ", "" };
    int sel = 8;
    float ang = 0.5f;
    while (1) {
        scanKeys();
        u32 d = keysDown();
        if (d & KEY_UP) sel = (sel + 8) % 9;
        if (d & KEY_DOWN) sel = (sel + 1) % 9;
        int dir = ((d & KEY_RIGHT) ? 1 : 0) - ((d & KEY_LEFT) ? 1 : 0);
        if (dir) {
            switch (sel) {
            case 0: selCar = (selCar + 3 + dir) % 3; break;
            case 1: selDriver = (selDriver + 4 + dir) % 4; break;
            case 2: if (mode == MODE_TOUR) selCup = (selCup + 3 + dir) % 3; else selTrack = (selTrack + NTRK + dir) % NTRK; break;
            case 3: selTire = (selTire + 3 + dir) % 3; break;
            case 4: selWeather = (selWeather + 4 + dir) % 4; break;
            case 5: selSpeed = (selSpeed + 3 + dir) % 3; break;
            case 6: gearAuto ^= 1; break;
            case 7: selLaps += dir; if (selLaps < 1) selLaps = 1; if (selLaps > 9) selLaps = 9; break;
            }
        }
        if ((d & KEY_A) && sel == 8) return 1;
        if (d & KEY_B) return 0;
        ang += 0.02f;
        drawPreview(ang, 1);
        consoleClear();
        static const char *mn[4] = { "VS CPU RACE", "TOURNAMENT", "TRAINING", "MULTIPLAYER 2P" };
        printf("\n  %s\n  ---------------------------\n", mn[mode]);
        for (int r = 0; r < 9; r++) {
            char v[32];
            valueStr(v, r, mode);
            if (r < 8) printf(" %c%s: %s\n", r == sel ? '>' : ' ', label[r], v);
            else printf("\n %c** START RACE **\n", r == sel ? '>' : ' ');
        }
        printf("\n %s - %s\n", carDefs[selCar].style, drivers[selDriver].trait);
        printf(" L/R change  UP/DN move  B back\n");
        swiWaitForVBlank();
    }
}

static void garageScreen(void)
{
    static const char *nm[4] = { "Engine  ", "Handling", "Brakes  ", "Pit crew" };
    int sel = 0;
    float ang = 0.5f;
    while (1) {
        scanKeys();
        u32 d = keysDown();
        if (d & KEY_UP) sel = (sel + 6) % 7;
        if (d & KEY_DOWN) sel = (sel + 1) % 7;
        int dir = ((d & KEY_RIGHT) ? 1 : 0) - ((d & KEY_LEFT) ? 1 : 0);
        if (sel == 4 && dir) paint = (paint + 7 + dir) % 7;
        if (sel == 5 && dir) wingSize = (wingSize + 3 + dir) % 3;
        if ((d & KEY_A) && sel < 4 && upg[sel] < 5) {
            int cost = 150 * (upg[sel] + 1);
            if (money >= cost) { money -= cost; upg[sel]++; }
        }
        if ((d & KEY_B) || ((d & KEY_A) && sel == 6)) return;
        ang += 0.02f;
        drawPreview(ang, 1);
        consoleClear();
        printf("\n  GARAGE / TEAM MANAGER\n  Budget: $%d\n  ----------------------\n", money);
        for (int i = 0; i < 4; i++) {
            if (upg[i] < 5) printf(" %c%s Lv%d  next $%d\n", i == sel ? '>' : ' ', nm[i], upg[i], 150 * (upg[i] + 1));
            else printf(" %c%s Lv5  MAX\n", i == sel ? '>' : ' ', nm[i]);
        }
        printf(" %cPaint   : %s\n", sel == 4 ? '>' : ' ', paintName[paint]);
        printf(" %cRear wing: %s\n", sel == 5 ? '>' : ' ', wingSize == 0 ? "Small" : wingSize == 1 ? "Medium" : "Large");
        printf(" %c[ Back ]\n\n", sel == 6 ? '>' : ' ');
        printf(" A: buy upgrade  L/R: style\n Win races to earn money!\n");
        swiWaitForVBlank();
    }
}

static void standingsScreen(void)
{
    consoleClear();
    printf("\n  MY F1 CHAMPIONSHIP\n  ------------------\n");
    if (!haveStand) printf("\n  No championship finished yet.\n  Play a Tournament first!\n");
    else {
        printf("  %s (%d GP)\n\n", lastCup, lastLen);
        int o[NCARS], n = NCARS;
        for (int i = 0; i < n; i++) o[i] = i;
        for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++)
            if (lastPts[o[j]] > lastPts[o[i]]) { int t = o[i]; o[i] = o[j]; o[j] = t; }
        for (int i = 0; i < n; i++) printf("  %d. %-12s %3d pts\n", i + 1, carName(o[i]), lastPts[o[i]]);
    }
    printf("\n  Press A\n");
    float ang = 0;
    while (1) {
        scanKeys();
        if (keysDown() & (KEY_A | KEY_B)) break;
        ang += 0.02f;
        drawPreview(ang, 1);
        swiWaitForVBlank();
    }
}

// ------------------------------------------------------------------ race logic
static float gripOf(int tire, int wx, float wear)
{
    static const float g[3][3] = { {1.0f, 0.90f, 0.55f}, {0.93f, 0.85f, 0.50f}, {0.72f, 0.80f, 1.0f} };
    return g[tire][wx] * (1.0f - 0.35f * wear);
}

static int bestTire(int wx, int i) { return wx == 2 ? 2 : (i & 1); }

static void setStats(Car *c, float top, float acc, float hnd, float brk)
{
    c->topv = (1.2f + 0.07f * top) * speedMul[selSpeed];
    c->accv = 0.006f + 0.0012f * acc;
    c->hndv = 0.035f * (0.7f + 0.06f * hnd);
    c->brkv = 0.02f + 0.003f * brk;
}

static void initCars(int mode)
{
    nCars = (mode == MODE_TRAIN || mode == MODE_MP) ? 1 : NCARS;
    memset(cars, 0, sizeof(cars));
    const CarDef *cd = &carDefs[selCar];
    const Driver *dr = &drivers[selDriver];
    for (int i = 0; i < nCars; i++) {
        Car *c = &cars[i];
        int row = i / 2, side = i & 1;
        c->idx = NSEG - 1 - row;
        float lat = side ? 2.6f : -2.6f;
        c->x = px[c->idx] + rxv[c->idx] * lat;
        c->z = pz[c->idx] + rzv[c->idx] * lat;
        c->h = atan2f(px[(c->idx + 1) % NSEG] - px[c->idx], pz[(c->idx + 1) % NSEG] - pz[c->idx]);
        c->gear = 1;
        c->bestLap = 0;
        c->lapStart = 0;
        if (i == 0) {
            c->isPlayer = 1;
            playerColors(&c->cr, &c->wr, &c->hr);   // cr,cg,cb | wr,wg,wb | hr,hg,hb are consecutive
            float w = (float)wingSize;
            setStats(c, cd->top + 0.4f * upg[0] - 0.15f * w, cd->acc + 0.4f * upg[0] + dr->acc,
                     cd->hnd + 0.4f * upg[1] + dr->hnd + 0.3f * w, cd->brk + 0.4f * upg[2] + dr->brk);
            c->tire = selTire;
            c->tireWear = dr->tire;
            c->nextTire = selTire;
        } else {
            int a = i - 1;
            c->cr = aiCol[a][0]; c->cg = aiCol[a][1]; c->cb = aiCol[a][2];
            c->wr = c->wg = c->wb = 30;
            c->hr = 240 - a * 30; c->hg = 240; c->hb = 100 + a * 30;
            setStats(c, 7.6f + 0.3f * a, 6.5f + 0.2f * (a & 1), 6.2f + 0.2f * (a % 3), 6.0f);
            c->skill = 0.92f + (rand() % 8) / 100.0f;
            c->lane = ((rand() % 7) - 3) * 1.0f;
            c->tire = bestTire(weather, i);
            c->tireWear = 1.0f;
            c->nextTire = c->tire;
        }
    }
}

static void lapEvent(Car *c)
{
    int lt = raceFrame - c->lapStart;
    c->lastLap = lt;
    if (c->bestLap == 0 || lt < c->bestLap) c->bestLap = lt;
    c->lapStart = raceFrame;
    if (c->isPlayer) {
        char t[12], b[40];
        fmtTime(t, lt);
        snprintf(b, 40, "Lap %d: %s", c->completed, t);
        say("Cast", b);
        if (c->completed == raceLaps - 1) say("Cast", "Final lap! Push now!");
        cheer = 150;
    }
    if (c->pitReq) {
        c->pitTimer = c->isPlayer ? pitFramesPlayer : 150;
        c->pitReq = 0;
        if (c->isPlayer) say("Crew", "Pit stop! Stay put...");
    }
    if (c->completed >= raceLaps && !c->finished) {
        c->finished = 1;
        c->finishT = raceFrame;
        finCount++;
        if (c->isPlayer) { say("Cast", "Chequered flag!"); cheer = 300; }
    }
}

static void trackUpdate(Car *c)
{
    int best = c->idx;
    float bd = 1e9f;
    for (int o = -2; o <= 4; o++) {
        int j = (c->idx + o + NSEG) % NSEG;
        float dx = c->x - px[j], dz = c->z - pz[j];
        float d = dx * dx + dz * dz;
        if (d < bd) { bd = d; best = j; }
    }
    int old = c->idx;
    c->idx = best;
    if (old > NSEG * 3 / 4 && best < NSEG / 4 && c->cp) { c->completed++; c->cp = 0; lapEvent(c); }
    if (best >= NSEG / 2 && best < NSEG * 3 / 4) c->cp = 1;
    float dx = c->x - px[best], dz = c->z - pz[best];
    c->lat = dx * rxv[best] + dz * rzv[best];
    float fr = (dx * rzv[best] - dz * rxv[best]) / segLen[best];
    if (fr > 0.5f) fr = 0.5f;
    if (fr < -0.5f) fr = -0.5f;
    float baseP = (float)(c->completed * NSEG + best);
    if (c->completed == 0 && !c->cp && best > NSEG / 2) baseP = (float)(best - NSEG);
    c->prog = baseP + fr;
}

static void stepCar(Car *c, float dhCmd, int accel, int brake)
{
    float grip = gripOf(c->tire, weather, c->wear);
    float w = c->hndv * grip;
    if (c->spd < 0.4f) w *= c->spd / 0.4f;
    c->h += dhCmd * w;
    if (c->pitTimer > 0) { c->spd *= 0.85f; c->pitTimer--; if (c->pitTimer == 0) { c->tire = c->nextTire; c->wear = 0; } }
    else if (accel) {
        float gm = c->topv * c->gear / 6.0f * 1.03f;
        float a = c->accv * (1.6f - 0.15f * c->gear) * (1.0f - c->spd / gm) * (0.5f + 0.5f * grip);
        if (a > 0) c->spd += a; else c->spd -= 0.01f;
    }
    if (brake) c->spd -= c->brkv * grip;
    c->spd -= c->spd * 0.0015f;
    if (c->spd < 0) c->spd = 0;
    static const float wr[3] = { 0.00019f, 0.00009f, 0.00030f };
    float r = wr[c->tire] * c->tireWear;
    if (c->tire == 2 && weather == 2) r *= 0.3f;
    c->wear += r * c->spd;
    if (c->wear > 1) c->wear = 1;
    c->x += sinf(c->h) * c->spd;
    c->z += cosf(c->h) * c->spd;
    trackUpdate(c);
    if (fabsf(c->lat) > HALFW) {
        float cap = c->topv * 0.45f;
        if (c->spd > cap) c->spd *= 0.985f;
    }
    if (fabsf(c->lat) > HALFW + 5) {
        float s = c->lat > 0 ? 1.0f : -1.0f, push = fabsf(c->lat) - (HALFW + 5);
        c->x -= rxv[c->idx] * s * push;
        c->z -= rzv[c->idx] * s * push;
        c->spd *= 0.9f;
    }
}

static void aiControl(Car *c, float *dh, int *acc, int *brk)
{
    int la = (c->idx + 3 + (int)(c->spd * 4)) % NSEG;
    float tx = px[la] + rxv[la] * c->lane, tz = pz[la] + rzv[la] * c->lane;
    float d = wrapA(atan2f(tx - c->x, tz - c->z) - c->h);
    float w = c->hndv * gripOf(c->tire, weather, c->wear) + 0.0001f;
    float v = d / w;
    *dh = v > 1 ? 1 : (v < -1 ? -1 : v);
    float k = ahead[c->idx];
    float vlim = k > 0.0001f ? w * 0.9f / k : 99.0f;
    float tgt = c->topv * c->skill;
    if (vlim < tgt) tgt = vlim;
    *acc = c->spd < tgt;
    *brk = c->spd > tgt * 1.05f;
    if (c->finished) { *acc = c->spd < c->topv * 0.4f; *brk = 0; }
    if (!c->pitReq && !c->finished && (c->wear > 0.75f || (weather == 2) != (c->tire == 2))) {
        c->pitReq = 1;
        c->nextTire = bestTire(weather, (int)(c - cars));
    }
}

static float keyOf(const Car *c) { return c->finished ? 1.0e6f - c->finishT : c->prog; }

static int posOf(int i)
{
    int p = 1;
    for (int j = 0; j < nCars; j++) if (j != i && keyOf(&cars[j]) > keyOf(&cars[i])) p++;
    return p;
}

static void showResults(int mode, int *prize)
{
    consoleClear();
    printf("\n  RACE RESULTS\n  ------------------------\n");
    for (int k = 0; k < nCars; k++) {
        char t[12] = "--";
        Car *c = &cars[finalOrder[k]];
        if (c->finished) fmtTime(t, c->finishT);
        printf("  %d. %-11s %s\n", k + 1, carName(finalOrder[k]), t);
    }
    if (prize) printf("\n  Prize money: $%d\n", *prize);
    if (mode == MODE_TOUR || mode == MODE_VS) printf("  Budget: $%d\n", money);
    printf("\n  Press A\n");
    waitA();
}

static void introScreen(int mode, int round, int rounds)
{
    const TrackDef *t = &trackDefs[trackId];
    float ang = 0.4f;
    consoleClear();
    if (mode == MODE_TOUR) printf("\n === ROUND %d of %d ===\n", round + 1, rounds);
    else printf("\n === GRAND PRIX ===\n");
    printf("\n %s Circuit - %s\n", t->name, t->country);
    printf(" Laps: %d   Speed: %s\n", raceLaps, speedName[selSpeed]);
    printf(" Weather: %s%s\n", wxName[weather], wxDynamic ? " (may change)" : "");
    printf(" Car: %s\n Driver: %s\n", carDefs[selCar].name, drivers[selDriver].name);
    printf("\n Cast: Welcome to %s! The\n  crowd is on its feet and the\n  grid is set for a great race.\n", t->name);
    printf("\n Coach: Watch tyre wear and\n  the weather. X = request pit,\n  Y = choose next tyre.\n");
    printf("\n Press A to start\n");
    while (1) {
        scanKeys();
        if (keysDown() & (KEY_A | KEY_START)) break;
        ang += 0.02f;
        drawPreview(ang, 1);
        swiWaitForVBlank();
    }
}

// returns player's finishing position (1..6), or -1 if the race was quit.
// For MODE_MP returns the player's finish time in frames (or -1).
static int runRace(int mode, int round, int rounds)
{
    srand(seedCtr * 31u + REG_VCOUNT);
    buildTrack(trackId);
    raceLaps = selLaps;
    weather = selWeather < 3 ? selWeather : rand() % 3;
    wxDynamic = (selWeather == 3);
    pitFramesPlayer = 150 - 20 * upg[3];
    introScreen(mode, round, rounds);
    initCars(mode);
    memset(msg, 0, sizeof(msg));
    for (int i = 0; i < 40; i++) { drop[i][0] = ((rand() % 480) - 240) / 100.0f; drop[i][1] = ((rand() % 440) - 220) / 100.0f; }
    raceFrame = -180; finCount = 0; cheer = 0; dIdx = -1; dTimer = 0;
    int paused = 0, hudT = 0, lastPos = nCars, coachCd = 0, mateCd = 600, playerDone = 0, doneT = 0, evT = 0;
    say("Cast", "Lights out soon...");
    while (1) {
        scanKeys();
        u32 d = keysDown(), h = keysHeld();
        Car *p = &cars[0];
        if (d & KEY_START) paused ^= 1;
        if (paused && (d & KEY_SELECT)) return -1;
        if (!paused) {
            if (d & KEY_X) { p->pitReq ^= 1; say("Crew", p->pitReq ? "Pit requested!" : "Pit cancelled."); }
            if (d & KEY_Y) { p->nextTire = (p->nextTire + 1) % 3; char b[24]; snprintf(b, 24, "Next tyre: %s", tireName[p->nextTire]); say("Crew", b); }
            if (!gearAuto) {
                if ((d & KEY_R) && p->gear < 6) p->gear++;
                if ((d & KEY_L) && p->gear > 1) p->gear--;
            }
            if (raceFrame >= 0) {
                // events: weather + debris
                if (++evT >= 900) {
                    evT = 0;
                    if (wxDynamic && rand() % 100 < 40) {
                        int nw = weather + ((rand() & 1) ? 1 : -1);
                        if (nw < 0) nw = 1;
                        if (nw > 2) nw = 1;
                        weather = nw;
                        say("Cast", weather == 2 ? "Rain is falling!" : weather == 1 ? "Clouds roll in." : "The sun is back!");
                        if (weather == 2 && p->tire != 2) say("Coach", "Rain! Pit for WET tyres!");
                        if (weather != 2 && p->tire == 2) say("Coach", "Dry now. Pit for SOFT/HARD.");
                    }
                    if (dIdx < 0 && rand() % 100 < 35) {
                        dIdx = (p->idx + 28 + rand() % 12) % NSEG;
                        dLat = ((rand() % 9) - 4) * 1.0f;
                        dTimer = 1100;
                        say("Cast", "Debris on the track!");
                    }
                }
                if (dIdx >= 0) {
                    float ddx = px[dIdx] + rxv[dIdx] * dLat, ddz = pz[dIdx] + rzv[dIdx] * dLat;
                    for (int i = 0; i < nCars; i++) {
                        float ex = cars[i].x - ddx, ez = cars[i].z - ddz;
                        if (ex * ex + ez * ez < 4.0f && cars[i].spd > 0.4f) {
                            cars[i].spd *= 0.4f;
                            if (i == 0) say("Cast", "You hit the debris!");
                        }
                    }
                    if (--dTimer <= 0) { dIdx = -1; say("Cast", "Marshals cleared the track."); }
                }
                for (int i = 0; i < nCars; i++) {
                    Car *c = &cars[i];
                    float dh; int acc, brk;
                    if (c->isPlayer && !c->finished) {
                        dh = ((h & KEY_LEFT) ? 1.0f : 0.0f) - ((h & KEY_RIGHT) ? 1.0f : 0.0f);
                        acc = (h & (KEY_A | KEY_UP)) != 0;
                        brk = (h & (KEY_B | KEY_DOWN)) != 0;
                    } else aiControl(c, &dh, &acc, &brk);
                    if (gearAuto || !c->isPlayer || c->finished) {
                        int g = 1 + (int)(c->spd / (c->topv / 6.0001f));
                        c->gear = g > 6 ? 6 : g;
                    }
                    stepCar(c, dh, acc, brk);
                }
                for (int i = 0; i < nCars; i++) for (int j = i + 1; j < nCars; j++) {   // contact
                    float ex = cars[j].x - cars[i].x, ez = cars[j].z - cars[i].z, d2 = ex * ex + ez * ez;
                    if (d2 < 7.0f && d2 > 0.0001f) {
                        float dd = sqrtf(d2), s = (2.65f - dd) * 0.5f;
                        cars[i].x -= ex / dd * s; cars[i].z -= ez / dd * s;
                        cars[j].x += ex / dd * s; cars[j].z += ez / dd * s;
                        if (cars[i].prog > cars[j].prog) cars[j].spd *= 0.98f; else cars[i].spd *= 0.98f;
                    }
                }
                // commentary
                int pos = posOf(0);
                if (pos < lastPos) {
                    char b[32]; snprintf(b, 32, "%s overtakes! P%d", carName(0), pos);
                    say("Cast", b); cheer = 120;
                } else if (pos > lastPos) say("Cast", "You lose a place!");
                lastPos = pos;
                if (coachCd > 0) coachCd--;
                if (coachCd == 0 && !p->finished) {
                    float k = ahead[p->idx];
                    float lim = k > 0.0001f ? p->hndv * gripOf(p->tire, weather, p->wear) * 0.9f / k : 99;
                    if (p->spd > lim * 1.25f) { say("Coach", "Brake! Sharp corner ahead!"); coachCd = 240; }
                    else if (p->wear > 0.7f && !p->pitReq) { say("Coach", "Tyres worn. Press X to pit."); coachCd = 600; }
                    else if (fabsf(p->lat) > HALFW) { say("Coach", "Back on the tarmac!"); coachCd = 200; }
                }
                if (--mateCd <= 0 && nCars > 1) {
                    static const char *mt[4] = { "Tyres feeling good?", "Let's finish 1-2!", "Watch the weather.", "Great pace, keep going!" };
                    say("Mate", mt[rand() % 4]);
                    mateCd = 1000;
                }
                if (cheer > 0) cheer--;
                if (p->finished && !playerDone) { playerDone = 1; doneT = 0; }
                if (playerDone) {
                    doneT++;
                    if (finCount >= nCars || doneT > 900) break;
                }
            }
            raceFrame++;
            if (raceFrame == 0) say("Cast", "GO GO GO!");
        }
        // ---- render
        float fov = 62 + p->spd * 8;
        begin3D(weather, fov);
        float shx = 0, shy = 0;
        if (fabsf(p->lat) > HALFW && p->spd > 0.3f) { shx = ((rand() % 100) - 50) / 600.0f; shy = ((rand() % 100) - 50) / 600.0f; }
        float sh = sinf(p->h), ch = cosf(p->h);
        gluLookAt(p->x - sh * 9 + shx, 3.8f + shy, p->z - ch * 9, p->x + sh * 12, 0.9f, p->z + ch * 12, 0, 1, 0);
        drawGround(p->x, p->z, weather, -0.1f);
        for (int i = p->idx - 8; i < p->idx + 45; i++) drawSeg((i + NSEG * 4) % NSEG, weather);
        drawScenery(p->idx, raceFrame);
        for (int i = 0; i < nCars; i++) drawCar(&cars[i], i == 0 ? wingSize : 1);
        if (dIdx >= 0) {
            float ddx = px[dIdx] + rxv[dIdx] * dLat, ddz = pz[dIdx] + rzv[dIdx] * dLat;
            box(ddx, 0.4f, ddz, 0.6f, 0.4f, 0.6f, 255, 120, 0);
            if (dTimer < 300) box(ddx + rxv[dIdx] * 3, 0.7f, ddz + rzv[dIdx] * 3, 1.1f, 0.7f, 2.0f, 250, 220, 0);   // cleaner truck
        }
        if (weather == 2) drawRain();
        glFlush(GL_WBUFFERING);
        // ---- HUD (bottom screen)
        if (++hudT >= 4) {
            hudT = 0;
            consoleClear();
            char t1[12], t2[12];
            fmtTime(t1, raceFrame > 0 ? raceFrame - p->lapStart : 0);
            fmtTime(t2, p->bestLap);
            int lap = p->completed + 1 > raceLaps ? raceLaps : p->completed + 1;
            printf("LAP %d/%d  POS %d/%d\n", lap, raceLaps, posOf(0), nCars);
            printf("%3d km/h  GEAR %d (%c)\n", (int)(p->spd * 190), p->gear, gearAuto ? 'A' : 'M');
            printf("TYRE %s %d%%  NEXT %s\n", tireName[p->tire], (int)(p->wear * 100), tireName[p->nextTire]);
            printf("%s%s%s\n", wxName[weather], p->pitReq ? "  PIT NEXT LAP" : "", p->pitTimer > 0 ? "  [IN PIT]" : "");
            printf("LAP %s BEST %s\n", t1, p->bestLap ? t2 : "--");
            int bar = (p->idx * 20) / NSEG;
            printf("[");
            for (int i = 0; i < 20; i++) putchar(i < bar ? '=' : (i == bar ? '>' : '-'));
            printf("]\n\n");
            for (int i = 0; i < 5; i++) printf("%s\n", msg[i]);
            if (raceFrame < 0) printf("\n      START IN %d\n", (-raceFrame) / 60 + 1);
            if (paused) printf("\n  PAUSED  START=resume\n  SELECT=quit race\n");
            consoleSetCursor(NULL, 0, 21);
            printf("A gas B brk X pit Y tyre\nL/R gear (manual) START pause");
        }
        swiWaitForVBlank();
    }
    // ---- finish
    for (int i = 0; i < nCars; i++) finalOrder[i] = i;
    for (int i = 0; i < nCars; i++) for (int j = i + 1; j < nCars; j++)
        if (keyOf(&cars[finalOrder[j]]) > keyOf(&cars[finalOrder[i]])) { int t = finalOrder[i]; finalOrder[i] = finalOrder[j]; finalOrder[j] = t; }
    int ppos = 1;
    for (int i = 0; i < nCars; i++) if (finalOrder[i] == 0) ppos = i + 1;
    int prize = 0;
    if (mode == MODE_VS || mode == MODE_TOUR) { prize = prizeTable[ppos - 1]; money += prize; }
    showResults(mode, (mode == MODE_VS || mode == MODE_TOUR) ? &prize : NULL);
    return mode == MODE_MP ? cars[0].finishT : ppos;
}

// ------------------------------------------------------------------ modes
static void trophyScene(void)
{
    consoleClear();
    printf("\n\n\n     * * * CHAMPION! * * *\n\n   You won the %s!\n   Bonus prize: $1000\n\n   The crowd goes wild!\n\n   Press A\n", lastCup);
    float ang = 0;
    while (1) {
        scanKeys();
        if (keysDown() & (KEY_A | KEY_START)) break;
        ang += 0.03f;
        cheer = 10;
        begin3D(0, 55);
        gluLookAt(0, 3.5f, -10, 0, 1.8f, 0, 0, 1, 0);
        drawGround(0, 0, 1, -0.1f);
        glPushMatrix();
        glRotatef(ang * 57.3f, 0, 1, 0);
        box(0, 0.4f, 0, 1.6f, 0.4f, 1.6f, 120, 70, 30);
        box(0, 1.3f, 0, 0.3f, 0.6f, 0.3f, 240, 200, 40);
        box(0, 2.6f, 0, 1.0f, 0.7f, 1.0f, 250, 210, 50);
        box(-1.2f, 2.7f, 0, 0.15f, 0.4f, 0.15f, 250, 210, 50);
        box(1.2f, 2.7f, 0, 0.15f, 0.4f, 0.15f, 250, 210, 50);
        glPopMatrix(1);
        glFlush(GL_WBUFFERING);
        swiWaitForVBlank();
    }
    money += 1000;
}

static void playTournament(void)
{
    if (!setupScreen(MODE_TOUR)) return;
    int len = cupLen[selCup], pts[NCARS];
    memset(pts, 0, sizeof(pts));
    for (int r = 0; r < len; r++) {
        trackId = cupTracks[selCup][r];
        int pos = runRace(MODE_TOUR, r, len);
        if (pos < 0) return;
        for (int k = 0; k < NCARS; k++) pts[finalOrder[k]] += ptsTable[k];
        consoleClear();
        printf("\n  STANDINGS after round %d/%d\n  ---------------------\n", r + 1, len);
        int o[NCARS];
        for (int i = 0; i < NCARS; i++) o[i] = i;
        for (int i = 0; i < NCARS; i++) for (int j = i + 1; j < NCARS; j++) if (pts[o[j]] > pts[o[i]]) { int t = o[i]; o[i] = o[j]; o[j] = t; }
        for (int i = 0; i < NCARS; i++) printf("  %d. %-12s %3d pts\n", i + 1, carName(o[i]), pts[o[i]]);
        printf("\n  Press A\n");
        waitA();
    }
    snprintf(lastCup, sizeof(lastCup), "%s", cupNames[selCup]);
    memcpy(lastPts, pts, sizeof(pts));
    lastLen = len;
    haveStand = 1;
    int top = 1;
    for (int i = 1; i < NCARS; i++) if (pts[i] >= pts[0]) top = 0;
    if (top) trophyScene();
}

static void playMulti(void)
{
    if (!setupScreen(MODE_MP)) return;
    trackId = selTrack;
    int t[2];
    for (int p = 0; p < 2; p++) {
        consoleClear();
        printf("\n\n  PASS & PLAY (1 DS)\n\n  PLAYER %d, get ready!\n  Best total time wins.\n\n  Press A\n", p + 1);
        waitA();
        t[p] = runRace(MODE_MP, 0, 1);
        if (t[p] < 0) return;
    }
    char a[12], b[12];
    fmtTime(a, t[0]); fmtTime(b, t[1]);
    consoleClear();
    printf("\n  MULTIPLAYER RESULT\n\n  Player 1: %s\n  Player 2: %s\n\n  %s\n\n  Press A\n", a, b,
           t[0] < t[1] ? "PLAYER 1 WINS!" : t[1] < t[0] ? "PLAYER 2 WINS!" : "DRAW!");
    waitA();
}

int main(void)
{
    consoleDemoInit();
    videoSetMode(MODE_0_3D);
    glInit();
    glEnable(GL_ANTIALIAS);
    glClearPolyID(63);
    glClearDepth(0x7FFF);
    glViewport(0, 0, 255, 191);
    srand(1234);

    static const char *menu[6] = { "VS CPU RACE", "TOURNAMENT (cups)", "TRAINING", "MULTIPLAYER (2P)", "GARAGE / TEAM", "MY CHAMPIONSHIP" };
    int sel = 0;
    while (1) {
        sel = pick("F1 RACING 3D", menu, 6, sel, 0);
        buildTrack(0);
        switch (sel) {
        case 0: if (setupScreen(MODE_VS)) { trackId = selTrack; runRace(MODE_VS, 0, 1); } break;
        case 1: playTournament(); break;
        case 2: if (setupScreen(MODE_TRAIN)) { trackId = selTrack; runRace(MODE_TRAIN, 0, 1); } break;
        case 3: playMulti(); break;
        case 4: garageScreen(); break;
        case 5: standingsScreen(); break;
        }
    }
    return 0;
}
