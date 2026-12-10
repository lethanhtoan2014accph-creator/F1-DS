// F1 2009 - Nintendo DS (BlocksDS / libnds)
// 17 circuits, 20 drivers in 10 teams, cups, tuning, weather + tyres,
// 3D cars, graphic bottom-screen HUD, studio-style intro, podium, crowd, crew.

#include <nds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define PI      3.14159265f
#define NSEG    160
#define NCARS   20
#define NTRK    17
#define NTEAM   10
#define NCUP    7
#define TS      0.25f
#define HALFW   7.0f
#define POLYMAX 1300
#define AT(x, y) printf("\x1b[%d;%dH", (y), (x))

enum { MODE_VS, MODE_TOUR, MODE_TRAIN, MODE_MP };
enum { C_BG = 1, C_WHITE, C_GRAY, C_RED, C_YEL, C_GREEN, C_BLUE, C_ORANGE, C_CYAN, C_BLACK, C_PANEL, C_MAG, C_DRED };

// ------------------------------------------------------------------ data
typedef struct { const char *name; u8 r, g, b; float power; } TeamDef;
static const TeamDef teams[NTEAM] = {
    { "Scarlet Racing", 215, 25, 25, 9.2f },  { "Silver Arrow GP", 190, 190, 205, 9.0f },
    { "Azure Bull",     30, 60, 200, 8.8f },  { "Papaya Works",    255, 130, 0, 8.4f },
    { "Emerald Motor",  20, 150, 80, 8.0f },  { "Yellow Hornet",   250, 220, 0, 7.6f },
    { "Violet Storm",   140, 60, 200, 7.3f }, { "Black Mamba",     45, 45, 52, 7.0f },
    { "White Tiger",    235, 235, 240, 6.7f}, { "Teal Dolphin",    0, 170, 170, 6.4f },
};

typedef struct { const char *name, *nat; float acc, hnd, brk, tire; u8 skin, rating; } Driver;
static const Driver drv[NCARS] = {
    { "Luca Fiore", "ITA", 1.2f, 0.0f, 0.0f, 1.00f, 0, 92 },  { "Marco Bellini", "ITA", 0.0f, 0.8f, 0.6f, 1.00f, 1, 86 },
    { "Oliver Hayes", "GBR", 0.6f, 0.6f, 0.0f, 0.90f, 0, 95 }, { "Jack Rowan", "GBR", 0.0f, 1.0f, 0.4f, 1.00f, 2, 84 },
    { "Max Brandt", "GER", 0.0f, 0.0f, 1.2f, 1.00f, 0, 97 },   { "Felix Aumann", "AUT", 0.8f, 0.4f, 0.0f, 1.00f, 1, 88 },
    { "Kenji Sato", "JPN", 0.0f, 1.2f, 0.0f, 1.00f, 2, 90 },   { "Ryo Tanaka", "JPN", 0.4f, 0.6f, 0.4f, 0.80f, 2, 82 },
    { "Pablo Ortega", "ESP", 0.6f, 0.0f, 0.6f, 1.00f, 1, 87 }, { "Diego Salas", "BRA", 1.0f, 0.2f, 0.0f, 1.10f, 3, 83 },
    { "Minh Tran", "VIE", 0.0f, 0.3f, 0.0f, 0.65f, 2, 85 },    { "Alex Moreau", "FRA", 0.5f, 0.8f, 0.0f, 1.00f, 0, 86 },
    { "Nico Larsen", "DEN", 0.3f, 0.3f, 0.3f, 0.85f, 0, 81 },  { "Sven Aalto", "FIN", 0.0f, 0.9f, 0.5f, 0.90f, 0, 89 },
    { "Carlos Mendes", "BRA", 0.9f, 0.3f, 0.3f, 1.00f, 3, 80 },{ "Andre Silva", "POR", 0.2f, 0.5f, 0.2f, 0.90f, 1, 78 },
    { "Tom Wallace", "AUS", 0.4f, 0.4f, 0.6f, 0.95f, 0, 88 },  { "Liam Carter", "CAN", 0.6f, 0.2f, 0.2f, 1.00f, 1, 79 },
    { "Ivan Petrov", "RUS", 0.2f, 0.2f, 0.8f, 1.00f, 0, 77 },  { "Jan Kowal", "POL", 0.3f, 0.6f, 0.1f, 0.90f, 1, 75 },
};
static const u8 skinCol[4][3] = { {240, 200, 170}, {210, 160, 120}, {150, 100, 70}, {100, 65, 45} };

typedef struct { const char *name, *style; int top, acc, hnd, brk; u8 r, g, b; } CarDef;
static const CarDef carDefs[4] = {
    { "F1 Team Car", "Formula One", 0, 0, 0, 0, 0, 0, 0 },
    { "Ferrari",     "Italian classic", 8, 8, 7, 7, 215, 25, 25 },
    { "Lamborghini", "Raging bull",     9, 7, 6, 6, 240, 190, 0 },
    { "Bugatti",     "Hyper speed",    10, 6, 5, 6, 25, 70, 210 },
};
static const u8 paintCol[7][3] = { {0,0,0}, {230,30,30}, {250,120,0}, {240,220,0}, {40,190,60}, {40,110,240}, {170,50,220} };
static const char *paintName[7] = { "Stock", "Red", "Orange", "Yellow", "Green", "Blue", "Purple" };

typedef struct { const char *name, *country; float R, a1, p1, a2, p2, a3, p3; } TrackDef;
static const TrackDef trackDefs[NTRK] = {
    { "Melbourne",   "Australia", 270, 0.12f, 0.4f, 0.07f, 1.2f, 0.03f, 0.9f },
    { "Sepang",      "Malaysia",  280, 0.14f, 1.0f, 0.09f, 2.1f, 0.03f, 0.2f },
    { "Shanghai",    "China",     260, 0.15f, 2.2f, 0.10f, 0.6f, 0.04f, 1.7f },
    { "Sakhir",      "Bahrain",   250, 0.13f, 0.7f, 0.08f, 1.7f, 0.05f, 2.4f },
    { "Catalunya",   "Spain",     275, 0.11f, 1.5f, 0.09f, 0.3f, 0.04f, 1.1f },
    { "Monaco",      "Monaco",    190, 0.18f, 0.5f, 0.12f, 2.0f, 0.05f, 1.0f },
    { "Istanbul",    "Turkey",    265, 0.16f, 2.6f, 0.07f, 1.4f, 0.04f, 0.4f },
    { "Silverstone", "UK",        280, 0.12f, 0.8f, 0.08f, 2.5f, 0.05f, 1.6f },
    { "Nurburgring", "Germany",   255, 0.13f, 1.9f, 0.10f, 0.9f, 0.03f, 2.0f },
    { "Hungaroring", "Hungary",   215, 0.17f, 0.2f, 0.11f, 1.6f, 0.05f, 2.8f },
    { "Valencia",    "Europe",    260, 0.12f, 2.9f, 0.09f, 2.2f, 0.04f, 0.6f },
    { "Spa",         "Belgium",   310, 0.15f, 1.1f, 0.07f, 0.5f, 0.03f, 1.3f },
    { "Monza",       "Italy",     300, 0.10f, 0.0f, 0.06f, 1.0f, 0.02f, 0.5f },
    { "Marina Bay",  "Singapore", 215, 0.16f, 1.7f, 0.11f, 2.4f, 0.05f, 0.9f },
    { "Suzuka",      "Japan",     260, 0.16f, 1.2f, 0.10f, 0.3f, 0.04f, 2.2f },
    { "Interlagos",  "Brazil",    235, 0.15f, 0.6f, 0.12f, 1.9f, 0.04f, 1.5f },
    { "Yas Marina",  "Abu Dhabi", 270, 0.13f, 2.3f, 0.08f, 0.8f, 0.05f, 2.6f },
};

typedef struct { const char *name; int n; int t[17]; } Cup;
static const Cup cups[NCUP] = {
    { "Rookie Cup",          3, { 0, 12, 7 } },
    { "Europe Cup",          6, { 4, 5, 7, 8, 9, 12 } },
    { "Asia-Pacific Cup",    5, { 0, 1, 2, 13, 14 } },
    { "Street & Night Cup",  3, { 5, 13, 16 } },
    { "Classic Legends Cup", 4, { 12, 11, 7, 14 } },
    { "Sun & Speed Cup",     4, { 3, 16, 6, 15 } },
    { "World Champ 2009",   17, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 } },
};
static const int ptsTable[8] = { 10, 8, 6, 5, 4, 3, 2, 1 };
static const int prizeTable[8] = { 400, 300, 230, 180, 140, 100, 70, 50 };

static const char *tireName[3] = { "SOFT", "HARD", "WET" };
static const char *wxName[3] = { "Sunny", "Cloudy", "Rain" };
static const char *speedName[3] = { "Slow", "Normal", "Fast" };
static const float speedMul[3] = { 0.85f, 1.0f, 1.15f };

// ------------------------------------------------------------------ state
static int selTeam = 0, selSub = 0, selCar = 0, selTrack = 0, selTire = 0, selWeather = 3;
static int selSpeed = 1, gearAuto = 1, selLaps = 3, selCup = 0, paint = 0, wingSize = 1;
static int money = 500, upg[4];
static int haveStand = 0, lastPts[NCARS], lastLen = 0;
static char lastCup[28] = "";

typedef struct {
    float x, z, h, spd, prog, wear, lat, lane, topv, accv, hndv, brkv, skill, tireWear;
    int idx, completed, cp, tire, gear, pitTimer, finished, finishT, pitReq, nextTire;
    int isPlayer, lapStart, bestLap, lastLap, dr, team, kind, offT;
} Car;

static Car cars[NCARS];
static int nCars = NCARS;
static int carDriver[NCARS];
static char code3[NCARS][4];
static int raceFrame, raceLaps, finCount, weather, wxDynamic, pitFramesPlayer;
static int finalOrder[NCARS], order[NCARS], posArr[NCARS], trackId, cheer;
static int dIdx = -1, dTimer = 0;
static float dLat = 0;
static unsigned seedCtr = 1;
static int polyCount;
static float px[NSEG], pz[NSEG], rxv[NSEG], rzv[NSEG], segLen[NSEG], ahead[NSEG], hdA[NSEG];
static u8 mmx[NSEG], mmy[NSEG];
static char msg[4][33];
static float drop[40][2];

typedef struct { float mx, mz; s16 v[6][4][3]; } SegGfx;
static SegGfx sg[NSEG];
static s16 octX[8], octZ[8];

// ------------------------------------------------------------------ helpers
static float fsin(float a) { return sinLerp((s16)(int)(a * 5215.19f)) / 4096.0f; }
static float fcos(float a) { return cosLerp((s16)(int)(a * 5215.19f)) / 4096.0f; }

static void say(const char *who, const char *t)
{
    memmove(msg[0], msg[1], 33 * 3);
    snprintf(msg[3], 33, "%s: %s", who, t);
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

static const char *carName(int i) { return drv[carDriver[i]].name; }

static void makeCodes(void)
{
    for (int i = 0; i < NCARS; i++) {
        const char *n = drv[i].name, *s = strrchr(n, ' ');
        s = s ? s + 1 : n;
        for (int k = 0; k < 3; k++) code3[i][k] = (s[k] >= 'a' && s[k] <= 'z') ? s[k] - 32 : (s[k] ? s[k] : ' ');
        code3[i][3] = 0;
    }
}

static void firstName(char *o, const char *n)
{
    int k = 0;
    while (n[k] && n[k] != ' ' && k < 12) { o[k] = n[k]; k++; }
    o[k] = 0;
}

static void assignDrivers(void)
{
    int pd = selTeam * 2 + selSub, k = 0;
    carDriver[0] = pd;
    for (int d = 0; d < NCARS; d++) if (d != pd) carDriver[++k] = d;
}

// ------------------------------------------------------------------ bottom screen bitmap (drawn in RAM, DMA to VRAM)
static u8 sb[256 * 192] __attribute__((aligned(4)));
static u8 *subGfx;

static void sbClear(int c) { memset(sb, c, sizeof(sb)); }
static void sbFlush(void) { dmaCopy(sb, subGfx, sizeof(sb)); }

static void sbRect(int x, int y, int w, int h, int c)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > 256) w = 256 - x;
    if (y + h > 192) h = 192 - y;
    if (w <= 0 || h <= 0) return;
    for (int j = 0; j < h; j++) memset(&sb[(y + j) * 256 + x], c, w);
}

static void sbLine(int x0, int y0, int x1, int y1, int c)
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1, dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, e = dx + dy;
    while (1) {
        if (x0 >= 0 && x0 < 256 && y0 >= 0 && y0 < 192) sb[y0 * 256 + x0] = c;
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * e;
        if (e2 >= dy) { e += dy; x0 += sx; }
        if (e2 <= dx) { e += dx; y0 += sy; }
    }
}

static void sbCircle(int cx, int cy, int r, int c)
{
    for (int y = -r; y <= r; y++) {
        int w = (int)sqrtf((float)(r * r - y * y));
        sbRect(cx - w, cy + y, 2 * w + 1, 1, c);
    }
}

static void sbBigText(int x, int y, int s, int slant, const char *t, int c)
{
    static const char *G[6][7] = {
        { "#####", "#....", "#....", "####.", "#....", "#....", "#...." },   // F
        { "..#..", ".##..", "#.#..", "..#..", "..#..", "..#..", "#####" },   // 1
        { ".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####" },   // 2
        { ".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###." },   // 0
        { ".###.", "#...#", "#...#", ".####", "....#", "...#.", ".##.." },   // 9
        { "", "", "", "", "", "", "" } };
    for (; *t; t++, x += 6 * s + 2) {
        int g = *t == 'F' ? 0 : *t == '1' ? 1 : *t == '2' ? 2 : *t == '0' ? 3 : *t == '9' ? 4 : 5;
        if (g == 5) continue;
        for (int r = 0; r < 7; r++)
            for (int k = 0; k < 5; k++)
                if (G[g][r][k] == '#') sbRect(x + k * s + (6 - r) * slant * s / 6, y + r * s, s, s, c);
    }
}

static void initSubPalette(void)
{
    static const u8 c[14][3] = { {0,0,0}, {8,10,26}, {245,245,245}, {120,120,130}, {225,30,30}, {255,210,40}, {50,200,70},
                                 {50,110,240}, {255,130,0}, {0,200,200}, {16,16,18}, {36,40,58}, {200,60,220}, {150,20,20} };
    for (int i = 1; i < 14; i++) BG_PALETTE_SUB[i] = RGB15(c[i][0] >> 3, c[i][1] >> 3, c[i][2] >> 3);
    for (int t = 0; t < NTEAM; t++) BG_PALETTE_SUB[32 + t] = RGB15(teams[t].r >> 3, teams[t].g >> 3, teams[t].b >> 3);
}

static void menuBackdrop(void)
{
    sbClear(C_BG);
    sbRect(0, 0, 256, 14, C_RED);
    for (int x = 0; x < 256; x += 8) {
        sbRect(x, 14, 4, 4, C_WHITE); sbRect(x + 4, 18, 4, 4, C_WHITE);
        sbRect(x + 4, 14, 4, 4, C_BLACK); sbRect(x, 18, 4, 4, C_BLACK);
    }
    sbRect(0, 188, 256, 4, C_RED);
    sbBigText(214, 3, 1, 1, "F1", C_WHITE);
    sbFlush();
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
    float k[NSEG];
    for (int i = 0; i < NSEG; i++) {
        int j = (i + 1) % NSEG;
        float dx = px[j] - px[i], dz = pz[j] - pz[i], l = sqrtf(dx * dx + dz * dz);
        segLen[i] = l;
        hdA[i] = atan2f(dx, dz);
        rxv[i] = -dz / l;
        rzv[i] = dx / l;
    }
    for (int i = 0; i < NSEG; i++) k[i] = fabsf(wrapA(hdA[(i + 1) % NSEG] - hdA[i])) / segLen[i];
    for (int i = 0; i < NSEG; i++) {
        float m = 0;
        for (int o = 0; o < 8; o++) if (k[(i + o) % NSEG] > m) m = k[(i + o) % NSEG];
        ahead[i] = m;
    }
    // precomputed geometry (road, kerbs, run-offs, pit lane) in local 1/4 scale
    static const float Q[6][2][2] = {   // [quad][edge a, edge b] lateral offsets (negative = left)
        { {-HALFW, HALFW}, {0, 0} }, { {-HALFW - 1.8f, -HALFW}, {0, 0} }, { {HALFW, HALFW + 1.8f}, {0, 0} },
        { {-HALFW - 7.8f, -HALFW - 1.8f}, {0, 0} }, { {HALFW + 1.8f, HALFW + 7.8f}, {0, 0} },
        { {HALFW + 8.5f, HALFW + 16.0f}, {0, 0} } };
    static const float Y[6] = { 0, 0.05f, 0.05f, -0.05f, -0.05f, 0.0f };
    for (int i = 0; i < NSEG; i++) {
        int j = (i + 1) % NSEG;
        float mx = (px[i] + px[j]) * 0.5f, mz = (pz[i] + pz[j]) * 0.5f;
        sg[i].mx = mx; sg[i].mz = mz;
        for (int q = 0; q < 6; q++) {
            float a = Q[q][0][0], b = Q[q][0][1];
            float X[4] = { px[i] + rxv[i] * a, px[j] + rxv[j] * a, px[j] + rxv[j] * b, px[i] + rxv[i] * b };
            float Z[4] = { pz[i] + rzv[i] * a, pz[j] + rzv[j] * a, pz[j] + rzv[j] * b, pz[i] + rzv[i] * b };
            for (int v = 0; v < 4; v++) {
                sg[i].v[q][v][0] = floattov16((X[v] - mx) * TS);
                sg[i].v[q][v][1] = floattov16(Y[q] * TS);
                sg[i].v[q][v][2] = floattov16((Z[v] - mz) * TS);
            }
        }
    }
    // minimap
    float minx = 1e9f, maxx = -1e9f, minz = 1e9f, maxz = -1e9f;
    for (int i = 0; i < NSEG; i++) {
        if (px[i] < minx) minx = px[i];
        if (px[i] > maxx) maxx = px[i];
        if (pz[i] < minz) minz = pz[i];
        if (pz[i] > maxz) maxz = pz[i];
    }
    float s = 110.0f / ((maxx - minx) > (maxz - minz) ? (maxx - minx) : (maxz - minz));
    float ox = 60 - (maxx - minx) * s * 0.5f, oy = 60 - (maxz - minz) * s * 0.5f;
    for (int i = 0; i < NSEG; i++) {
        mmx[i] = (u8)(ox + (px[i] - minx) * s);
        mmy[i] = (u8)(oy + (pz[i] - minz) * s);
    }
    for (int a = 0; a < 8; a++) {
        float an = 2 * PI * a / 8;
        octX[a] = (s16)(cosf(an) * 4 * 4096.0f);
        octZ[a] = (s16)(sinf(an) * 4 * 4096.0f);
    }
}

static void sbTrackMap(int ox, int oy, int col)
{
    for (int i = 0; i < NSEG; i++) {
        int j = (i + 1) % NSEG;
        sbLine(ox + mmx[i], oy + mmy[i], ox + mmx[j], oy + mmy[j], col);
        sbLine(ox + mmx[i] + 1, oy + mmy[i], ox + mmx[j] + 1, oy + mmy[j], col);
    }
    sbRect(ox + mmx[0] - 2, oy + mmy[0] - 2, 5, 5, C_WHITE);
}

// ------------------------------------------------------------------ 3D drawing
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
    polyCount += 5;
}

static void person(float x, float z, float rot, const u8 *sh, const u8 *cap, int skin, int pose)
{
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(rot, 0, 1, 0);
    box(-0.14f, 0.42f, 0, 0.1f, 0.42f, 0.1f, 30, 30, 45);
    box(0.14f, 0.42f, 0, 0.1f, 0.42f, 0.1f, 30, 30, 45);
    box(0, 1.1f, 0, 0.27f, 0.36f, 0.15f, sh[0], sh[1], sh[2]);
    if (pose) {
        box(-0.37f, 1.55f, 0, 0.07f, 0.3f, 0.07f, sh[0], sh[1], sh[2]);
        box(0.37f, 1.55f, 0, 0.07f, 0.3f, 0.07f, sh[0], sh[1], sh[2]);
    } else {
        box(-0.37f, 1.05f, 0, 0.07f, 0.33f, 0.07f, sh[0], sh[1], sh[2]);
        box(0.37f, 1.05f, 0, 0.07f, 0.33f, 0.07f, sh[0], sh[1], sh[2]);
    }
    box(0, 1.7f, 0, 0.14f, 0.14f, 0.14f, skinCol[skin][0], skinCol[skin][1], skinCol[skin][2]);
    box(0, 1.88f, 0, 0.15f, 0.05f, 0.15f, cap[0], cap[1], cap[2]);
    glPopMatrix(1);
}

static void drawF1(const u8 *b, const u8 *w, const u8 *h, int wsz, int lod)
{
    int d0 = b[0] * 70 / 100, d1 = b[1] * 70 / 100, d2 = b[2] * 70 / 100;
    if (lod) {
        box(0, 0.5f, 0.3f, 0.5f, 0.3f, 2.2f, b[0], b[1], b[2]);
        box(0, 0.2f, 3.3f, 1.2f, 0.05f, 0.3f, w[0], w[1], w[2]);
        box(0, 1.1f, -2.4f, 0.95f, 0.15f, 0.3f, w[0], w[1], w[2]);
        box(0, 0.33f, 2.0f, 1.2f, 0.33f, 0.3f, 22, 22, 24);
        box(0, 0.36f, -1.8f, 1.3f, 0.36f, 0.35f, 22, 22, 24);
        return;
    }
    box(0, 0.55f, 0.2f, 0.42f, 0.28f, 1.8f, b[0], b[1], b[2]);          // monocoque
    box(0, 0.28f, 0.1f, 0.7f, 0.1f, 2.3f, 30, 30, 34);                  // floor
    box(0, 0.42f, 2.3f, 0.2f, 0.16f, 1.0f, b[0], b[1], b[2]);           // nose
    box(0, 0.34f, 3.2f, 0.1f, 0.1f, 0.35f, b[0], b[1], b[2]);           // nose tip
    box(-0.75f, 0.46f, -0.2f, 0.3f, 0.24f, 1.0f, d0, d1, d2);           // sidepods
    box(0.75f, 0.46f, -0.2f, 0.3f, 0.24f, 1.0f, d0, d1, d2);
    box(0, 0.98f, -0.9f, 0.24f, 0.28f, 0.9f, b[0], b[1], b[2]);         // engine cover
    box(0, 1.3f, -1.5f, 0.04f, 0.22f, 0.6f, b[0], b[1], b[2]);          // shark fin
    box(0, 1.15f, -0.35f, 0.18f, 0.1f, 0.2f, 20, 20, 20);               // airbox
    box(0, 0.85f, 0.55f, 0.26f, 0.1f, 0.45f, 15, 15, 15);               // cockpit
    box(0, 1.0f, 0.45f, 0.16f, 0.16f, 0.16f, h[0], h[1], h[2]);         // helmet
    box(0, 0.14f, 3.35f, 1.25f, 0.04f, 0.28f, w[0], w[1], w[2]);        // front wing
    box(0, 0.26f, 3.15f, 1.0f, 0.03f, 0.18f, w[0], w[1], w[2]);
    box(-1.27f, 0.28f, 3.3f, 0.03f, 0.18f, 0.3f, d0, d1, d2);
    box(1.27f, 0.28f, 3.3f, 0.03f, 0.18f, 0.3f, d0, d1, d2);
    box(0, 1.05f, -2.45f, 0.95f, 0.04f + 0.02f * wsz, 0.3f, w[0], w[1], w[2]);   // rear wing
    box(0, 1.28f + 0.03f * wsz, -2.5f, 0.95f, 0.04f, 0.2f, w[0], w[1], w[2]);
    box(-0.97f, 1.1f, -2.45f, 0.03f, 0.3f, 0.36f, d0, d1, d2);
    box(0.97f, 1.1f, -2.45f, 0.03f, 0.3f, 0.36f, d0, d1, d2);
    box(0, 0.2f, -2.7f, 0.6f, 0.1f, 0.25f, 20, 20, 24);                 // diffuser
    box(-1.0f, 0.33f, 2.0f, 0.22f, 0.33f, 0.33f, 22, 22, 24);           // wheels
    box(1.0f, 0.33f, 2.0f, 0.22f, 0.33f, 0.33f, 22, 22, 24);
    box(-1.05f, 0.36f, -1.8f, 0.3f, 0.36f, 0.36f, 22, 22, 24);
    box(1.05f, 0.36f, -1.8f, 0.3f, 0.36f, 0.36f, 22, 22, 24);
    box(-1.24f, 0.33f, 2.0f, 0.02f, 0.18f, 0.18f, 170, 170, 180);       // rims
    box(1.24f, 0.33f, 2.0f, 0.02f, 0.18f, 0.18f, 170, 170, 180);
    box(-1.36f, 0.36f, -1.8f, 0.02f, 0.2f, 0.2f, 170, 170, 180);
    box(1.36f, 0.36f, -1.8f, 0.02f, 0.2f, 0.2f, 170, 170, 180);
}

static void drawSuper(const u8 *b, int lod)
{
    box(0, 0.5f, 0, 0.95f, 0.3f, 2.3f, b[0], b[1], b[2]);
    box(0, 0.35f, 0, 1.0f, 0.1f, 2.3f, 25, 25, 28);
    box(-1.0f, 0.4f, 1.5f, 0.2f, 0.4f, 0.45f, 22, 22, 24);
    box(1.0f, 0.4f, 1.5f, 0.2f, 0.4f, 0.45f, 22, 22, 24);
    box(-1.0f, 0.42f, -1.5f, 0.22f, 0.42f, 0.5f, 22, 22, 24);
    box(1.0f, 0.42f, -1.5f, 0.22f, 0.42f, 0.5f, 22, 22, 24);
    if (lod) return;
    box(0, 0.98f, -0.2f, 0.7f, 0.24f, 1.0f, 30, 45, 70);               // cabin glass
    box(0, 0.75f, 1.45f, 0.85f, 0.08f, 0.8f, b[0], b[1], b[2]);        // hood
    box(-0.6f, 0.55f, 2.3f, 0.2f, 0.08f, 0.04f, 255, 250, 200);        // headlights
    box(0.6f, 0.55f, 2.3f, 0.2f, 0.08f, 0.04f, 255, 250, 200);
    box(-0.6f, 0.6f, -2.3f, 0.2f, 0.06f, 0.04f, 230, 20, 20);          // tail lights
    box(0.6f, 0.6f, -2.3f, 0.2f, 0.06f, 0.04f, 230, 20, 20);
    box(0, 1.1f, -2.2f, 0.9f, 0.04f, 0.22f, b[0] / 2, b[1] / 2, b[2] / 2);   // spoiler
    box(-0.7f, 0.9f, -2.2f, 0.04f, 0.2f, 0.08f, 30, 30, 30);
    box(0.7f, 0.9f, -2.2f, 0.04f, 0.2f, 0.08f, 30, 30, 30);
}

static void drawCarModel(float x, float z, float h, int kind, const u8 *b, const u8 *w, const u8 *hm, int wsz, int lod)
{
    glPushMatrix();
    glTranslatef(x, 0, z);
    glRotatef(h * 180.0f / PI, 0, 1, 0);
    if (kind == 0) drawF1(b, w, hm, wsz, lod); else drawSuper(b, lod);
    glPopMatrix(1);
}

static void playerColors(u8 *body, u8 *wing, u8 *helm)
{
    if (paint) { body[0] = paintCol[paint][0]; body[1] = paintCol[paint][1]; body[2] = paintCol[paint][2]; }
    else if (selCar == 0) { body[0] = teams[selTeam].r; body[1] = teams[selTeam].g; body[2] = teams[selTeam].b; }
    else { body[0] = carDefs[selCar].r; body[1] = carDefs[selCar].g; body[2] = carDefs[selCar].b; }
    wing[0] = wing[1] = wing[2] = 235;
    helm[0] = 255 - selSub * 200; helm[1] = 230; helm[2] = 40 + selSub * 150;
}

static void begin3D(int wx, float fov)
{
    static const u8 g[3][3] = { {6, 19, 6}, {5, 15, 6}, {3, 10, 5} };
    glClearColor(g[wx][0], g[wx][1], g[wx][2], 31);
    glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(1));
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(fov, 256.0f / 192.0f, 1.0f, 500.0f);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    polyCount = 0;
}

static void drawSky(float cx, float cz, int wx, int frame)
{
    static const u8 lowc[3][3] = { {175, 210, 245}, {185, 190, 200}, {120, 125, 135} };
    static const u8 hic[3][3] = { {50, 110, 225}, {115, 125, 150}, {65, 70, 85} };
    glPushMatrix();
    glTranslatef(cx, 0, cz);
    glScalef(100, 100, 100);
    glBegin(GL_QUADS);
    for (int k = 0; k < 8; k++) {
        int j = (k + 1) & 7;
        glColor3b(lowc[wx][0], lowc[wx][1], lowc[wx][2]);
        glVertex3v16(octX[k], -205, octZ[k]); glVertex3v16(octX[j], -205, octZ[j]);
        glColor3b(hic[wx][0], hic[wx][1], hic[wx][2]);
        glVertex3v16(octX[j], 18432, octZ[j]); glVertex3v16(octX[k], 18432, octZ[k]);
    }
    glEnd();
    glPopMatrix(1);
    polyCount += 8;
    int cc = wx == 2 ? 120 : 250;
    for (int c = 0; c < 6; c++) {                                   // clouds
        float a = c * 1.047f + frame * 0.0004f;
        box(cx + fsin(a) * 320, 150 + (c & 1) * 40, cz + fcos(a) * 320, 60, 6, 25, cc, cc, cc + 5);
    }
    for (int m = 0; m < 7; m++) {                                    // mountains
        float a = m * 0.9f + 0.4f;
        box(cx + fsin(a) * 390, 14, cz + fcos(a) * 390, 55, 14 + (m % 3) * 6, 32, 70 + m * 5, 100, 90 - m * 4);
    }
}

static void drawSeg(int i, int wx)
{
    SegGfx *s = &sg[i];
    glPushMatrix();
    glTranslatef(s->mx, 0, s->mz);
    glScalef(4, 4, 4);
    glBegin(GL_QUADS);
    for (int q = 0; q < 5; q++) {
        if (q == 0) {
            int base = (wx == 2 ? 50 : 92) + ((i & 1) ? 6 : 0);
            if (i == 0) glColor3b(245, 245, 245); else glColor3b(base, base, base + 5);
        } else if (q < 3) { if (i & 1) glColor3b(210, 25, 25); else glColor3b(240, 240, 240); }
        else if ((i / 6) & 1) glColor3b(185, 165, 110); else glColor3b(40, 135, 45);
        for (int v = 0; v < 4; v++) glVertex3v16(s->v[q][v][0], s->v[q][v][1], s->v[q][v][2]);
    }
    if (i >= NSEG - 10 || i < 10) {                                  // pit lane
        glColor3b(70, 70, 76);
        for (int v = 0; v < 4; v++) glVertex3v16(s->v[5][v][0], s->v[5][v][1], s->v[5][v][2]);
    }
    glEnd();
    glPopMatrix(1);
    polyCount += 6;
}

static void drawGantry(void)
{
    glPushMatrix();
    glTranslatef(px[0], 0, pz[0]);
    glRotatef(hdA[0] * 180.0f / PI, 0, 1, 0);
    box(-HALFW - 2.5f, 3.5f, 0, 0.4f, 3.5f, 0.4f, 120, 120, 128);
    box(HALFW + 2.5f, 3.5f, 0, 0.4f, 3.5f, 0.4f, 120, 120, 128);
    box(0, 7.2f, 0, HALFW + 3, 0.7f, 0.5f, 50, 50, 58);
    int lit = raceFrame < 0 ? 1 + (raceFrame + 180) / 36 : 0;
    for (int l = 0; l < 5; l++) {
        if (l < lit) box(-4 + l * 2.0f, 7.2f, -0.55f, 0.5f, 0.5f, 0.1f, 255, 30, 30);
        else box(-4 + l * 2.0f, 7.2f, -0.55f, 0.5f, 0.5f, 0.1f, 40, 10, 10);
    }
    glPopMatrix(1);
}

static void drawScenery(int ci, int frame)
{
    static const u8 pal[5][3] = { {230, 60, 60}, {240, 230, 60}, {70, 120, 240}, {250, 250, 250}, {240, 140, 40} };
    static const u8 orange[3] = { 255, 110, 0 }, cap[3] = { 255, 255, 255 }, pit[3] = { 40, 40, 200 };
    if (polyCount < POLYMAX) drawGantry();
    for (int i = ci - 6; i < ci + 38 && polyCount < POLYMAX; i++) {
        int k = (i + NSEG * 4) % NSEG;
        if (k % 6 == 0) {                                            // grandstands + fans
            for (int s = -1; s <= 1; s += 2) {
                float ox = px[k] + rxv[k] * s * (HALFW + 22), oz = pz[k] + rzv[k] * s * (HALFW + 22);
                int c = (k * 7 + (s > 0)) % 5;
                float bob = cheer > 0 ? 0.5f * fsin(frame * 0.35f + k) + 0.5f : 0;
                box(ox, 1.5f, oz, 3.5f, 1.5f, 3.5f, pal[c][0] / 2, pal[c][1] / 2, pal[c][2] / 2);
                box(ox, 3.4f, oz, 3.8f, 0.1f, 3.8f, 200, 200, 205);
                box(ox, 3.3f + bob * 0.4f, oz, 0.5f, 0.3f, 2.5f, pal[c][0], pal[c][1], pal[c][2]);
            }
        }
        if (k % 7 == 3) {                                            // trees
            for (int s = -1; s <= 1; s += 2) {
                float tx = px[k] + rxv[k] * s * (HALFW + 14), tz = pz[k] + rzv[k] * s * (HALFW + 14);
                box(tx, 1.0f, tz, 0.3f, 1.0f, 0.3f, 90, 55, 30);
                box(tx, 3.0f, tz, 1.4f, 1.2f, 1.4f, 30, 110, 40);
                box(tx, 4.5f, tz, 0.9f, 0.5f, 0.9f, 40, 130, 50);
            }
        }
        if (k % 11 == 5) {                                           // marshals
            float s = (k & 1) ? 1.0f : -1.0f, mx = px[k] + rxv[k] * s * (HALFW + 5), mz = pz[k] + rzv[k] * s * (HALFW + 5);
            box(mx, 0.7f, mz, 0.3f, 0.7f, 0.2f, orange[0], orange[1], orange[2]);
            box(mx, 1.6f, mz, 0.2f, 0.2f, 0.2f, 230, 190, 150);
            box(mx + 0.5f, 1.4f + 0.2f * fsin(frame * 0.2f), mz, 0.3f, 0.2f, 0.03f, 255, 220, 0);
        }
        if ((k >= NSEG - 10 || k < 10) && (k & 1) == 0) {            // pit garages + crew
            float gx = px[k] + rxv[k] * (HALFW + 22), gz = pz[k] + rzv[k] * (HALFW + 22);
            box(gx, 2.5f, gz, 6.0f, 2.5f, 5.0f, 225, 225, 230);
            box(px[k] + rxv[k] * (HALFW + 16.5f), 1.5f, pz[k] + rzv[k] * (HALFW + 16.5f), 0.4f, 1.5f, 4.0f, teams[(k / 2) % NTEAM].r, teams[(k / 2) % NTEAM].g, teams[(k / 2) % NTEAM].b);
            if (polyCount < POLYMAX - 40)
                person(px[k] + rxv[k] * (HALFW + 14), pz[k] + rzv[k] * (HALFW + 14), hdA[k] * 57.3f - 90, pit, cap, k % 4, cheer > 0);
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
        glVertex3v16(floattov16(drop[i][0]), floattov16(drop[i][1]), floattov16(z));
        glVertex3v16(floattov16(drop[i][0] + 0.012f), floattov16(drop[i][1]), floattov16(z));
        glVertex3v16(floattov16(drop[i][0] + 0.012f), floattov16(drop[i][1] - 0.35f), floattov16(z));
        glVertex3v16(floattov16(drop[i][0]), floattov16(drop[i][1] - 0.35f), floattov16(z));
    }
    glEnd();
    glPopMatrix(1);
}

static void drawCarObj(const Car *c, int wsz, int lod)
{
    u8 b[3], w[3] = { 30, 30, 30 }, h[3];
    if (c->isPlayer) playerColors(b, w, h);
    else { b[0] = teams[c->team].r; b[1] = teams[c->team].g; b[2] = teams[c->team].b; w[0] = w[1] = w[2] = 30; }
    int hr = skinCol[drv[c->dr].skin][0] / 2 + 100;
    if (!c->isPlayer) { h[0] = hr; h[1] = 220 - c->team * 10; h[2] = 60 + c->team * 15; }
    drawCarModel(c->x, c->z, c->h, c->isPlayer ? selCar : 0, b, w, h, c->isPlayer ? wsz : 1, lod);
}

static void drawPreview(float ang)
{
    u8 b[3], w[3], h[3];
    static const u8 shirt[3] = { 255, 255, 255 }, eng[3] = { 60, 60, 70 }, cap[3] = { 230, 30, 30 };
    playerColors(b, w, h);
    begin3D(0, 55);
    gluLookAt(0, 2.8f, -10, 0, 0.8f, 0, 0, 1, 0);
    drawSky(0, 0, 0, 0);
    box(0, -0.1f, 0, 5.0f, 0.1f, 6.5f, 70, 70, 80);
    box(0, 0.0f, 0, 5.0f, 0.02f, 0.2f, 230, 230, 230);
    drawCarModel(0, 0, ang, selCar, b, w, h, wingSize, 0);
    u8 tc[3] = { teams[selTeam].r, teams[selTeam].g, teams[selTeam].b };
    person(-3.2f, -1.5f, 30, tc, cap, drv[selTeam * 2 + selSub].skin, 0);
    person(3.2f, -1.5f, -30, eng, shirt, 1, 1);
    glFlush(GL_WBUFFERING);
}

// ------------------------------------------------------------------ menus
static void trait(char *o, const Driver *d)
{
    const char *t = "Allrounder";
    float m = 0.5f;
    if (d->acc > m) { m = d->acc; t = "Quick starter"; }
    if (d->hnd > m) { m = d->hnd; t = "Cornering ace"; }
    if (d->brk > m) { m = d->brk; t = "Late braker"; }
    if (d->tire < 0.8f) t = "Tyre saver";
    snprintf(o, 20, "%s", t);
}

static int pick(const char *title, const char **items, int n, int sel, int back)
{
    float ang = 0.5f;
    menuBackdrop();
    while (1) {
        scanKeys();
        u32 d = keysDown();
        if (d & KEY_UP) sel = (sel + n - 1) % n;
        if (d & KEY_DOWN) sel = (sel + 1) % n;
        if (d & KEY_A) return sel;
        if ((d & KEY_B) && back) return -1;
        ang += 0.02f;
        seedCtr++;
        drawPreview(ang);
        consoleClear();
        printf("\n\n  %s\n\n", title);
        for (int i = 0; i < n; i++) printf(" %c %s\n", i == sel ? '>' : ' ', items[i]);
        AT(2, 22);
        printf("UP/DOWN + A");
        swiWaitForVBlank();
    }
}

static void valueStr(char *o, int row, int mode)
{
    switch (row) {
    case 0: snprintf(o, 26, "%s", teams[selTeam].name); break;
    case 1: snprintf(o, 26, "%s %s", drv[selTeam * 2 + selSub].name, drv[selTeam * 2 + selSub].nat); break;
    case 2: snprintf(o, 26, "%s", carDefs[selCar].name); break;
    case 3:
        if (mode == MODE_TOUR) snprintf(o, 26, "%s", cups[selCup].name);
        else snprintf(o, 26, "%s/%s", trackDefs[selTrack].name, trackDefs[selTrack].country);
        break;
    case 4: snprintf(o, 26, "%s", tireName[selTire]); break;
    case 5: snprintf(o, 26, "%s", selWeather == 3 ? "Random" : wxName[selWeather]); break;
    case 6: snprintf(o, 26, "%s", speedName[selSpeed]); break;
    case 7: snprintf(o, 26, "%s", gearAuto ? "Automatic" : "Manual"); break;
    case 8: snprintf(o, 26, "%d", selLaps); break;
    default: o[0] = 0;
    }
}

static int setupScreen(int mode)
{
    static const char *label[9] = { "Team   ", "Driver ", "Car    ", "Track  ", "Tyre   ", "Weather", "Speed  ", "Gears  ", "Laps   " };
    static const char *mn[4] = { "VS CPU RACE", "TOURNAMENT", "TRAINING", "MULTIPLAYER 2P" };
    int sel = 9;
    float ang = 0.5f;
    menuBackdrop();
    while (1) {
        scanKeys();
        u32 d = keysDown();
        if (d & KEY_UP) sel = (sel + 9) % 10;
        if (d & KEY_DOWN) sel = (sel + 1) % 10;
        int dir = ((d & KEY_RIGHT) ? 1 : 0) - ((d & KEY_LEFT) ? 1 : 0);
        if (dir) {
            switch (sel) {
            case 0: selTeam = (selTeam + NTEAM + dir) % NTEAM; break;
            case 1: selSub ^= 1; break;
            case 2: selCar = (selCar + 4 + dir) % 4; break;
            case 3: if (mode == MODE_TOUR) selCup = (selCup + NCUP + dir) % NCUP; else selTrack = (selTrack + NTRK + dir) % NTRK; break;
            case 4: selTire = (selTire + 3 + dir) % 3; break;
            case 5: selWeather = (selWeather + 4 + dir) % 4; break;
            case 6: selSpeed = (selSpeed + 3 + dir) % 3; break;
            case 7: gearAuto ^= 1; break;
            case 8: selLaps += dir; if (selLaps < 1) selLaps = 1; if (selLaps > 9) selLaps = 9; break;
            }
        }
        if ((d & KEY_A) && sel == 9) return 1;
        if (d & KEY_B) return 0;
        ang += 0.02f;
        drawPreview(ang);
        consoleClear();
        printf("\n\n  %s\n", mn[mode]);
        for (int r = 0; r < 9; r++) {
            char v[28], l[20];
            valueStr(v, r, mode);
            snprintf(l, 20, "%s", label[r]);
            if (r == 3 && mode == MODE_TOUR) snprintf(l, 20, "Cup    ");
            printf(" %c%s %s\n", r == sel ? '>' : ' ', l, v);
        }
        printf("\n %c** START **\n", sel == 9 ? '>' : ' ');
        char t[20];
        trait(t, &drv[selTeam * 2 + selSub]);
        AT(1, 19);
        printf("%s | PWR %d/10", t, (int)teams[selTeam].power);
        AT(1, 21);
        printf("L/R change  UP/DN move  B back");
        swiWaitForVBlank();
    }
}

static void garageScreen(void)
{
    static const char *nm[4] = { "Engine  ", "Handling", "Brakes  ", "Pit crew" };
    int sel = 0;
    float ang = 0.5f;
    menuBackdrop();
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
        drawPreview(ang);
        consoleClear();
        printf("\n\n  GARAGE / TEAM MANAGER\n  Budget: $%d\n\n", money);
        for (int i = 0; i < 4; i++) {
            if (upg[i] < 5) printf(" %c%s Lv%d  next $%d\n", i == sel ? '>' : ' ', nm[i], upg[i], 150 * (upg[i] + 1));
            else printf(" %c%s Lv5  MAX\n", i == sel ? '>' : ' ', nm[i]);
        }
        printf(" %cPaint    : %s\n", sel == 4 ? '>' : ' ', paintName[paint]);
        printf(" %cRear wing: %s\n", sel == 5 ? '>' : ' ', wingSize == 0 ? "Small" : wingSize == 1 ? "Medium" : "Large");
        printf(" %c[ Back ]\n\n", sel == 6 ? '>' : ' ');
        printf(" A: buy upgrade  L/R: style\n");
        swiWaitForVBlank();
    }
}

static void printTable(const int *pts)
{
    int o[NCARS];
    for (int i = 0; i < NCARS; i++) o[i] = i;
    for (int i = 0; i < NCARS; i++) for (int j = i + 1; j < NCARS; j++)
        if (pts[o[j]] > pts[o[i]]) { int t = o[i]; o[i] = o[j]; o[j] = t; }
    for (int i = 0; i < 12; i++) printf(" %2d %c %-14s %3d\n", i + 1, o[i] == 0 ? '*' : ' ', carName(o[i]), pts[o[i]]);
    for (int i = 12; i < NCARS; i++) if (o[i] == 0) printf(" %2d * %-14s %3d\n", i + 1, carName(0), pts[0]);
}

static void standingsScreen(void)
{
    menuBackdrop();
    consoleClear();
    printf("\n\n  MY F1 CHAMPIONSHIP\n");
    if (!haveStand) printf("\n  No championship finished yet.\n  Play a Tournament first!\n");
    else { printf("  %s (%d GP)\n", lastCup, lastLen); printTable(lastPts); }
    printf("\n  Press A\n");
    float ang = 0;
    while (1) {
        scanKeys();
        if (keysDown() & (KEY_A | KEY_B)) break;
        ang += 0.02f;
        drawPreview(ang);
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

static void placeCar(Car *c, int idx, float lat)
{
    int j = (idx + 1) % NSEG;
    c->idx = idx;
    c->x = px[idx] + rxv[idx] * lat;
    c->z = pz[idx] + rzv[idx] * lat;
    c->h = atan2f(px[j] - px[idx], pz[j] - pz[idx]);
}

static void initCars(int mode)
{
    nCars = (mode == MODE_TRAIN || mode == MODE_MP) ? 1 : NCARS;
    memset(cars, 0, sizeof(cars));
    float w = (float)wingSize;
    const Driver *pdv = &drv[carDriver[0]];
    for (int i = 0; i < nCars; i++) {
        Car *c = &cars[i];
        int slot = nCars == 1 ? 0 : (i == 0 ? 9 : (i - 1 < 9 ? i - 1 : i));
        c->dr = carDriver[i];
        c->team = c->dr / 2;
        placeCar(c, NSEG - 1 - slot / 2, (slot & 1) ? 2.6f : -2.6f);
        c->gear = 1;
        if (i == 0) {
            c->isPlayer = 1;
            c->kind = selCar;
            float t, a, h, b;
            if (selCar == 0) t = a = h = b = teams[selTeam].power;
            else { t = (float)carDefs[selCar].top; a = (float)carDefs[selCar].acc; h = (float)carDefs[selCar].hnd; b = (float)carDefs[selCar].brk; }
            setStats(c, t + 0.4f * upg[0] - 0.15f * w, a + 0.4f * upg[0] + pdv->acc,
                     h + 0.4f * upg[1] + pdv->hnd + 0.3f * w, b + 0.4f * upg[2] + pdv->brk);
            c->tire = selTire;
            c->nextTire = selTire;
            c->tireWear = pdv->tire;
            c->skill = 1.0f;
        } else {
            const Driver *D = &drv[c->dr];
            float tp = teams[c->team].power;
            setStats(c, tp - 0.3f, tp - 0.6f + D->acc * 0.3f, tp - 0.7f + D->hnd * 0.3f, tp - 0.7f + D->brk * 0.3f);
            c->skill = 0.90f + (D->rating - 60) * 0.0025f;
            c->lane = ((rand() % 7) - 3) * 1.0f;
            c->tire = bestTire(weather, i);
            c->nextTire = c->tire;
            c->tireWear = D->tire * 0.6f;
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
        c->pitTimer = c->isPlayer ? pitFramesPlayer : 100;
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
        float dx = c->x - px[j], dz = c->z - pz[j], d = dx * dx + dz * dz;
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
    c->x += fsin(c->h) * c->spd;
    c->z += fcos(c->h) * c->spd;
    trackUpdate(c);
    if (fabsf(c->lat) > HALFW + 1.8f) {
        float cap = c->topv * 0.45f;
        if (c->spd > cap) c->spd *= 0.985f;
    }
    if (fabsf(c->lat) > HALFW + 9) {
        float s = c->lat > 0 ? 1.0f : -1.0f, push = fabsf(c->lat) - (HALFW + 9);
        c->x -= rxv[c->idx] * s * push;
        c->z -= rzv[c->idx] * s * push;
        c->spd *= 0.9f;
    }
}

static void aiControl(Car *c, float *dh, int *acc, int *brk)
{
    int la = (c->idx + 3 + (int)(c->spd * 4)) % NSEG;
    float dx = px[la] + rxv[la] * c->lane - c->x, dz = pz[la] + rzv[la] * c->lane - c->z;
    float fx = fsin(c->h), fz = fcos(c->h);
    float left = dx * fz - dz * fx, fwd = dx * fx + dz * fz, len = fabsf(dx) + fabsf(dz) + 0.001f;
    float w = c->hndv * gripOf(c->tire, weather, c->wear) + 0.0001f;
    float v = fwd < 0 ? (left > 0 ? 1.0f : -1.0f) : (left / len * 1.2f) / w * 0.8f;
    *dh = v > 1 ? 1 : (v < -1 ? -1 : v);
    float k = ahead[c->idx];
    float vlim = k > 0.0001f ? w * 0.9f / k : 99.0f;
    float tgt = c->topv * c->skill;
    if (vlim < tgt) tgt = vlim;
    *acc = c->spd < tgt;
    *brk = c->spd > tgt * 1.05f;
    if (c->finished) { *acc = c->spd < c->topv * 0.4f; *brk = 0; }
    if (!c->pitReq && !c->finished && (c->wear > 0.85f || (weather == 2) != (c->tire == 2)) && c->wear > 0.3f) {
        c->pitReq = 1;
        c->nextTire = bestTire(weather, (int)(c - cars));
    }
}

static float keyOf(const Car *c) { return c->finished ? 1.0e6f - c->finishT : c->prog; }

static void computeOrder(void)
{
    for (int i = 0; i < nCars; i++) order[i] = i;
    for (int i = 1; i < nCars; i++) {
        int v = order[i], j = i - 1;
        while (j >= 0 && keyOf(&cars[order[j]]) < keyOf(&cars[v])) { order[j + 1] = order[j]; j--; }
        order[j + 1] = v;
    }
    for (int k = 0; k < nCars; k++) posArr[order[k]] = k + 1;
}

static void respawn(Car *c)
{
    placeCar(c, c->idx, 0);
    c->h = hdA[c->idx];
    c->spd = 0;
    c->offT = 0;
    trackUpdate(c);
    if (c->isPlayer) say("Marshal", "Car recovered.");
}

static void drawHud(Car *p)
{
    sbClear(C_BG);
    sbRect(0, 0, 124, 124, C_PANEL);
    sbRect(2, 2, 120, 120, C_BG);
    sbTrackMap(3, 3, C_GRAY);
    for (int i = nCars - 1; i >= 0; i--) {
        Car *c = &cars[i];
        int x = 3 + mmx[c->idx], y = 3 + mmy[c->idx];
        if (i == 0) { sbRect(x - 3, y - 3, 7, 7, C_YEL); sbRect(x - 1, y - 1, 3, 3, C_BLACK); }
        else sbRect(x - 1, y - 1, 3, 3, 32 + c->team);
    }
    int rows[10];
    for (int k = 0; k < 10; k++) rows[k] = k < nCars ? order[k] : -1;
    if (nCars > 10 && posArr[0] > 10) rows[9] = 0;
    for (int k = 0; k < 10; k++) {
        if (rows[k] < 0) continue;
        if (rows[k] == 0) sbRect(198, k * 8, 58, 8, C_DRED);
        sbRect(201, k * 8 + 2, 4, 4, 32 + cars[rows[k]].team);
    }
    float sp = p->spd / (p->topv * 1.02f);
    float gm = p->topv * p->gear / 6.0f * 1.03f, rv = p->spd / gm;
    if (sp > 1) sp = 1;
    if (rv > 1) rv = 1;
    sbRect(34, 121, 216, 6, C_PANEL);
    sbRect(34, 129, 216, 6, C_PANEL);
    sbRect(34, 137, 216, 6, C_PANEL);
    for (int x = 0; x < (int)(sp * 216); x += 4) sbRect(34 + x, 121, 3, 6, x < 130 ? C_GREEN : x < 175 ? C_YEL : C_RED);
    for (int x = 0; x < (int)(rv * 216); x += 4) sbRect(34 + x, 129, 3, 6, x < 140 ? C_CYAN : x < 185 ? C_YEL : C_RED);
    int tc = p->tire == 0 ? C_RED : p->tire == 1 ? C_WHITE : C_BLUE;
    sbRect(34, 137, (int)((1.0f - p->wear) * 216), 6, tc);
    sbFlush();
    consoleClear();
    char t1[12], t2[12];
    fmtTime(t1, raceFrame > 0 ? raceFrame - p->lapStart : 0);
    fmtTime(t2, p->bestLap);
    int lap = p->completed + 1 > raceLaps ? raceLaps : p->completed + 1;
    AT(16, 0); printf("LAP %d/%d", lap, raceLaps);
    AT(16, 1); printf("POS %d/%d", posArr[0], nCars);
    AT(16, 2); printf("%3d km/h", (int)(p->spd * 190));
    AT(16, 3); printf("GEAR %d %c", p->gear, gearAuto ? 'A' : 'M');
    AT(16, 4); printf("%s %d%%", tireName[p->tire], (int)(p->wear * 100));
    AT(16, 5); printf("%s", wxName[weather]);
    AT(16, 6); printf("%s", t1);
    AT(16, 7); printf("BEST");
    AT(16, 8); printf("%s", p->bestLap ? t2 : "--");
    for (int k = 0; k < 10; k++) if (rows[k] >= 0) { AT(26, k); printf("%2d %s", posArr[rows[k]], code3[cars[rows[k]].dr]); }
    AT(0, 15); printf("SPD");
    AT(0, 16); printf("RPM");
    AT(0, 17); printf("TYR");
    AT(0, 18);
    if (p->pitTimer > 0) printf("** IN PIT **");
    else if (p->pitReq) printf("PIT NEXT LAP -> %s", tireName[p->nextTire]);
    else printf("Next tyre: %s", tireName[p->nextTire]);
    for (int i = 0; i < 4; i++) { AT(0, 19 + i); printf("%s", msg[i]); }
    AT(0, 23); printf("A gas B brk X pit Y tyre");
}

static void showResults(int mode, int *prize)
{
    menuBackdrop();
    consoleClear();
    printf("\n\n  RACE RESULTS\n");
    for (int k = 0; k < nCars && k < 12; k++) {
        char t[12] = "--";
        Car *c = &cars[finalOrder[k]];
        if (c->finished) fmtTime(t, c->finishT);
        printf(" %2d %c %-13s %s\n", k + 1, finalOrder[k] == 0 ? '*' : ' ', carName(finalOrder[k]), t);
    }
    for (int k = 12; k < nCars; k++) if (finalOrder[k] == 0) printf(" %2d * %-13s\n", k + 1, carName(0));
    if (prize) printf("\n Prize: $%d   Budget: $%d\n", *prize, money);
    (void)mode;
    AT(1, 22); printf("Press A");
    while (1) { swiWaitForVBlank(); scanKeys(); if (keysDown() & (KEY_A | KEY_START)) break; }
}

static void introScreen(int mode, int round, int rounds)
{
    const TrackDef *t = &trackDefs[trackId];
    float ang = 0.4f;
    menuBackdrop();
    sbTrackMap(132, 24, C_GRAY);
    sbFlush();
    consoleClear();
    if (mode == MODE_TOUR) { AT(1, 2); printf("ROUND %d/%d", round + 1, rounds); }
    else { AT(1, 2); printf("GRAND PRIX"); }
    AT(1, 4); printf("%s", t->name);
    AT(1, 5); printf("%s", t->country);
    AT(1, 7); printf("Laps: %d", raceLaps);
    AT(1, 8); printf("%s%s", wxName[weather], wxDynamic ? "?" : "");
    AT(1, 9); printf("Speed: %s", speedName[selSpeed]);
    AT(1, 11); printf("%.14s", teams[selTeam].name);
    AT(1, 12); printf("%.14s", drv[carDriver[0]].name);
    AT(1, 14); printf("Grid: P%d", mode == MODE_TRAIN || mode == MODE_MP ? 1 : 10);
    AT(0, 18); printf("Cast: Welcome to %s! A great\n crowd and a perfect grid.", t->name);
    AT(0, 20); printf("Coach: Watch tyres & weather.");
    AT(0, 22); printf("Press A to start");
    while (1) {
        scanKeys();
        if (keysDown() & (KEY_A | KEY_START)) break;
        ang += 0.02f;
        drawPreview(ang);
        swiWaitForVBlank();
    }
}

static void waitA(void)
{
    while (1) { swiWaitForVBlank(); scanKeys(); if (keysDown() & (KEY_A | KEY_START)) break; }
}

// returns player's finishing position (1..20), -1 if quit; MODE_MP returns finish time in frames
static int runRace(int mode, int round, int rounds)
{
    srand(seedCtr * 31u + REG_VCOUNT);
    assignDrivers();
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
    int paused = 0, hudT = 3, lastPos = nCars, coachCd = 0, mateCd = 700, playerDone = 0, doneT = 0, evT = 0;
    computeOrder();
    lastPos = posArr[0];
    say("Cast", "Lights out soon...");
    while (1) {
        scanKeys();
        u32 d = keysDown(), h = keysHeld();
        Car *p = &cars[0];
        if (d & KEY_START) paused ^= 1;
        if (paused && (d & KEY_SELECT)) return -1;
        if (!paused) {
            if (d & KEY_SELECT) respawn(p);
            if (d & KEY_X) { p->pitReq ^= 1; say("Crew", p->pitReq ? "Pit requested!" : "Pit cancelled."); }
            if (d & KEY_Y) { p->nextTire = (p->nextTire + 1) % 3; char b[24]; snprintf(b, 24, "Next tyre: %s", tireName[p->nextTire]); say("Crew", b); }
            if (!gearAuto) {
                if ((d & KEY_R) && p->gear < 6) p->gear++;
                if ((d & KEY_L) && p->gear > 1) p->gear--;
            }
            if (raceFrame >= 0) {
                if (++evT >= 900) {
                    evT = 0;
                    if (wxDynamic && rand() % 100 < 40) {
                        int nw = weather + ((rand() & 1) ? 1 : -1);
                        if (nw < 0 || nw > 2) nw = 1;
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
                if (fabsf(p->lat) > HALFW + 1.8f && p->spd < 0.15f) { if (++p->offT > 150) respawn(p); } else p->offT = 0;
                for (int i = 0; i < nCars; i++) for (int j = i + 1; j < nCars; j++) {
                    int di = abs(cars[i].idx - cars[j].idx);
                    if (di > 3 && di < NSEG - 3) continue;
                    if (cars[i].pitTimer > 0 || cars[j].pitTimer > 0) continue;
                    float ex = cars[j].x - cars[i].x, ez = cars[j].z - cars[i].z, d2 = ex * ex + ez * ez;
                    if (d2 < 7.0f && d2 > 0.0001f) {
                        float dd = sqrtf(d2), s = (2.65f - dd) * 0.5f;
                        cars[i].x -= ex / dd * s; cars[i].z -= ez / dd * s;
                        cars[j].x += ex / dd * s; cars[j].z += ez / dd * s;
                        if (cars[i].prog > cars[j].prog) cars[j].spd *= 0.98f; else cars[i].spd *= 0.98f;
                    }
                }
                computeOrder();
                int pos = posArr[0];
                if (pos < lastPos) {
                    char b[32]; snprintf(b, 32, "%s up to P%d!", code3[p->dr], pos);
                    say("Cast", b); cheer = 120;
                } else if (pos > lastPos) say("Cast", "You lose a place!");
                lastPos = pos;
                if (coachCd > 0) coachCd--;
                if (coachCd == 0 && !p->finished) {
                    float k = ahead[p->idx];
                    float lim = k > 0.0001f ? p->hndv * gripOf(p->tire, weather, p->wear) * 0.9f / k : 99;
                    if (p->spd > lim * 1.25f) { say("Coach", "Brake! Sharp corner ahead!"); coachCd = 240; }
                    else if (p->wear > 0.7f && !p->pitReq) { say("Coach", "Tyres worn. Press X to pit."); coachCd = 600; }
                    else if (fabsf(p->lat) > HALFW + 1.8f) { say("Coach", "Back on the tarmac!"); coachCd = 300; }
                }
                if (--mateCd <= 0 && nCars > 1) {
                    static const char *mt[4] = { "Tyres feeling good?", "Let's finish 1-2!", "Watch the weather.", "Great pace, keep going!" };
                    char nm[14], b[33];
                    firstName(nm, drv[p->dr ^ 1].name);
                    snprintf(b, 33, "%s", mt[rand() % 4]);
                    say(nm, b);
                    mateCd = 1000;
                }
                if (cheer > 0) cheer--;
                if (p->finished && !playerDone) { playerDone = 1; doneT = 0; }
                if (playerDone) { doneT++; if (finCount >= nCars || doneT > 600) break; }
            }
            raceFrame++;
            if (raceFrame == 0) say("Cast", "GO GO GO!");
        }
        // ---- render
        begin3D(weather, 62 + p->spd * 8);
        float shx = 0, shy = 0;
        if (fabsf(p->lat) > HALFW + 1.8f && p->spd > 0.3f) { shx = ((rand() % 100) - 50) / 600.0f; shy = ((rand() % 100) - 50) / 600.0f; }
        float sh = fsin(p->h), ch = fcos(p->h);
        gluLookAt(p->x - sh * 11 + shx, 4.2f + shy, p->z - ch * 11, p->x + sh * 12, 0.9f, p->z + ch * 12, 0, 1, 0);
        drawSky(p->x, p->z, weather, raceFrame);
        for (int i = p->idx - 6; i < p->idx + 38; i++) drawSeg((i + NSEG * 4) % NSEG, weather);
        drawCarObj(p, wingSize, 0);
        int det = 0;
        for (int i = 1; i < nCars && polyCount < POLYMAX; i++) {
            Car *c = &cars[i];
            float ex = c->x - p->x, ez = c->z - p->z, d2 = ex * ex + ez * ez;
            if (d2 > 140.0f * 140.0f) continue;
            int lod = (d2 < 22.0f * 22.0f && det < 3 && polyCount < 800) ? 0 : 1;
            if (!lod) det++;
            drawCarObj(c, 1, lod);
        }
        if (dIdx >= 0) {
            float ddx = px[dIdx] + rxv[dIdx] * dLat, ddz = pz[dIdx] + rzv[dIdx] * dLat;
            box(ddx, 0.4f, ddz, 0.6f, 0.4f, 0.6f, 255, 120, 0);
            if (dTimer < 300) box(ddx + rxv[dIdx] * 3, 0.7f, ddz + rzv[dIdx] * 3, 1.1f, 0.7f, 2.0f, 250, 220, 0);
        }
        drawScenery(p->idx, raceFrame);
        if (weather == 2) drawRain();
        glFlush(GL_WBUFFERING);
        if (++hudT >= 3) {
            hudT = 0;
            computeOrder();
            drawHud(p);
            if (raceFrame < 0) { AT(11, 11); printf("START IN %d", (-raceFrame) / 60 + 1); }
            if (paused) { AT(5, 12); printf("PAUSED  START=resume"); AT(5, 13); printf("SELECT=quit race"); }
        }
        swiWaitForVBlank();
    }
    computeOrder();
    for (int i = 0; i < nCars; i++) finalOrder[i] = order[i];
    int ppos = posArr[0], prize = 0;
    if (mode == MODE_VS || mode == MODE_TOUR) { prize = ppos <= 8 ? prizeTable[ppos - 1] : 20; money += prize; }
    showResults(mode, (mode == MODE_VS || mode == MODE_TOUR) ? &prize : NULL);
    return mode == MODE_MP ? cars[0].finishT : ppos;
}

// ------------------------------------------------------------------ podium + trophy
static void podiumScene(int champion)
{
    static const u8 gold[3] = { 235, 195, 45 }, silver[3] = { 200, 200, 210 }, bronze[3] = { 190, 120, 60 };
    static const u8 cap[3] = { 255, 255, 255 };
    menuBackdrop();
    consoleClear();
    if (champion) printf("\n\n   * * *  CHAMPION!  * * *\n\n   %s\n   wins the %s!\n   Bonus: $1000\n", carName(0), lastCup);
    else {
        printf("\n\n  PODIUM\n\n");
        for (int k = 0; k < 3; k++) printf("  %d. %-14s %s\n", k + 1, carName(finalOrder[k]), teams[cars[finalOrder[k]].team].name);
    }
    AT(2, 22); printf("Press A");
    int fr = 0;
    while (1) {
        scanKeys();
        if (keysDown() & (KEY_A | KEY_START)) break;
        fr++;
        cheer = 10;
        begin3D(0, 55);
        gluLookAt(0, 3.2f, -11, 0, 1.8f, 0, 0, 1, 0);
        drawSky(0, 0, 0, fr);
        box(0, -0.1f, 0, 9.0f, 0.1f, 4.0f, 80, 80, 92);
        box(0, 0.8f, 0, 1.2f, 0.8f, 1.2f, gold[0], gold[1], gold[2]);
        box(-2.6f, 0.55f, 0, 1.2f, 0.55f, 1.2f, silver[0], silver[1], silver[2]);
        box(2.6f, 0.35f, 0, 1.2f, 0.35f, 1.2f, bronze[0], bronze[1], bronze[2]);
        static const float xs[3] = { 0, -2.6f, 2.6f }, hs[3] = { 1.6f, 1.1f, 0.7f };
        for (int k = 0; k < 3 && k < nCars; k++) {
            Car *c = &cars[finalOrder[k]];
            u8 tc[3] = { teams[c->team].r, teams[c->team].g, teams[c->team].b };
            glPushMatrix();
            glTranslatef(0, hs[k], 0);
            person(xs[k], 0, 180, tc, tc, drv[c->dr].skin, k == 0);
            glPopMatrix(1);
        }
        if (champion) {                                              // trophy
            box(0, 2.2f + 1.6f, -2.5f, 0.3f, 0.6f, 0.3f, 240, 200, 40);
            box(0, 5.3f, -2.5f, 0.9f, 0.6f, 0.9f, 250, 210, 50);
        }
        for (int i = 0; i < 50; i++) {                                // confetti
            float y = 14.0f - (float)((int)(fr * 12 + i * 90) % 1400) / 100.0f;
            box(((i * 37) % 140) / 10.0f - 7.0f + fsin(fr * 0.05f + i), y, ((i * 13) % 40) / 10.0f - 2.0f, 0.12f, 0.12f, 0.12f,
                80 + (i * 53) % 175, 80 + (i * 97) % 175, 80 + (i * 29) % 175);
        }
        glFlush(GL_WBUFFERING);
        swiWaitForVBlank();
    }
    (void)cap;
}

// ------------------------------------------------------------------ modes
static void playTournament(void)
{
    if (!setupScreen(MODE_TOUR)) return;
    const Cup *cp = &cups[selCup];
    int pts[NCARS];
    memset(pts, 0, sizeof(pts));
    for (int r = 0; r < cp->n; r++) {
        trackId = cp->t[r];
        int pos = runRace(MODE_TOUR, r, cp->n);
        if (pos < 0) return;
        for (int k = 0; k < 8 && k < nCars; k++) pts[finalOrder[k]] += ptsTable[k];
        if (r == 0 || r == cp->n - 1 || r % 3 == 0) podiumScene(0);
        menuBackdrop();
        consoleClear();
        printf("\n\n  STANDINGS - round %d/%d\n", r + 1, cp->n);
        printTable(pts);
        AT(1, 22); printf("Press A");
        waitA();
    }
    snprintf(lastCup, sizeof(lastCup), "%s", cp->name);
    memcpy(lastPts, pts, sizeof(pts));
    lastLen = cp->n;
    haveStand = 1;
    int top = 1;
    for (int i = 1; i < NCARS; i++) if (pts[i] >= pts[0]) top = 0;
    if (top) { money += 1000; podiumScene(1); }
}

static void playMulti(void)
{
    if (!setupScreen(MODE_MP)) return;
    trackId = selTrack;
    int t[2];
    for (int p = 0; p < 2; p++) {
        menuBackdrop();
        consoleClear();
        printf("\n\n  PASS & PLAY (1 DS)\n\n  PLAYER %d, get ready!\n  Best total time wins.\n\n  Press A\n", p + 1);
        waitA();
        t[p] = runRace(MODE_MP, 0, 1);
        if (t[p] < 0) return;
    }
    char a[12], b[12];
    fmtTime(a, t[0]); fmtTime(b, t[1]);
    menuBackdrop();
    consoleClear();
    printf("\n\n  MULTIPLAYER RESULT\n\n  Player 1: %s\n  Player 2: %s\n\n  %s\n\n  Press A\n", a, b,
           t[0] < t[1] ? "PLAYER 1 WINS!" : t[1] < t[0] ? "PLAYER 2 WINS!" : "DRAW!");
    waitA();
}

// ------------------------------------------------------------------ studio-style intro
static void introSequence(void)
{
    struct { float u, lat, spd; int team; } ic[10];
    trackId = 12;
    buildTrack(12);
    weather = 0;
    for (int i = 0; i < 10; i++) { ic[i].u = NSEG - 1 - (i / 2) * 1.0f; ic[i].lat = (i & 1) ? 2.6f : -2.6f; ic[i].spd = 0; ic[i].team = i % NTEAM; }
    int t = 0, title = 0;
    while (1) {
        scanKeys();
        u32 d = keysDown();
        if (d & (KEY_START | KEY_A)) { if (title) break; title = 1; t = 700; }
        t++;
        if (t >= 700) title = 1;
        raceFrame = t < 210 ? -1000 : -180 + (t - 210);
        cheer = t > 390 ? 1 : 0;
        if (t < 150) {                                               // studio splash
            begin3D(1, 55);
            glClearColor(0, 0, 0, 31);
            gluLookAt(0, 2.5f, 0, 0, 2.5f, 12, 0, 1, 0);
            for (int k = 0; k < 12; k++) {
                float a = t * 0.06f + k * 0.5236f;
                box(fsin(a) * 4, 2.5f + fcos(a) * 4, 12, 0.5f, 0.5f, 0.5f, 120 + k * 11, 40 + (t + k * 9) % 180, 60 + k * 15);
            }
            box(0, 2.5f, 12, 1.2f, 1.2f, 1.2f, 230, 30, 30);
            glFlush(GL_WBUFFERING);
        } else if (!title) {                                         // grid flyover + lights + launch
            int fi = (int)ic[0].u % NSEG;
            float cx, cz, ex, ey, ez;
            if (t < 390) {
                float a = 0.5f + (t - 150) * 0.006f;
                cx = px[NSEG - 4]; cz = pz[NSEG - 4];
                ex = cx + fsin(a) * 24; ey = 5.5f - (t - 150) * 0.004f; ez = cz + fcos(a) * 24;
            } else {
                int j = (fi + 1) % NSEG;
                float hx = px[j] - px[fi], hz = pz[j] - pz[fi], l = sqrtf(hx * hx + hz * hz);
                cx = px[fi]; cz = pz[fi];
                ex = cx - hx / l * 14 + rxv[fi] * 4; ey = 3.5f; ez = cz - hz / l * 14 + rzv[fi] * 4;
            }
            begin3D(0, 60);
            gluLookAt(ex, ey, ez, cx, 1.2f, cz, 0, 1, 0);
            drawSky(ex, ez, 0, t);
            for (int i = fi - 12; i < fi + 36; i++) drawSeg((i + NSEG * 4) % NSEG, 0);
            for (int i = 0; i < 10; i++) {
                if (t >= 390) { ic[i].spd += 0.015f; if (ic[i].spd > 1.7f) ic[i].spd = 1.7f; ic[i].u += ic[i].spd / 9.0f; }
                int k = (int)ic[i].u % NSEG;
                float f = ic[i].u - (int)ic[i].u;
                int j = (k + 1) % NSEG;
                float x = px[k] + (px[j] - px[k]) * f + rxv[k] * ic[i].lat, z = pz[k] + (pz[j] - pz[k]) * f + rzv[k] * ic[i].lat;
                u8 b[3] = { teams[ic[i].team].r, teams[ic[i].team].g, teams[ic[i].team].b }, w[3] = { 30, 30, 30 }, hm[3] = { 255, 255, 255 };
                drawCarModel(x, z, hdA[k], 0, b, w, hm, 1, i < 3 ? 0 : 1);
            }
            drawScenery(fi, t);
            glFlush(GL_WBUFFERING);
        } else {
            drawPreview(t * 0.02f);
        }
        if ((t & 3) == 0) {                                          // bottom screen
            consoleClear();
            if (t < 150) {
                sbClear(C_BLACK);
                int w = t * 4 > 256 ? 256 : t * 4;
                sbRect((256 - w) / 2, 92, w, 3, C_RED);
                sbRect((256 - w) / 2, 100, w, 1, C_WHITE);
                if (t > 40) { AT(7, 11); printf("HOMEBREW  STUDIOS"); }
                if (t > 80) { AT(12, 13); printf("presents"); }
            } else if (!title) {
                sbClear(C_BLACK);
                int lit = raceFrame < 0 ? 1 + (raceFrame + 180) / 36 : 0;
                for (int l = 0; l < 5; l++) sbCircle(30 + l * 49, 96, 18, l < lit ? C_RED : C_DRED);
                sbBigText(60, 20, 3, 2, "F1 2009", C_WHITE);
                if (raceFrame >= 0) { AT(3, 18); printf("LIGHTS OUT AND AWAY WE GO!"); }
                AT(8, 22); printf("START to skip");
            } else {
                sbClear(C_BG);
                sbRect(0, 20, 256, 5, C_RED);
                sbBigText(16, 44, 5, 3, "F1 2009", C_WHITE);
                sbRect(0, 100, 256, 5, C_RED);
                for (int x = 0; x < 256; x += 8) { sbRect(x, 108, 4, 4, C_WHITE); sbRect(x + 4, 112, 4, 4, C_WHITE); }
                if ((t / 30) & 1) { AT(10, 17); printf("PRESS START"); }
            }
            sbFlush();
        }
        swiWaitForVBlank();
    }
    raceFrame = 0;
    cheer = 0;
}

int main(void)
{
    videoSetMode(MODE_0_3D);
    glInit();
    glEnable(GL_ANTIALIAS);
    glClearPolyID(63);
    glClearDepth(0x7FFF);
    glViewport(0, 0, 255, 191);
    videoSetModeSub(MODE_5_2D | DISPLAY_BG0_ACTIVE | DISPLAY_BG3_ACTIVE);
    vramSetBankC(VRAM_C_SUB_BG);
    consoleInit(NULL, 0, BgType_Text4bpp, BgSize_T_256x256, 4, 0, false, true);
    int bg = bgInitSub(3, BgType_Bmp8, BgSize_B8_256x256, 1, 0);
    subGfx = (u8 *)bgGetGfxPtr(bg);
    initSubPalette();
    makeCodes();
    srand(1234);
    introSequence();

    static const char *menu[6] = { "VS CPU RACE", "TOURNAMENT (7 cups)", "TRAINING", "MULTIPLAYER (2P)", "GARAGE / TEAM", "MY CHAMPIONSHIP" };
    int sel = 0;
    while (1) {
        sel = pick("F1 2009", menu, 6, sel, 0);
        switch (sel) {
        case 0: if (setupScreen(MODE_VS)) { trackId = selTrack; runRace(MODE_VS, 0, 1); if (nCars > 1) podiumScene(0); } break;
        case 1: playTournament(); break;
        case 2: if (setupScreen(MODE_TRAIN)) { trackId = selTrack; runRace(MODE_TRAIN, 0, 1); } break;
        case 3: playMulti(); break;
        case 4: garageScreen(); break;
        case 5: standingsScreen(); break;
        }
    }
    return 0;
}
