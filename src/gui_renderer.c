#include "raylib.h"
#include "../include/gui_renderer.h"
#include "../include/io_manager.h"
#include "../include/algo_engine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_KEYS 2

// ---- ADMIN HESABI ----
// Haritadaki duvar/zemin duzenleme yetkisi sadece bu hesaba aittir.
// Sifreyi degistirmek icin asagidaki degeri duzenle (veya data/kullanicilar.csv icindeki admin satirini).
#define ADMIN_USERNAME "admin"
#define ADMIN_DEFAULT_PASSWORD "admin123"
#define MAX_SCORES_PER_LEVEL 20
#define LEVEL_SCORES_CSV "data/seviye_skorlari.csv"
#define PARTICLE_COUNT 48
#define APP_PI 3.14159265358979323846

typedef enum {
    SCREEN_LOADING = 0,
    SCREEN_AUTH = 1,
    SCREEN_LEVEL_SELECT = 2,
    SCREEN_GAME = 3,
    SCREEN_SCOREBOARD = 4,
    SCREEN_COMPLEXITY = 5
} AppScreen;

typedef struct {
    const char* name;
    const char* difficultyLabel;
    int rows;
    int cols;
    int weighted;
    int mudPercent;
    int maxMudCost;
    int keyCount;
    unsigned int seed;
} LevelConfig;

typedef struct {
    const char* name;
    Color bgTop;
    Color bgBottom;
    Color floorA;
    Color floorB;
    Color floorGrid;
    Color wallTop;
    Color wallMortar;
    Color wallRimLight;
    Color wallRimDark;
    Color wallFront;
    Color wallFrontLine;
    Color mudBase;
    Color mudSpot;
    Color pathColor;
    Color pathCore;
    Color accent;
    Color particleColor;
    int particleMode; // 0: suzulen/ates bocegi, 1: asagi yagan (kar), 2: yukselis (baloncuk/kivilcim), 3: yatay (kum)
} LevelTheme;

typedef struct {
    float x;
    float y;
    float vx;
    float vy;
    float size;
    float phase;
    float alpha;
} AmbientParticle;

typedef struct {
    int ready;
    int muted;
    Sound step;
    Sound keyPickup;
    Sound win;
    Sound locked;
    Sound uiClick;
} GameAudio;

typedef struct {
    Point pos[MAX_KEYS];
    int collected[MAX_KEYS];
    int count;
    int collectedCount;
} LevelKeys;

typedef struct {
    char player[32];
    double seconds;
    int steps;
    char date[20];
} LevelScoreEntry;

typedef struct {
    LevelScoreEntry entries[MAX_SCORES_PER_LEVEL];
    int count;
} LevelLeaderboard;

static const LevelConfig LEVELS[10] = {
    {"Seviye 1",  "Cok Kolay",  9,  9, 0,  0, 1, 0, 101},
    {"Seviye 2",  "Kolay",     11, 11, 0,  0, 1, 0, 202},
    {"Seviye 3",  "Kolay+",    15, 15, 1,  8, 6, 0, 303},
    {"Seviye 4",  "Orta",      17, 17, 1, 10, 7, 1, 404},
    {"Seviye 5",  "Orta+",     21, 21, 1, 11, 7, 0, 505},
    {"Seviye 6",  "Zor",       23, 23, 1, 12, 8, 1, 606},
    {"Seviye 7",  "Zor+",      27, 27, 1, 13, 8, 1, 707},
    {"Seviye 8",  "Cok Zor",   31, 31, 1, 14, 9, 1, 808},
    {"Seviye 9",  "Uzman",     35, 35, 1, 15, 9, 2, 909},
    {"Seviye 10", "Usta",      39, 39, 1, 16, 9, 2, 1010}
};

static const LevelTheme LEVEL_THEMES[10] = {
    // 1 - Orman
    {
        "Orman",
        {14, 28, 20, 255}, {7, 16, 11, 255},
        {20, 38, 25, 255}, {15, 30, 20, 255}, {10, 21, 14, 190},
        {108, 142, 98, 255}, {58, 84, 52, 190}, {182, 214, 165, 235}, {68, 96, 62, 235},
        {54, 79, 49, 255}, {20, 34, 20, 245},
        {126, 82, 40, 240}, {68, 42, 18, 180},
        {52, 211, 153, 155}, {209, 250, 229, 255},
        {52, 211, 153, 255}, {190, 242, 100, 255}, 0
    },
    // 2 - Col
    {
        "Col",
        {38, 27, 16, 255}, {20, 14, 8, 255},
        {48, 35, 21, 255}, {39, 28, 17, 255}, {26, 18, 10, 185},
        {212, 176, 118, 255}, {132, 98, 56, 185}, {248, 228, 182, 235}, {148, 112, 64, 235},
        {126, 89, 47, 255}, {52, 34, 16, 245},
        {166, 94, 34, 240}, {96, 48, 16, 180},
        {56, 189, 248, 155}, {224, 242, 254, 255},
        {245, 158, 11, 255}, {253, 224, 130, 255}, 3
    },
    // 3 - Denizalti
    {
        "Denizalti",
        {10, 28, 44, 255}, {5, 14, 26, 255},
        {12, 34, 52, 255}, {9, 26, 42, 255}, {6, 17, 29, 190},
        {78, 136, 156, 255}, {38, 76, 94, 190}, {165, 224, 238, 235}, {44, 86, 108, 235},
        {35, 76, 94, 255}, {11, 30, 44, 245},
        {150, 92, 42, 240}, {82, 46, 18, 180},
        {103, 232, 249, 160}, {236, 254, 255, 255},
        {34, 211, 238, 255}, {165, 243, 252, 255}, 2
    },
    // 4 - Buzul
    {
        "Buzul",
        {17, 28, 46, 255}, {9, 15, 28, 255},
        {20, 34, 54, 255}, {16, 27, 45, 255}, {10, 18, 30, 190},
        {168, 200, 224, 255}, {92, 128, 160, 185}, {235, 247, 255, 245}, {98, 134, 168, 235},
        {86, 122, 156, 255}, {25, 42, 64, 245},
        {128, 92, 58, 240}, {68, 44, 24, 180},
        {250, 204, 21, 155}, {254, 249, 195, 255},
        {96, 165, 250, 255}, {224, 242, 254, 255}, 1
    },
    // 5 - Volkan
    {
        "Volkan",
        {36, 16, 16, 255}, {16, 8, 9, 255},
        {34, 20, 20, 255}, {26, 15, 16, 255}, {15, 8, 9, 195},
        {138, 98, 92, 255}, {72, 46, 44, 195}, {214, 162, 148, 235}, {84, 52, 48, 235},
        {76, 44, 42, 255}, {28, 12, 12, 245},
        {194, 65, 12, 245}, {112, 28, 8, 190},
        {56, 189, 248, 160}, {224, 242, 254, 255},
        {249, 115, 22, 255}, {253, 186, 116, 255}, 2
    },
    // 6 - Uzay
    {
        "Uzay",
        {12, 14, 34, 255}, {5, 6, 18, 255},
        {16, 19, 42, 255}, {12, 14, 32, 255}, {7, 9, 22, 190},
        {142, 156, 186, 255}, {68, 78, 108, 190}, {224, 232, 255, 240}, {78, 88, 120, 235},
        {64, 73, 104, 255}, {18, 22, 40, 245},
        {124, 58, 168, 240}, {66, 24, 96, 185},
        {56, 189, 248, 160}, {224, 242, 254, 255},
        {167, 139, 250, 255}, {226, 232, 240, 255}, 0
    },
    // 7 - Antik Tapinak
    {
        "Tapinak",
        {30, 25, 19, 255}, {15, 12, 9, 255},
        {32, 27, 21, 255}, {25, 21, 16, 255}, {15, 12, 9, 190},
        {182, 166, 134, 255}, {104, 90, 68, 190}, {232, 220, 192, 235}, {116, 100, 76, 235},
        {98, 85, 64, 255}, {36, 30, 20, 245},
        {148, 86, 24, 240}, {80, 44, 10, 185},
        {52, 211, 153, 155}, {209, 250, 229, 255},
        {234, 179, 8, 255}, {253, 230, 138, 255}, 0
    },
    // 8 - Siberpunk
    {
        "Siberpunk",
        {20, 14, 38, 255}, {8, 6, 20, 255},
        {20, 16, 38, 255}, {15, 12, 30, 255}, {44, 30, 78, 130},
        {110, 124, 162, 255}, {46, 56, 88, 195}, {116, 242, 255, 230}, {236, 72, 153, 195},
        {48, 56, 86, 255}, {14, 18, 36, 245},
        {157, 23, 77, 240}, {88, 12, 44, 185},
        {34, 211, 238, 165}, {236, 254, 255, 255},
        {244, 114, 182, 255}, {103, 232, 249, 255}, 2
    },
    // 9 - Kristal Bahce
    {
        "Kristal",
        {28, 18, 42, 255}, {13, 8, 22, 255},
        {28, 20, 42, 255}, {22, 15, 34, 255}, {14, 10, 24, 185},
        {180, 144, 192, 255}, {98, 72, 114, 190}, {242, 214, 250, 240}, {118, 86, 138, 235},
        {96, 70, 110, 255}, {32, 20, 40, 245},
        {134, 62, 124, 240}, {72, 28, 66, 185},
        {52, 211, 153, 160}, {209, 250, 229, 255},
        {232, 121, 249, 255}, {245, 208, 254, 255}, 0
    },
    // 10 - Golge Kalesi
    {
        "Kale",
        {18, 20, 30, 255}, {7, 8, 14, 255},
        {20, 23, 34, 255}, {14, 17, 26, 255}, {9, 11, 18, 195},
        {174, 184, 204, 255}, {74, 84, 104, 195}, {238, 242, 250, 240}, {102, 114, 136, 235},
        {62, 70, 88, 255}, {15, 18, 28, 245},
        {153, 27, 27, 240}, {84, 12, 12, 185},
        {251, 191, 36, 160}, {254, 249, 195, 255},
        {244, 63, 94, 255}, {253, 224, 71, 255}, 2
    }
};

static const char* LOADING_TIPS[4] = {
    "Ipucu: A* algoritmasi camurlu karelerden kacinip en dusuk maliyetli yolu secer.",
    "Ipucu: Anahtarlar cogunlukla cikis yolundan uzak cikmaz koridorlara saklanir.",
    "Ipucu: Bir sonraki seviyeyi acmak icin onceki seviyeyi bitirmen gerekir.",
    "Ipucu: Haritadaki duvarlari ve zemin maliyetlerini sadece admin hesabi degistirebilir."
};

static Font uiFontRegular;
static Font uiFontBold;
static int anyInteractiveHovered = 0;
static unsigned int levelGenCounter = 0;
static LevelLeaderboard leaderboards[10];
static AmbientParticle ambientParticles[PARTICLE_COUNT];

// ==================== YARDIMCI FONKSIYONLAR ====================

static int clampOddToMaxSize(int desired) {
    int maxAllowed = MAX_SIZE;
    if (maxAllowed % 2 == 0) maxAllowed--;
    if (desired > maxAllowed) desired = maxAllowed;
    if (desired % 2 == 0) desired--;
    if (desired < 7) desired = 7;
    return desired;
}

static int isLevelUnlocked(int levelIdx, const int completedLevels[10]) {
    if (levelIdx <= 0) return 1;
    if (levelIdx >= 10) return 0;
    return completedLevels[levelIdx - 1] != 0;
}

static void initCustomFonts(void) {
    int codepoints[256];
    int count = 0;
    for (int i = 32; i <= 126; i++) codepoints[count++] = i;
    int trChars[] = {0x00C7, 0x00E7, 0x011E, 0x011F, 0x0130, 0x0131, 0x00D6, 0x00F6, 0x015E, 0x015F, 0x00DC, 0x00FC};
    for (int i = 0; i < 12; i++) codepoints[count++] = trChars[i];

    const char* regPaths[]  = {"C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf", "C:/Windows/Fonts/tahoma.ttf"};
    const char* boldPaths[] = {"C:/Windows/Fonts/segoeuib.ttf", "C:/Windows/Fonts/arialbd.ttf", "C:/Windows/Fonts/tahomabd.ttf"};

    uiFontRegular = GetFontDefault();
    for (int i = 0; i < 3; i++) {
        if (FileExists(regPaths[i])) {
            Font loaded = LoadFontEx(regPaths[i], 36, codepoints, count);
            if (loaded.texture.id != 0) {
                uiFontRegular = loaded;
                SetTextureFilter(uiFontRegular.texture, TEXTURE_FILTER_BILINEAR);
                break;
            }
        }
    }

    uiFontBold = uiFontRegular;
    for (int i = 0; i < 3; i++) {
        if (FileExists(boldPaths[i])) {
            Font loaded = LoadFontEx(boldPaths[i], 40, codepoints, count);
            if (loaded.texture.id != 0) {
                uiFontBold = loaded;
                SetTextureFilter(uiFontBold.texture, TEXTURE_FILTER_BILINEAR);
                break;
            }
        }
    }
}

static void drawTextReg(const char* text, float x, float y, float fontSize, Color color) {
    DrawTextEx(uiFontRegular, text, (Vector2){x, y}, fontSize, 0.7f, color);
}

static void drawTextBold(const char* text, float x, float y, float fontSize, Color color) {
    DrawTextEx(uiFontBold, text, (Vector2){x + 1.0f, y + 1.0f}, fontSize, 0.8f, (Color){6, 10, 18, 175});
    DrawTextEx(uiFontBold, text, (Vector2){x, y}, fontSize, 0.8f, color);
}

static Color darkenColor(Color c, float factor) {
    return (Color){
        (unsigned char)(c.r * factor),
        (unsigned char)(c.g * factor),
        (unsigned char)(c.b * factor),
        c.a
    };
}

static Color lightenColor(Color c, int add) {
    int r = c.r + add; if (r > 255) r = 255;
    int g = c.g + add; if (g > 255) g = 255;
    int b = c.b + add; if (b > 255) b = 255;
    return (Color){(unsigned char)r, (unsigned char)g, (unsigned char)b, c.a};
}

static int drawPlumpButton(Rectangle rect, const char* label, float fontSize,
                           Color topColor, Color hoverTopColor, Color borderColor,
                           int isSelected, Vector2 mouse) {
    int hovered = CheckCollisionPointRec(mouse, rect);
    if (hovered) anyInteractiveHovered = 1;

    int pressed = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    float lipHeight = pressed ? 1.0f : 3.5f;
    float yOffset = pressed ? 2.5f : 0.0f;

    DrawRectangleRounded((Rectangle){rect.x + 1.0f, rect.y + 4.0f, rect.width, rect.height}, 0.26f, 10, (Color){5, 9, 17, 175});

    Color activeTop = (isSelected || hovered) ? hoverTopColor : topColor;
    Color activeBottom = darkenColor(activeTop, 0.74f);
    Color lipColor = darkenColor(activeTop, 0.48f);

    DrawRectangleRounded((Rectangle){rect.x, rect.y + yOffset + 2.0f, rect.width, rect.height - 1.0f}, 0.26f, 10, lipColor);

    Rectangle face = {rect.x, rect.y + yOffset, rect.width, rect.height - lipHeight};
    DrawRectangleRounded(face, 0.26f, 10, activeTop);
    DrawRectangleGradientV((int)(face.x + 3), (int)(face.y + 3), (int)(face.width - 6), (int)(face.height - 6), lightenColor(activeTop, 14), activeBottom);
    DrawLineEx((Vector2){face.x + 8.0f, face.y + 2.0f}, (Vector2){face.x + face.width - 8.0f, face.y + 2.0f}, 1.2f, (Color){255, 255, 255, 65});
    DrawRectangleRoundedLinesEx(face, 0.26f, 10, isSelected ? 2.0f : 1.3f, (hovered || isSelected) ? WHITE : borderColor);

    Vector2 textSize = MeasureTextEx(uiFontBold, label, fontSize, 0.8f);
    drawTextBold(label, face.x + (face.width - textSize.x) * 0.5f, face.y + (face.height - textSize.y) * 0.5f, fontSize, WHITE);

    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static void drawPadlockIcon(float cx, float cy, float scale, Color bodyCol) {
    float r = 4.2f * scale;
    DrawCircleLines((int)cx, (int)(cy - 2.5f * scale), r, bodyCol);
    DrawRectangleRounded((Rectangle){cx - 6.0f * scale, cy - 2.0f * scale, 12.0f * scale, 9.5f * scale}, 0.25f, 6, bodyCol);
    DrawCircle((int)cx, (int)(cy + 2.0f * scale), 1.6f * scale, (Color){15, 23, 42, 255});
    DrawRectangle((int)(cx - 0.7f * scale), (int)(cy + 2.5f * scale), (int)(1.4f * scale + 0.5f), (int)(3.0f * scale + 0.5f), (Color){15, 23, 42, 255});
}

// ==================== ARKA PLAN PARCACIKLARI ====================

static void initAmbientParticles(void) {
    for (int i = 0; i < PARTICLE_COUNT; i++) {
        ambientParticles[i].x = (float)(rand() % 1000) / 1000.0f;
        ambientParticles[i].y = (float)(rand() % 1000) / 1000.0f;
        ambientParticles[i].vx = ((float)(rand() % 100) - 50.0f) * 0.0005f;
        ambientParticles[i].vy = ((float)(rand() % 100) - 50.0f) * 0.0005f;
        ambientParticles[i].size = 1.6f + (float)(rand() % 32) * 0.1f;
        ambientParticles[i].phase = (float)(rand() % 628) * 0.01f;
        ambientParticles[i].alpha = 0.22f + (float)(rand() % 45) * 0.01f;
    }
}

static void updateAndDrawParticles(int screenW, int screenH, Color col, int mode, float dt, float now) {
    if (dt > 0.05f) dt = 0.05f;

    for (int i = 0; i < PARTICLE_COUNT; i++) {
        AmbientParticle* p = &ambientParticles[i];
        float speedMult = 0.6f + (p->size * 0.18f);

        if (mode == 0) {
            p->x += (p->vx * 0.8f + sinf(now * 0.9f + p->phase) * 0.009f) * dt;
            p->y += (p->vy * 0.8f + cosf(now * 0.7f + p->phase) * 0.009f) * dt;
        } else if (mode == 1) {
            p->x += sinf(now * 1.4f + p->phase) * 0.016f * dt;
            p->y += (0.045f * speedMult) * dt;
        } else if (mode == 2) {
            p->x += sinf(now * 1.8f + p->phase) * 0.012f * dt;
            p->y -= (0.052f * speedMult) * dt;
        } else {
            p->x += (0.075f * speedMult) * dt;
            p->y += sinf(now * 2.0f + p->phase) * 0.014f * dt;
        }

        if (p->x < -0.02f) p->x = 1.02f;
        if (p->x > 1.02f)  p->x = -0.02f;
        if (p->y < -0.02f) p->y = 1.02f;
        if (p->y > 1.02f)  p->y = -0.02f;

        float twinkle = 0.65f + 0.35f * sinf(now * 2.8f + p->phase);
        Color drawCol = col;
        drawCol.a = (unsigned char)(255.0f * p->alpha * twinkle);
        float px = p->x * (float)screenW;
        float py = p->y * (float)screenH;

        if (mode == 2 && p->size >= 3.0f) {
            DrawCircleLines((int)px, (int)py, p->size, drawCol);
        } else {
            DrawCircle((int)px, (int)py, p->size, drawCol);
        }
    }
}

// ==================== PROSEDUREL SES MOTORU ====================

static short clampSample(double v) {
    if (v > 0.95) v = 0.95;
    if (v < -0.95) v = -0.95;
    return (short)(v * 32767.0);
}

static Sound makeSoundFromPCM(short* samples, unsigned int frameCount, unsigned int sampleRate) {
    Wave w = {0};
    w.frameCount = frameCount;
    w.sampleRate = sampleRate;
    w.sampleSize = 16;
    w.channels = 1;
    w.data = (void*)samples;
    Sound s = LoadSoundFromWave(w);
    free(samples);
    return s;
}

static Sound buildStepSound(void) {
    const unsigned int sr = 44100;
    const double dur = 0.068;
    const unsigned int frames = (unsigned int)(sr * dur);
    short* samples = (short*)malloc(frames * sizeof(short));
    if (!samples) return (Sound){0};

    double phase = 0.0;
    for (unsigned int i = 0; i < frames; i++) {
        double t = (double)i / sr;
        double norm = t / dur;
        double freq = 350.0 - 155.0 * norm;
        phase += 2.0 * APP_PI * freq / sr;

        double attack = (t < 0.004) ? (t / 0.004) : 1.0;
        double env = attack * exp(-t * 46.0);
        double sig = (sin(phase) + 0.18 * sin(phase * 2.0)) * env * 0.28;
        samples[i] = clampSample(sig);
    }
    return makeSoundFromPCM(samples, frames, sr);
}

static Sound buildKeySound(void) {
    const unsigned int sr = 44100;
    const double dur = 0.36;
    const unsigned int frames = (unsigned int)(sr * dur);
    short* samples = (short*)malloc(frames * sizeof(short));
    if (!samples) return (Sound){0};

    for (unsigned int i = 0; i < frames; i++) {
        double t = (double)i / sr;
        double sig = 0.0;

        if (t < 0.20) {
            double att = (t < 0.005) ? (t / 0.005) : 1.0;
            double env = att * exp(-t * 14.0);
            sig += (sin(2.0 * APP_PI * 783.99 * t) + 0.22 * sin(2.0 * APP_PI * 1567.98 * t)) * env * 0.26;
        }
        if (t >= 0.09) {
            double t2 = t - 0.09;
            double att = (t2 < 0.005) ? (t2 / 0.005) : 1.0;
            double env = att * exp(-t2 * 10.5);
            sig += (sin(2.0 * APP_PI * 1174.66 * t2) + 0.24 * sin(2.0 * APP_PI * 2349.32 * t2)) * env * 0.30;
        }
        if (t > dur - 0.025) {
            sig *= (dur - t) / 0.025;
        }
        samples[i] = clampSample(sig);
    }
    return makeSoundFromPCM(samples, frames, sr);
}

static Sound buildWinSound(void) {
    const unsigned int sr = 44100;
    const double dur = 0.80;
    const unsigned int frames = (unsigned int)(sr * dur);
    short* samples = (short*)malloc(frames * sizeof(short));
    if (!samples) return (Sound){0};

    static const double freqs[4]  = {523.25, 659.25, 783.99, 1046.50};
    static const double starts[4] = {0.00, 0.11, 0.22, 0.34};
    static const double lens[4]   = {0.28, 0.28, 0.34, 0.46};

    for (unsigned int i = 0; i < frames; i++) {
        double t = (double)i / sr;
        double sig = 0.0;

        for (int n = 0; n < 4; n++) {
            if (t >= starts[n] && t < starts[n] + lens[n]) {
                double nt = t - starts[n];
                double att = (nt < 0.008) ? (nt / 0.008) : 1.0;
                double decayRate = (n == 3) ? 5.2 : 8.5;
                double env = att * exp(-nt * decayRate);
                double f = freqs[n];
                double tone = sin(2.0 * APP_PI * f * nt) + 0.22 * sin(2.0 * APP_PI * f * 2.0 * nt);
                sig += tone * env * ((n == 3) ? 0.24 : 0.19);
            }
        }
        if (t > dur - 0.03) {
            sig *= (dur - t) / 0.03;
        }
        samples[i] = clampSample(sig);
    }
    return makeSoundFromPCM(samples, frames, sr);
}

static Sound buildLockedSound(void) {
    const unsigned int sr = 44100;
    const double dur = 0.20;
    const unsigned int frames = (unsigned int)(sr * dur);
    short* samples = (short*)malloc(frames * sizeof(short));
    if (!samples) return (Sound){0};

    for (unsigned int i = 0; i < frames; i++) {
        double t = (double)i / sr;
        double sig = 0.0;
        if (t < 0.075) {
            double env = exp(-t * 36.0);
            sig += sin(2.0 * APP_PI * 195.0 * t) * env * 0.28;
        }
        if (t >= 0.095 && t < 0.195) {
            double t2 = t - 0.095;
            double env = exp(-t2 * 30.0);
            sig += sin(2.0 * APP_PI * 140.0 * t2) * env * 0.28;
        }
        samples[i] = clampSample(sig);
    }
    return makeSoundFromPCM(samples, frames, sr);
}

static Sound buildClickSound(void) {
    const unsigned int sr = 44100;
    const double dur = 0.038;
    const unsigned int frames = (unsigned int)(sr * dur);
    short* samples = (short*)malloc(frames * sizeof(short));
    if (!samples) return (Sound){0};

    double phase = 0.0;
    for (unsigned int i = 0; i < frames; i++) {
        double t = (double)i / sr;
        double freq = 620.0 - 200.0 * (t / dur);
        phase += 2.0 * APP_PI * freq / sr;
        double env = exp(-t * 80.0);
        samples[i] = clampSample(sin(phase) * env * 0.16);
    }
    return makeSoundFromPCM(samples, frames, sr);
}

static void initGameAudio(GameAudio* audio) {
    memset(audio, 0, sizeof(GameAudio));
    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        audio->ready = 0;
        return;
    }
    audio->ready = 1;
    audio->muted = 0;
    audio->step = buildStepSound();
    audio->keyPickup = buildKeySound();
    audio->win = buildWinSound();
    audio->locked = buildLockedSound();
    audio->uiClick = buildClickSound();
}

static void playSfx(const GameAudio* audio, Sound s, float pitch) {
    if (!audio || !audio->ready || audio->muted) return;
    if (s.stream.buffer == NULL) return;
    SetSoundPitch(s, pitch);
    PlaySound(s);
}

static void playStepSfx(const GameAudio* audio) {
    float p = 0.92f + (float)(rand() % 18) * 0.01f;
    playSfx(audio, audio->step, p);
}

static void unloadGameAudio(GameAudio* audio) {
    if (!audio || !audio->ready) return;
    if (audio->step.stream.buffer != NULL) UnloadSound(audio->step);
    if (audio->keyPickup.stream.buffer != NULL) UnloadSound(audio->keyPickup);
    if (audio->win.stream.buffer != NULL) UnloadSound(audio->win);
    if (audio->locked.stream.buffer != NULL) UnloadSound(audio->locked);
    if (audio->uiClick.stream.buffer != NULL) UnloadSound(audio->uiClick);
    CloseAudioDevice();
    audio->ready = 0;
}

// ==================== ANAHTAR DURUMU YONETIMI ====================

static void initLevelKeys(LevelKeys* ks) {
    memset(ks, 0, sizeof(LevelKeys));
}

static int getKeyMask(const LevelKeys* ks) {
    int mask = 0;
    for (int i = 0; i < ks->count; i++) {
        if (ks->collected[i]) mask |= (1 << i);
    }
    return mask;
}

static void applyKeyMask(LevelKeys* ks, int mask) {
    ks->collectedCount = 0;
    for (int i = 0; i < ks->count; i++) {
        ks->collected[i] = (mask & (1 << i)) ? 1 : 0;
        if (ks->collected[i]) ks->collectedCount++;
    }
}

static void resetKeys(LevelKeys* ks) {
    applyKeyMask(ks, 0);
}

static int findKeyAtCell(const LevelKeys* ks, int r, int c) {
    for (int i = 0; i < ks->count; i++) {
        if (ks->pos[i].row == r && ks->pos[i].col == c) return i;
    }
    return -1;
}

static int allKeysCollected(const LevelKeys* ks) {
    return (ks->collectedCount >= ks->count);
}

// ==================== ANAHTAR FARKINDA YOL BULMA (BFS & A*) ====================
// Durum = (satir, sutun, toplanan anahtar maskesi).
// Cikis hucresine ancak TUM anahtarlar alindiktan sonra girilebilir; bu yuzden bulunan
// rota once anahtarlara ugrar, sonra cikisa gider.

#define KEY_STATE_COUNT ((1 << MAX_KEYS) * MAX_SIZE * MAX_SIZE)
#define KEY_INF 0x3fffffff

typedef struct {
    int f;
    int g;
    int state;
} KeyHeapNode;

static int keyStateId(int r, int c, int mask) {
    return (mask * MAX_SIZE + r) * MAX_SIZE + c;
}

static void keyHeapPush(KeyHeapNode* heap, int* size, KeyHeapNode node) {
    if (*size >= KEY_STATE_COUNT * 4) return;
    int i = (*size)++;
    heap[i] = node;
    while (i > 0) {
        int p = (i - 1) / 2;
        if (heap[i].f < heap[p].f || (heap[i].f == heap[p].f && heap[i].g > heap[p].g)) {
            KeyHeapNode t = heap[i]; heap[i] = heap[p]; heap[p] = t;
            i = p;
        } else break;
    }
}

static KeyHeapNode keyHeapPop(KeyHeapNode* heap, int* size) {
    KeyHeapNode root = heap[0];
    heap[0] = heap[--(*size)];
    int i = 0;
    while (1) {
        int l = 2 * i + 1, r = 2 * i + 2, s = i;
        if (l < *size && (heap[l].f < heap[s].f || (heap[l].f == heap[s].f && heap[l].g > heap[s].g))) s = l;
        if (r < *size && (heap[r].f < heap[s].f || (heap[r].f == heap[s].f && heap[r].g > heap[s].g))) s = r;
        if (s == i) break;
        KeyHeapNode t = heap[i]; heap[i] = heap[s]; heap[s] = t;
        i = s;
    }
    return root;
}

// useAStar = 0 -> BFS (en az adim), 1 -> A* (en dusuk maliyet)
static PathResult solveMazeWithKeys(const Maze* maze, const LevelKeys* ks, int useAStar) {
    int keyCount = ks ? ks->count : 0;
    if (keyCount > MAX_KEYS) keyCount = MAX_KEYS;
    if (keyCount <= 0) {
        return useAStar ? solveMazeAStar(maze) : solveMazeBFS(maze);
    }

    PathResult res;
    memset(&res, 0, sizeof(PathResult));

    static int dist[KEY_STATE_COUNT];
    static int parent[KEY_STATE_COUNT];
    static unsigned char closed[KEY_STATE_COUNT];
    static int queue[KEY_STATE_COUNT];
    static KeyHeapNode heap[KEY_STATE_COUNT * 4];

    for (int i = 0; i < KEY_STATE_COUNT; i++) {
        dist[i] = KEY_INF;
        parent[i] = -1;
        closed[i] = 0;
    }

    const int fullMask = (1 << keyCount) - 1;
    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    clock_t tStart = clock();

    int startId = keyStateId(maze->startRow, maze->startCol, 0);
    int goalId = -1;
    int qHead = 0, qTail = 0, heapSize = 0;

    dist[startId] = 0;
    if (useAStar) {
        int h = abs(maze->startRow - maze->endRow) + abs(maze->startCol - maze->endCol);
        keyHeapPush(heap, &heapSize, (KeyHeapNode){h, 0, startId});
    } else {
        queue[qTail++] = startId;
    }

    while (useAStar ? (heapSize > 0) : (qHead < qTail)) {
        int curId;
        if (useAStar) {
            KeyHeapNode n = keyHeapPop(heap, &heapSize);
            curId = n.state;
            if (closed[curId]) continue;
            closed[curId] = 1;
        } else {
            curId = queue[qHead++];
        }
        res.visitedCount++;

        int cc = curId % MAX_SIZE;
        int cr = (curId / MAX_SIZE) % MAX_SIZE;
        int cm = curId / (MAX_SIZE * MAX_SIZE);

        if (cr == maze->endRow && cc == maze->endCol && cm == fullMask) {
            goalId = curId;
            break;
        }

        for (int d = 0; d < 4; d++) {
            int nr = cr + dr[d];
            int nc = cc + dc[d];
            if (nr < 0 || nr >= maze->rows || nc < 0 || nc >= maze->cols) continue;
            if (maze->grid[nr][nc] == 1) continue;

            // Cikis kapisi tum anahtarlar alinmadan kapali
            if (nr == maze->endRow && nc == maze->endCol && cm != fullMask) continue;

            int nm = cm;
            int ki = findKeyAtCell(ks, nr, nc);
            if (ki >= 0 && ki < keyCount) nm |= (1 << ki);

            int nid = keyStateId(nr, nc, nm);
            if (useAStar) {
                if (closed[nid]) continue;
                int stepCost = (maze->costs[nr][nc] > 0) ? maze->costs[nr][nc] : 1;
                int ng = dist[curId] + stepCost;
                if (ng < dist[nid]) {
                    dist[nid] = ng;
                    parent[nid] = curId;
                    int h = abs(nr - maze->endRow) + abs(nc - maze->endCol);
                    keyHeapPush(heap, &heapSize, (KeyHeapNode){ng + h, ng, nid});
                }
            } else if (dist[nid] == KEY_INF) {
                dist[nid] = dist[curId] + 1;
                parent[nid] = curId;
                queue[qTail++] = nid;
            }
        }
    }

    if (goalId != -1) {
        static Point temp[KEY_STATE_COUNT];
        int count = 0;
        for (int id = goalId; id != -1 && count < KEY_STATE_COUNT; id = parent[id]) {
            temp[count++] = (Point){(id / MAX_SIZE) % MAX_SIZE, id % MAX_SIZE};
        }
        if (count > MAX_SIZE * MAX_SIZE) count = MAX_SIZE * MAX_SIZE;

        res.found = 1;
        res.pathLength = count;
        res.steps = count - 1;
        res.totalCost = 0;
        for (int i = 0; i < count; i++) {
            res.path[i] = temp[count - 1 - i];
            if (i > 0) {
                int sc = maze->costs[res.path[i].row][res.path[i].col];
                res.totalCost += (sc > 0 ? sc : 1);
            }
        }
    }

    clock_t tEnd = clock();
    res.elapsedMs = ((double)(tEnd - tStart) / CLOCKS_PER_SEC) * 1000.0;
    return res;
}


// ==================== SEVIYE BAZLI SKOR TABLOSU (CSV) ====================

static void insertLevelScore(int levelIdx, const char* player, double seconds, int steps, const char* dateStr) {
    if (levelIdx < 0 || levelIdx >= 10) return;
    LevelLeaderboard* lb = &leaderboards[levelIdx];

    LevelScoreEntry entry;
    strncpy(entry.player, player, sizeof(entry.player) - 1);
    entry.player[sizeof(entry.player) - 1] = '\0';
    entry.seconds = seconds;
    entry.steps = steps;
    strncpy(entry.date, dateStr, sizeof(entry.date) - 1);
    entry.date[sizeof(entry.date) - 1] = '\0';

    int insertPos = lb->count;
    for (int i = 0; i < lb->count; i++) {
        if (entry.seconds < lb->entries[i].seconds - 0.0001 ||
            (fabs(entry.seconds - lb->entries[i].seconds) <= 0.0001 && entry.steps < lb->entries[i].steps)) {
            insertPos = i;
            break;
        }
    }

    if (insertPos >= MAX_SCORES_PER_LEVEL) return;

    int newCount = (lb->count < MAX_SCORES_PER_LEVEL) ? (lb->count + 1) : MAX_SCORES_PER_LEVEL;
    for (int i = newCount - 1; i > insertPos; i--) {
        lb->entries[i] = lb->entries[i - 1];
    }
    lb->entries[insertPos] = entry;
    lb->count = newCount;
}

static void saveAllLevelScores(const char* filePath) {
    FILE* fp = fopen(filePath, "w");
    if (!fp) return;

    for (int lvl = 0; lvl < 10; lvl++) {
        for (int i = 0; i < leaderboards[lvl].count; i++) {
            const LevelScoreEntry* e = &leaderboards[lvl].entries[i];
            fprintf(fp, "%d,%s,%.2f,%d,%s\n", lvl + 1, e->player, e->seconds, e->steps, e->date);
        }
    }
    fclose(fp);
}

static void loadLevelScores(const char* filePath, int bestStepsPerLevel[10]) {
    memset(leaderboards, 0, sizeof(leaderboards));
    FILE* fp = fopen(filePath, "r");
    if (!fp) return;

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = 0;
        if (line[0] == '\0') continue;

        char* p1 = strchr(line, ',');
        if (!p1) continue;
        *p1 = '\0';

        char* p2 = strchr(p1 + 1, ',');
        if (!p2) continue;
        *p2 = '\0';

        char* p3 = strchr(p2 + 1, ',');
        if (!p3) continue;
        *p3 = '\0';

        char* p4 = strchr(p3 + 1, ',');
        if (!p4) continue;
        *p4 = '\0';

        int lvlNum = atoi(line);
        const char* player = p1 + 1;
        double seconds = atof(p2 + 1);
        int steps = atoi(p3 + 1);
        const char* dateStr = p4 + 1;

        if (lvlNum >= 1 && lvlNum <= 10 && seconds >= 0.0 && steps >= 0) {
            int idx = lvlNum - 1;
            insertLevelScore(idx, player, seconds, steps, dateStr);
            if (bestStepsPerLevel[idx] == 0 || steps < bestStepsPerLevel[idx]) {
                bestStepsPerLevel[idx] = steps;
            }
        }
    }
    fclose(fp);
}

static void loadUserProgress(const char* filePath, const char* username, int completedLevels[10]) {
    memset(completedLevels, 0, 10 * sizeof(int));
    if (!username || username[0] == '\0') return;
    if (strcmp(username, "Misafir") == 0) return; // Misafir her giriste sifirdan baslasin (istemezsen bu satiri sil)

    FILE* fp = fopen(filePath, "r");
    if (!fp) return;

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = 0;
        if (line[0] == '\0') continue;

        char* p1 = strchr(line, ',');
        if (!p1) continue;
        *p1 = '\0';

        char* p2 = strchr(p1 + 1, ',');
        if (!p2) continue;
        *p2 = '\0';

        int lvlNum = atoi(line);
        const char* player = p1 + 1;

        if (lvlNum >= 1 && lvlNum <= 10 && strcmp(player, username) == 0) {
            completedLevels[lvlNum - 1] = 1;
        }
    }
    fclose(fp);
}

static void recordLevelCompletionScore(const char* filePath, int levelIdx, const char* player, double seconds, int steps) {
    time_t nowT = time(NULL);
    struct tm* ti = localtime(&nowT);
    char dateBuf[20] = "-";
    if (ti) {
        strftime(dateBuf, sizeof(dateBuf), "%d.%m.%Y %H:%M", ti);
    }
    insertLevelScore(levelIdx, player, seconds, steps, dateBuf);
    saveAllLevelScores(filePath);
}

static int countTotalRecordedScores(void) {
    int total = 0;
    for (int i = 0; i < 10; i++) total += leaderboards[i].count;
    return total;
}

static int countRegisteredUsers(const char* filePath) {
    FILE* fp = fopen(filePath, "r");
    if (!fp) return 0;
    int cnt = 0;
    char line[128];
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = 0;
        if (strchr(line, ',') != NULL) cnt++;
    }
    fclose(fp);
    return cnt;
}

// ==================== LABIRENT URETIMI (ZOR + UZAK S/E + ANAHTAR + TEK BYPASS) ====================

static void computeDistMap(const Maze* maze, int startR, int startC,
                           int dist[MAX_SIZE][MAX_SIZE], Point parent[MAX_SIZE][MAX_SIZE]) {
    for (int r = 0; r < maze->rows; r++) {
        for (int c = 0; c < maze->cols; c++) {
            dist[r][c] = -1;
            if (parent) parent[r][c] = (Point){-1, -1};
        }
    }
    if (startR < 0 || startR >= maze->rows || startC < 0 || startC >= maze->cols) return;
    if (maze->grid[startR][startC] == 1) return;

    static Point queue[MAX_SIZE * MAX_SIZE];
    int head = 0, tail = 0;
    queue[tail++] = (Point){startR, startC};
    dist[startR][startC] = 0;

    static const int dr[4] = {-1, 1, 0, 0};
    static const int dc[4] = {0, 0, -1, 1};

    while (head < tail) {
        Point cur = queue[head++];
        int curD = dist[cur.row][cur.col];
        for (int d = 0; d < 4; d++) {
            int nr = cur.row + dr[d];
            int nc = cur.col + dc[d];
            if (nr >= 0 && nr < maze->rows && nc >= 0 && nc < maze->cols &&
                maze->grid[nr][nc] != 1 && dist[nr][nc] == -1) {
                dist[nr][nc] = curD + 1;
                if (parent) parent[nr][nc] = cur;
                queue[tail++] = (Point){nr, nc};
            }
        }
    }
}

static int tracePathFromParents(int endR, int endC, const int dist[MAX_SIZE][MAX_SIZE],
                                const Point parent[MAX_SIZE][MAX_SIZE], Point outPath[MAX_SIZE * MAX_SIZE]) {
    if (dist[endR][endC] < 0) return 0;
    int len = 0;
    int r = endR, c = endC;
    while (r != -1 && c != -1 && len < MAX_SIZE * MAX_SIZE) {
        outPath[len++] = (Point){r, c};
        Point p = parent[r][c];
        r = p.row;
        c = p.col;
    }
    for (int i = 0; i < len / 2; i++) {
        Point tmp = outPath[i];
        outPath[i] = outPath[len - 1 - i];
        outPath[len - 1 - i] = tmp;
    }
    return len;
}

static int countOpenNeighbors(const Maze* maze, int r, int c) {
    int cnt = 0;
    if (r > 0 && maze->grid[r - 1][c] != 1) cnt++;
    if (r + 1 < maze->rows && maze->grid[r + 1][c] != 1) cnt++;
    if (c > 0 && maze->grid[r][c - 1] != 1) cnt++;
    if (c + 1 < maze->cols && maze->grid[r][c + 1] != 1) cnt++;
    return cnt;
}

static void randomizeStartAndEndFar(Maze* maze, int prevSRow, int prevSCol, int prevERow, int prevECol) {
    static Point candidates[MAX_SIZE * MAX_SIZE];
    static int dist[MAX_SIZE][MAX_SIZE];
    int count = 0;

    for (int r = 0; r < maze->rows; r++) {
        for (int c = 0; c < maze->cols; c++) {
            maze->costs[r][c] = 1;
            if (maze->grid[r][c] == 2 || maze->grid[r][c] == 3 || maze->grid[r][c] == 4) {
                if (r == 0 || r == maze->rows - 1 || c == 0 || c == maze->cols - 1) {
                    maze->grid[r][c] = 1;
                } else {
                    maze->grid[r][c] = 0;
                }
            }
            if (r >= 1 && r < maze->rows - 1 && c >= 1 && c < maze->cols - 1 && maze->grid[r][c] == 0) {
                candidates[count++] = (Point){r, c};
            }
        }
    }

    if (count < 2) return;

    Point bestS = candidates[0];
    Point bestE = candidates[count - 1];
    int bestScore = -1;

    int trials = (count < 16) ? count : 12;
    for (int t = 0; t < trials; t++) {
        Point sCand = candidates[rand() % count];
        for (int retry = 0; retry < 15; retry++) {
            if (!(sCand.row == prevSRow && sCand.col == prevSCol)) break;
            sCand = candidates[rand() % count];
        }

        computeDistMap(maze, sCand.row, sCand.col, dist, NULL);
        int maxDist = -1;
        for (int i = 0; i < count; i++) {
            int d = dist[candidates[i].row][candidates[i].col];
            if (d > maxDist) maxDist = d;
        }
        if (maxDist <= 0) continue;

        int threshold = (maxDist * 4) / 5;
        static Point farList[MAX_SIZE * MAX_SIZE];
        int farCount = 0;
        for (int i = 0; i < count; i++) {
            Point p = candidates[i];
            int d = dist[p.row][p.col];
            if (d >= threshold && !(p.row == sCand.row && p.col == sCand.col)) {
                farList[farCount++] = p;
            }
        }
        if (farCount == 0) continue;

        Point eCand = farList[rand() % farCount];
        for (int retry = 0; retry < 10; retry++) {
            if (!(eCand.row == prevERow && eCand.col == prevECol)) break;
            eCand = farList[rand() % farCount];
        }

        int walkDist = dist[eCand.row][eCand.col];
        int isNewStart = !(sCand.row == prevSRow && sCand.col == prevSCol);
        int isNewEnd   = !(eCand.row == prevERow && eCand.col == prevECol);
        int score = walkDist + (isNewStart ? 150 : 0) + (isNewEnd ? 150 : 0);

        if (score > bestScore) {
            bestScore = score;
            bestS = sCand;
            bestE = eCand;
        }
    }

    maze->startRow = bestS.row;
    maze->startCol = bestS.col;
    maze->endRow   = bestE.row;
    maze->endCol   = bestE.col;

    maze->grid[bestS.row][bestS.col] = 2;
    maze->costs[bestS.row][bestS.col] = 1;
    maze->grid[bestE.row][bestE.col] = 3;
    maze->costs[bestE.row][bestE.col] = 1;
}

static void placeKeysInHardSpots(const Maze* maze, int keyCount,
                                 const int shortPathMask[MAX_SIZE][MAX_SIZE],
                                 const int bypassMask[MAX_SIZE][MAX_SIZE],
                                 LevelKeys* outKeys) {
    initLevelKeys(outKeys);
    if (keyCount <= 0) return;
    if (keyCount > MAX_KEYS) keyCount = MAX_KEYS;

    static int distS[MAX_SIZE][MAX_SIZE];
    static int distE[MAX_SIZE][MAX_SIZE];
    computeDistMap(maze, maze->startRow, maze->startCol, distS, NULL);
    computeDistMap(maze, maze->endRow, maze->endCol, distE, NULL);

    for (int k = 0; k < keyCount; k++) {
        Point bestPt = {-1, -1};
        int bestScore = -100000;

        for (int r = 1; r < maze->rows - 1; r++) {
            for (int c = 1; c < maze->cols - 1; c++) {
                if (maze->grid[r][c] != 0) continue;
                if (r == maze->startRow && c == maze->startCol) continue;
                if (r == maze->endRow && c == maze->endCol) continue;
                if (distS[r][c] < 0) continue;
                if (findKeyAtCell(outKeys, r, c) != -1) continue;

                int openN = countOpenNeighbors(maze, r, c);
                int score = 0;
                if (openN == 1) score += 260;
                if (!shortPathMask[r][c]) score += 160;
                if (!bypassMask[r][c]) score += 80;
                score += distS[r][c] * 2;
                if (distE[r][c] > 0) score += distE[r][c];

                if (k > 0) {
                    int minKeyDist = 99999;
                    for (int pk = 0; pk < k; pk++) {
                        int kd = abs(r - outKeys->pos[pk].row) + abs(c - outKeys->pos[pk].col);
                        if (kd < minKeyDist) minKeyDist = kd;
                    }
                    score += minKeyDist * 6;
                }

                score += (rand() % 40);
                if (score > bestScore) {
                    bestScore = score;
                    bestPt = (Point){r, c};
                }
            }
        }

        if (bestPt.row != -1) {
            outKeys->pos[outKeys->count] = bestPt;
            outKeys->collected[outKeys->count] = 0;
            outKeys->count++;
        }
    }
}

static void resetPlayerToStart(const Maze* maze, LevelKeys* levelKeys,
                               int* pRow, int* pCol, int* facingRow, int* facingCol,
                               Point* undoStack, int* undoKeyMask, int* undoTop, int* redoTop,
                               int* manualSteps, int* won, int* timerStarted, double* startTime) {
    *pRow = maze->startRow;
    *pCol = maze->startCol;
    *facingRow = 0;
    *facingCol = 1;
    resetKeys(levelKeys);
    *undoTop = 0;
    *redoTop = 0;
    *manualSteps = 0;
    *won = 0;
    *timerStarted = 0;
    *startTime = GetTime();
    undoStack[*undoTop] = (Point){*pRow, *pCol};
    undoKeyMask[*undoTop] = 0;
    (*undoTop)++;
}

static void buildLevelMaze(Maze* maze, LevelKeys* levelKeys, int levelIdx, int useTimeSeed) {
    if (levelIdx < 0) levelIdx = 0;
    if (levelIdx > 9) levelIdx = 9;

    int prevSRow = maze->startRow;
    int prevSCol = maze->startCol;
    int prevERow = maze->endRow;
    int prevECol = maze->endCol;

    LevelConfig cfg = LEVELS[levelIdx];
    int targetRows = clampOddToMaxSize(cfg.rows);
    int targetCols = clampOddToMaxSize(cfg.cols);

    levelGenCounter++;
    unsigned int baseSeed = useTimeSeed
        ? ((unsigned int)time(NULL) * 2654435761u + levelGenCounter * 977u)
        : (cfg.seed * 1103515245u + (unsigned int)time(NULL) + levelGenCounter * 313u);

    srand(baseSeed);

    generateMazeKruskal(maze, targetRows, targetCols, 0);
    randomizeStartAndEndFar(maze, prevSRow, prevSCol, prevERow, prevECol);

    static int shortPathMask[MAX_SIZE][MAX_SIZE];
    static int bypassMask[MAX_SIZE][MAX_SIZE];
    static int distS[MAX_SIZE][MAX_SIZE];
    static int distE[MAX_SIZE][MAX_SIZE];
    static Point parentMap[MAX_SIZE][MAX_SIZE];
    static Point shortCells[MAX_SIZE * MAX_SIZE];
    static Point bypassCells[MAX_SIZE * MAX_SIZE];

    memset(shortPathMask, 0, sizeof(shortPathMask));
    memset(bypassMask, 0, sizeof(bypassMask));

    computeDistMap(maze, maze->startRow, maze->startCol, distS, parentMap);
    int shortCount = tracePathFromParents(maze->endRow, maze->endCol, distS, parentMap, shortCells);
    int p1Steps = (shortCount > 0) ? (shortCount - 1) : 0;
    for (int i = 0; i < shortCount; i++) {
        shortPathMask[shortCells[i].row][shortCells[i].col] = 1;
    }

    if (cfg.weighted && shortCount >= 5) {
        Point choke = shortCells[shortCount / 2];
        maze->grid[choke.row][choke.col] = 1;

        computeDistMap(maze, maze->startRow, maze->startCol, distS, NULL);
        computeDistMap(maze, maze->endRow, maze->endCol, distE, NULL);

        typedef struct { int r, c, extraSteps; } BridgeCand;
        static BridgeCand bridges[MAX_SIZE * MAX_SIZE];
        int bridgeCount = 0;

        for (int r = 1; r < maze->rows - 1; r++) {
            for (int c = 1; c < maze->cols - 1; c++) {
                if (maze->grid[r][c] != 1) continue;
                if (r == choke.row && c == choke.col) continue;

                int minDS = -1, minDE = -1;
                if (distS[r][c - 1] >= 0 && distE[r][c + 1] >= 0) {
                    minDS = distS[r][c - 1]; minDE = distE[r][c + 1];
                } else if (distE[r][c - 1] >= 0 && distS[r][c + 1] >= 0) {
                    minDS = distS[r][c + 1]; minDE = distE[r][c - 1];
                } else if (distS[r - 1][c] >= 0 && distE[r + 1][c] >= 0) {
                    minDS = distS[r - 1][c]; minDE = distE[r + 1][c];
                } else if (distE[r - 1][c] >= 0 && distS[r + 1][c] >= 0) {
                    minDS = distS[r + 1][c]; minDE = distE[r - 1][c];
                }

                if (minDS >= 0 && minDE >= 0) {
                    int bypassSteps = minDS + minDE + 2;
                    int extra = bypassSteps - p1Steps;
                    if (extra > 0) {
                        bridges[bridgeCount++] = (BridgeCand){r, c, extra};
                    }
                }
            }
        }

        int chosenIdx = -1;
        int bestDeltaScore = 99999;
        for (int i = 0; i < bridgeCount; i++) {
            int ex = bridges[i].extraSteps;
            int delta = (ex >= 4 && ex <= 20) ? abs(ex - 10) : (100 + ex);
            if (delta < bestDeltaScore) {
                bestDeltaScore = delta;
                chosenIdx = i;
            }
        }

        int bypassStepsActual = 0;
        int hasBypass = 0;
        if (chosenIdx >= 0) {
            int br = bridges[chosenIdx].r;
            int bc = bridges[chosenIdx].c;
            maze->grid[br][bc] = 0;
            maze->costs[br][bc] = 1;

            computeDistMap(maze, maze->startRow, maze->startCol, distS, parentMap);
            int bypassCount = tracePathFromParents(maze->endRow, maze->endCol, distS, parentMap, bypassCells);
            if (bypassCount > 0) {
                hasBypass = 1;
                bypassStepsActual = bypassCount - 1;
                for (int i = 0; i < bypassCount; i++) {
                    bypassMask[bypassCells[i].row][bypassCells[i].col] = 1;
                }
            }
        }

        maze->grid[choke.row][choke.col] = 0;

        static Point uniqueShort[MAX_SIZE * MAX_SIZE];
        int uniqueShortCount = 0;
        for (int i = 1; i < shortCount - 1; i++) {
            Point p = shortCells[i];
            if (!bypassMask[p.row][p.col]) {
                uniqueShort[uniqueShortCount++] = p;
            }
        }

        if (hasBypass && uniqueShortCount > 0) {
            int extraSteps = bypassStepsActual - p1Steps;
            if (extraSteps < 1) extraSteps = 1;
            int targetExtraCost = extraSteps + 5;

            for (int i = uniqueShortCount - 1; i > 0; i--) {
                int j = rand() % (i + 1);
                Point tmp = uniqueShort[i];
                uniqueShort[i] = uniqueShort[j];
                uniqueShort[j] = tmp;
            }

            int addedCost = 0;
            for (int i = 0; i < uniqueShortCount && addedCost < targetExtraCost; i++) {
                int mr = uniqueShort[i].row;
                int mc = uniqueShort[i].col;
                int cVal = cfg.maxMudCost - (rand() % 2);
                if (cVal < 4) cVal = 4;
                if (cVal > 9) cVal = 9;
                maze->costs[mr][mc] = cVal;
                addedCost += (cVal - 1);
            }
        }

        for (int r = 1; r < maze->rows - 1; r++) {
            for (int c = 1; c < maze->cols - 1; c++) {
                if (maze->grid[r][c] != 0) continue;
                if (shortPathMask[r][c] || bypassMask[r][c]) continue;
                if ((rand() % 100) < cfg.mudPercent) {
                    int maxSide = (cfg.maxMudCost > 3) ? (cfg.maxMudCost - 1) : 2;
                    maze->costs[r][c] = 2 + (rand() % (maxSide - 1));
                }
            }
        }

        PathResult bfsFinal = solveMazeBFS(maze);
        PathResult astarFinal = solveMazeAStar(maze);
        if (bfsFinal.found && astarFinal.found && bfsFinal.totalCost <= astarFinal.totalCost && uniqueShortCount > 0) {
            int extraNeeded = (astarFinal.totalCost - bfsFinal.totalCost) + 4;
            for (int i = 0; i < uniqueShortCount && extraNeeded > 0; i++) {
                int mr = uniqueShort[i].row;
                int mc = uniqueShort[i].col;
                int room = 9 - maze->costs[mr][mc];
                if (room <= 0) continue;
                int add = (extraNeeded > room) ? room : extraNeeded;
                maze->costs[mr][mc] += add;
                extraNeeded -= add;
            }
        }
    }

    placeKeysInHardSpots(maze, cfg.keyCount, shortPathMask, bypassMask, levelKeys);
    for (int k = 0; k < levelKeys->count; k++) {
        maze->costs[levelKeys->pos[k].row][levelKeys->pos[k].col] = 1;
    }

    maze->grid[maze->startRow][maze->startCol] = 2;
    maze->costs[maze->startRow][maze->startCol] = 1;
    maze->grid[maze->endRow][maze->endCol] = 3;
    maze->costs[maze->endRow][maze->endCol] = 1;

    srand((unsigned int)time(NULL));
}

static void loadSpecificLevel(Maze* maze, LevelKeys* levelKeys, int levelIdx) {
    buildLevelMaze(maze, levelKeys, levelIdx, 0);
}

// ==================== HARITA EKLERI (ZEMIN MALIYETI & ANAHTAR) KAYDI ====================
// CSV Kaydet / CSV Yukle haritanin duvar yapisini (grid) saklar. Zemin maliyetleri ve anahtar
// konumlari ise ayri bir yan dosyada tutulur, boylece yuklenen harita kaydedilenle birebir ayni olur.
#define MAP_EXTRAS_CSV "data/gui_harita_ek.csv"

static int saveMapExtras(const char* path, const Maze* maze, const LevelKeys* ks) {
    FILE* fp = fopen(path, "w");
    if (!fp) return 0;
    for (int i = 0; i < maze->rows; i++) {
        for (int j = 0; j < maze->cols; j++) {
            if (maze->grid[i][j] != 1 && maze->costs[i][j] > 1) {
                fprintf(fp, "C,%d,%d,%d\n", i, j, maze->costs[i][j]);
            }
        }
    }
    for (int k = 0; k < ks->count; k++) {
        fprintf(fp, "K,%d,%d\n", ks->pos[k].row, ks->pos[k].col);
    }
    fclose(fp);
    return 1;
}

// Yan dosya yoksa anahtarsiz / varsayilan maliyetli harita olarak birakir
static void loadMapExtras(const char* path, Maze* maze, LevelKeys* ks) {
    initLevelKeys(ks);
    FILE* fp = fopen(path, "r");
    if (!fp) return;

    char line[64];
    while (fgets(line, sizeof(line), fp)) {
        int a, b, c;
        if (line[0] == 'C' && sscanf(line, "C,%d,%d,%d", &a, &b, &c) == 3) {
            if (a >= 0 && a < maze->rows && b >= 0 && b < maze->cols && maze->grid[a][b] != 1 && c >= 1) {
                maze->costs[a][b] = c;
            }
        } else if (line[0] == 'K' && sscanf(line, "K,%d,%d", &a, &b) == 2) {
            if (a >= 0 && a < maze->rows && b >= 0 && b < maze->cols &&
                maze->grid[a][b] == 0 && ks->count < MAX_KEYS) {
                ks->pos[ks->count] = (Point){a, b};
                ks->collected[ks->count] = 0;
                ks->count++;
            }
        }
    }
    fclose(fp);
}

// ==================== ALTIN ANAHTAR, GIRIS VITRINI & TEMALI 2.5D LABIRENT CIZIMI ====================

static void drawGoldenKeyIcon(float cx, float cy, int cellSize, float now, int phaseIdx) {
    float bob = sinf(now * 4.5f + phaseIdx * 1.4f) * (cellSize * 0.06f);
    float pulse = 0.88f + 0.12f * sinf(now * 6.0f + phaseIdx);

    DrawCircle((int)cx, (int)(cy + bob), cellSize * 0.42f * pulse, (Color){250, 204, 21, 75});

    if (cellSize < 14) {
        DrawCircle((int)cx, (int)(cy + bob), cellSize * 0.30f, (Color){250, 204, 21, 255});
        DrawCircle((int)cx, (int)(cy + bob), cellSize * 0.13f, WHITE);
        return;
    }

    float r = cellSize * 0.20f;
    float bowX = cx - cellSize * 0.14f;
    float bowY = cy + bob;
    float thick = (cellSize >= 24) ? 3.5f : 2.5f;

    DrawLineEx((Vector2){bowX + r * 0.6f, bowY}, (Vector2){cx + cellSize * 0.30f, bowY}, thick, (Color){180, 83, 9, 255});
    DrawLineEx((Vector2){bowX + r * 0.6f, bowY - 0.5f}, (Vector2){cx + cellSize * 0.30f, bowY - 0.5f}, thick * 0.7f, (Color){254, 240, 138, 255});

    float tooth1X = cx + cellSize * 0.16f;
    float tooth2X = cx + cellSize * 0.27f;
    DrawLineEx((Vector2){tooth1X, bowY}, (Vector2){tooth1X, bowY + cellSize * 0.15f}, thick * 0.85f, (Color){250, 204, 21, 255});
    DrawLineEx((Vector2){tooth2X, bowY}, (Vector2){tooth2X, bowY + cellSize * 0.19f}, thick * 0.85f, (Color){250, 204, 21, 255});

    DrawCircle((int)bowX, (int)bowY, r, (Color){250, 204, 21, 255});
    DrawCircleLines((int)bowX, (int)bowY, r, (Color){180, 83, 9, 255});
    DrawCircle((int)bowX, (int)bowY, r * 0.45f, (Color){21, 29, 44, 255});
}

static Color withAlpha(Color c, unsigned char a) {
    return (Color){c.r, c.g, c.b, a};
}

static Color lerpColor(Color a, Color b, float t) {
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return (Color){
        (unsigned char)(a.r + (b.r - a.r) * t),
        (unsigned char)(a.g + (b.g - a.g) * t),
        (unsigned char)(a.b + (b.b - a.b) * t),
        (unsigned char)(a.a + (b.a - a.a) * t)
    };
}

static void drawUserIcon(float cx, float cy, float s, Color col) {
    DrawCircle((int)cx, (int)(cy - 3.6f * s), 3.3f * s, col);
    DrawRectangleRounded((Rectangle){cx - 5.6f * s, cy + 1.1f * s, 11.2f * s, 6.2f * s}, 0.9f, 8, col);
}

static void drawEyeIcon(float cx, float cy, float s, int slashed, Color col) {
    DrawEllipseLines((int)cx, (int)cy, 7.2f * s, 4.4f * s, col);
    DrawCircle((int)cx, (int)cy, 2.2f * s, col);
    if (slashed) {
        DrawLineEx((Vector2){cx - 6.8f * s, cy + 5.0f * s}, (Vector2){cx + 6.8f * s, cy - 5.0f * s}, 1.8f, col);
    }
}

static void drawCrestLogo(float cx, float cy, float size, float now, Color accent) {
    float pulse = 0.92f + 0.08f * sinf(now * 3.8f);
    DrawCircleGradient((Vector2){cx, cy}, size * 1.15f * pulse, withAlpha(accent, 75), withAlpha(accent, 0));

    Rectangle box = {cx - size * 0.5f, cy - size * 0.5f, size, size};
    DrawRectangleRounded((Rectangle){box.x, box.y + 3, box.width, box.height}, 0.28f, 10, (Color){4, 7, 15, 220});
    DrawRectangleRounded(box, 0.28f, 10, (Color){16, 23, 38, 250});
    DrawRectangleRoundedLinesEx(box, 0.28f, 10, 2.0f, accent);

    // Ic mini labirent cizgileri
    float pad = size * 0.20f;
    float inner = size - pad * 2.0f;
    float x0 = box.x + pad;
    float y0 = box.y + pad;
    DrawLineEx((Vector2){x0, y0 + inner * 0.34f}, (Vector2){x0 + inner * 0.62f, y0 + inner * 0.34f}, 3.2f, withAlpha(accent, 190));
    DrawLineEx((Vector2){x0 + inner * 0.38f, y0 + inner * 0.68f}, (Vector2){x0 + inner, y0 + inner * 0.68f}, 3.2f, withAlpha(accent, 190));
    DrawLineEx((Vector2){x0 + inner * 0.62f, y0}, (Vector2){x0 + inner * 0.62f, y0 + inner * 0.34f}, 3.2f, withAlpha(accent, 140));

    drawGoldenKeyIcon(cx, cy + 1.0f, (int)(size * 0.58f), now, 0);
}

static int drawGlassBtn(Rectangle rect, const char* label, float fontSize,
                        Color accent, int active, Vector2 mouse) {
    int hovered = CheckCollisionPointRec(mouse, rect);
    if (hovered) anyInteractiveHovered = 1;
    int pressed = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    float yOff = pressed ? 1.5f : 0.0f;
    Rectangle r = {rect.x, rect.y + yOff, rect.width, rect.height};

    Color bg = active
        ? withAlpha(accent, hovered ? 215 : 185)
        : (hovered ? (Color){30, 42, 66, 230} : (Color){15, 22, 36, 185});
    Color border = (hovered || active) ? withAlpha(accent, hovered ? 255 : 210) : (Color){71, 85, 105, 165};

    DrawRectangleRounded(r, 0.36f, 8, bg);
    DrawRectangleRoundedLinesEx(r, 0.36f, 8, (hovered || active) ? 1.5f : 1.0f, border);

    Vector2 sz = MeasureTextEx(uiFontBold, label, fontSize, 0.7f);
    drawTextBold(label, r.x + (r.width - sz.x) * 0.5f, r.y + (r.height - sz.y) * 0.5f, fontSize, WHITE);

    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static int drawHeroCtaBtn(Rectangle rect, const char* label, float fontSize,
                          Color baseColor, float now, Vector2 mouse) {
    int hovered = CheckCollisionPointRec(mouse, rect);
    if (hovered) anyInteractiveHovered = 1;
    int pressed = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    float yOff = pressed ? 2.0f : 0.0f;

    Rectangle face = {rect.x, rect.y + yOff, rect.width, rect.height};
    // Dis ortam pariltisi
    DrawRectangleRounded((Rectangle){face.x - 3, face.y + 4, face.width + 6, face.height + 2}, 0.28f, 10,
                         withAlpha(baseColor, hovered ? 115 : 70));

    Color top = hovered ? lightenColor(baseColor, 24) : lightenColor(baseColor, 10);
    Color bot = darkenColor(baseColor, 0.68f);
    DrawRectangleRounded(face, 0.28f, 10, top);
    DrawRectangleGradientV((int)(face.x + 4), (int)(face.y + 4), (int)(face.width - 8), (int)(face.height - 8), top, bot);

    // Periyodik isik suzulmesi
    float sweepCycle = fmodf(now * 0.55f, 1.8f);
    if (sweepCycle < 1.0f) {
        float sheenW = 68.0f;
        float sx = face.x + 12.0f + (face.width - sheenW - 24.0f) * sweepCycle;
        DrawRectangleRounded((Rectangle){sx, face.y + 3, sheenW, face.height - 6}, 0.35f, 6, (Color){255, 255, 255, 36});
    }

    // Ust parlak kenar cizgisi
    DrawLineEx((Vector2){face.x + 14.0f, face.y + 2.0f}, (Vector2){face.x + face.width - 14.0f, face.y + 2.0f}, 1.4f, (Color){255, 255, 255, 115});
    DrawRectangleRoundedLinesEx(face, 0.28f, 10, hovered ? 1.8f : 1.2f, hovered ? WHITE : withAlpha(lightenColor(baseColor, 55), 210));

    Vector2 sz = MeasureTextEx(uiFontBold, label, fontSize, 0.8f);
    drawTextBold(label, face.x + (face.width - sz.x) * 0.5f, face.y + (face.height - sz.y) * 0.5f, fontSize, WHITE);

    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static void drawKeycapBadge(float x, float y, const char* key, const char* desc, float* outNextX) {
    Vector2 kSz = MeasureTextEx(uiFontBold, key, 10, 0.5f);
    float kw = kSz.x + 12.0f;
    Rectangle kr = {x, y, kw, 19.0f};
    DrawRectangleRounded(kr, 0.30f, 5, (Color){26, 35, 54, 230});
    DrawRectangleRoundedLinesEx(kr, 0.30f, 5, 1.0f, (Color){71, 85, 105, 200});
    drawTextBold(key, x + 6.0f, y + 4.0f, 10, (Color){226, 232, 240, 255});

    float dx = x + kw + 6.0f;
    drawTextReg(desc, dx, y + 3.0f, 11, (Color){148, 163, 184, 255});
    Vector2 dSz = MeasureTextEx(uiFontRegular, desc, 11, 0.7f);
    if (outNextX) *outNextX = dx + dSz.x + 14.0f;
}

static void drawHeroMazeShowcase(Rectangle area, int themeIdx, Color liveAccent, float now) {
    static const int miniMap[7][13] = {
        {1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,2,0,0,1,0,0,0,0,0,1,3,1},
        {1,1,1,0,1,0,1,1,1,0,1,0,1},
        {1,0,0,0,0,0,1,5,0,0,0,0,1},
        {1,0,1,1,6,1,1,1,1,0,1,0,1},
        {1,0,0,0,0,0,0,0,0,0,1,0,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1}
    };
    static const Point walk[23] = {
        {1,1}, {1,2}, {1,3}, {2,3}, {3,3}, {3,4}, {3,5},
        {2,5}, {1,5}, {1,6}, {1,7}, {1,8}, {1,9}, {2,9},
        {3,9}, {3,8}, {3,7},
        {3,8}, {3,9}, {3,10}, {3,11}, {2,11}, {1,11}
    };

    const LevelTheme* th = &LEVEL_THEMES[themeIdx];
    const float segSpeed = 2.6f;
    const float totalCycle = 25.0f;
    float t = fmodf(now * segSpeed, totalCycle);
    int keyCollected = (t >= 16.0f);
    int wonPreview = (t >= 22.0f);

    // Dis isik halesi ve cam cerceve
    DrawRectangleRounded((Rectangle){area.x - 2, area.y + 8, area.width + 4, area.height}, 0.06f, 12, (Color){2, 5, 12, 195});
    DrawRectangleRounded((Rectangle){area.x - 2, area.y - 2, area.width + 4, area.height + 4}, 0.06f, 12, withAlpha(liveAccent, 38));
    DrawRectangleRounded(area, 0.06f, 12, (Color){9, 13, 24, 245});
    DrawRectangleRoundedLinesEx(area, 0.06f, 12, 1.6f, withAlpha(liveAccent, 210));

    // Ust mini baslik seridi
    float hdrH = 34.0f;
    DrawRectangleRounded((Rectangle){area.x + 2, area.y + 2, area.width - 4, hdrH}, 0.16f, 8, (Color){14, 20, 34, 245});
    DrawLineEx((Vector2){area.x + 12, area.y + hdrH + 2}, (Vector2){area.x + area.width - 12, area.y + hdrH + 2}, 1.0f, withAlpha(liveAccent, 70));

    float livePulse = 0.65f + 0.35f * sinf(now * 5.0f);
    DrawCircle((int)(area.x + 20), (int)(area.y + hdrH * 0.5f + 2), 4.5f, withAlpha((Color){52, 211, 153, 255}, (unsigned char)(255 * livePulse)));
    char leftTag[64];
    snprintf(leftTag, sizeof(leftTag), "BOLUM %02d  -  %s (%s)", themeIdx + 1, th->name, LEVELS[themeIdx].difficultyLabel);
    drawTextBold(leftTag, area.x + 32, area.y + 11, 12, WHITE);

    const char* keyTag = wonPreview ? "TAMAMLANDI!" : (keyCollected ? "ANAHTAR 1/1 - ACIK" : "ANAHTAR 0/1");
    Color keyTagCol = wonPreview ? (Color){52, 211, 153, 255} : (keyCollected ? (Color){110, 231, 183, 255} : (Color){250, 204, 21, 255});
    Vector2 ktSz = MeasureTextEx(uiFontBold, keyTag, 11, 0.7f);
    DrawRectangleRounded((Rectangle){area.x + area.width - ktSz.x - 26, area.y + 8, ktSz.x + 16, 20}, 0.45f, 6, withAlpha(keyTagCol, 42));
    DrawRectangleRoundedLinesEx((Rectangle){area.x + area.width - ktSz.x - 26, area.y + 8, ktSz.x + 16, 20}, 0.45f, 6, 1.0f, withAlpha(keyTagCol, 190));
    drawTextBold(keyTag, area.x + area.width - ktSz.x - 18, area.y + 12, 11, keyTagCol);

    // Mini 2.5D labirent yerlesimi
    float innerX = area.x + 14.0f;
    float innerY = area.y + hdrH + 10.0f;
    float innerW = area.width - 28.0f;
    float innerH = area.height - hdrH - 22.0f;
    int cellW = (int)(innerW / 13.0f);
    int cellH = (int)(innerH / 7.0f);
    int cs = (cellW < cellH) ? cellW : cellH;
    if (cs < 12) cs = 12;

    int ox = (int)(innerX + (innerW - cs * 13.0f) * 0.5f);
    int oy = (int)(innerY + (innerH - cs * 7.0f) * 0.5f);

    // 1) Zeminler
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 13; c++) {
            if (miniMap[r][c] == 1) continue;
            int x = ox + c * cs;
            int y = oy + r * cs;
            int v = miniMap[r][c];
            DrawRectangle(x, y, cs, cs, ((r + c) % 2) ? th->floorA : th->floorB);
            DrawRectangleLines(x, y, cs, cs, th->floorGrid);

            if (v == 6) {
                DrawRectangle(x + 1, y + 1, cs - 2, cs - 2, th->mudBase);
                DrawCircle((int)(x + cs * 0.30f), (int)(y + cs * 0.32f), cs * 0.11f, th->mudSpot);
                DrawCircle((int)(x + cs * 0.72f), (int)(y + cs * 0.68f), cs * 0.12f, th->mudSpot);
                Vector2 mSz = MeasureTextEx(uiFontBold, "5", cs * 0.44f, 0.5f);
                drawTextBold("5", x + (cs - mSz.x) * 0.5f, y + (cs - mSz.y) * 0.5f, cs * 0.44f, (Color){254, 243, 199, 255});
            } else if (v == 2) {
                float p = 0.88f + 0.12f * sinf(now * 4.0f);
                DrawRectangle(x + 1, y + 1, cs - 2, cs - 2, (Color){6, 95, 70, 220});
                DrawCircle(x + cs / 2, y + cs / 2, cs * 0.38f * p, (Color){16, 185, 129, 145});
                DrawCircleLines(x + cs / 2, y + cs / 2, cs * 0.34f, (Color){110, 231, 183, 255});
                Vector2 sSz = MeasureTextEx(uiFontBold, "S", cs * 0.46f, 0.4f);
                drawTextBold("S", x + (cs - sSz.x) * 0.5f, y + (cs - sSz.y) * 0.5f, cs * 0.46f, WHITE);
            } else if (v == 3) {
                if (!keyCollected) {
                    DrawRectangle(x + 1, y + 1, cs - 2, cs - 2, (Color){68, 22, 30, 240});
                    DrawRectangleLines(x + 2, y + 2, cs - 4, cs - 4, (Color){244, 63, 94, 230});
                    drawPadlockIcon(x + cs * 0.5f, y + cs * 0.52f, cs / 30.0f, (Color){253, 224, 71, 255});
                } else {
                    float p = 0.88f + 0.12f * sinf(now * 6.0f);
                    DrawRectangle(x + 1, y + 1, cs - 2, cs - 2, (Color){153, 27, 27, 235});
                    DrawCircle(x + cs / 2, y + cs / 2, cs * 0.42f * p, (Color){245, 158, 11, 175});
                    DrawCircle(x + cs / 2, y + cs / 2, cs * 0.28f, (Color){16, 185, 129, 240});
                    DrawCircleLines(x + cs / 2, y + cs / 2, cs * 0.38f, (Color){253, 224, 71, 255});
                    Vector2 eSz = MeasureTextEx(uiFontBold, "E", cs * 0.46f, 0.4f);
                    drawTextBold("E", x + (cs - eSz.x) * 0.5f, y + (cs - eSz.y) * 0.5f, cs * 0.46f, (Color){254, 249, 195, 255});
                }
            }
        }
    }

    // 2) Karakterin arkasindaki rota izi
    int curIdx = (t < 22.0f) ? (int)t : 22;
    int trailStart = (curIdx - 7 > 0) ? (curIdx - 7) : 0;
    for (int i = trailStart; i <= curIdx; i++) {
        float fade = (float)(i - trailStart + 1) / (float)(curIdx - trailStart + 2);
        float tx = ox + walk[i].col * cs + cs * 0.5f;
        float ty = oy + walk[i].row * cs + cs * 0.5f;
        DrawCircle((int)tx, (int)ty, cs * 0.15f * fade + 1.0f, withAlpha(th->pathColor, (unsigned char)(195 * fade)));
    }

    // 3) Altin anahtar veya toplanma halkasi
    float kx = ox + 7 * cs + cs * 0.5f;
    float ky = oy + 3 * cs + cs * 0.5f;
    if (!keyCollected) {
        drawGoldenKeyIcon(kx, ky, cs, now, 0);
    } else if (t < 17.6f) {
        float bt = (t - 16.0f) / 1.6f;
        DrawCircleLines((int)kx, (int)ky, cs * (0.25f + bt * 0.95f), withAlpha((Color){250, 204, 21, 255}, (unsigned char)(255 * (1.0f - bt))));
    }

    // 4) 2.5D Duvar Bloklari
    int frontH = (int)(cs * 0.25f);
    if (frontH > 8) frontH = 8;
    for (int r = 0; r < 7; r++) {
        for (int c = 0; c < 13; c++) {
            if (miniMap[r][c] != 1) continue;
            int x = ox + c * cs;
            int y = oy + r * cs;
            int floorBelow = (r + 1 < 7 && miniMap[r + 1][c] != 1);
            int floorAbove = (r - 1 >= 0 && miniMap[r - 1][c] != 1);
            int floorLeft  = (c - 1 >= 0 && miniMap[r][c - 1] != 1);
            int floorRight = (c + 1 < 13 && miniMap[r][c + 1] != 1);

            if (floorBelow) {
                DrawRectangle(x + 1, y + cs, cs, (int)(cs * 0.22f), (Color){4, 6, 12, 160});
            }
            int topH = floorBelow ? (cs - frontH) : cs;
            int grain = ((r * 31 + c * 17) % 3) * 4;
            DrawRectangle(x, y, cs, topH, lightenColor(th->wallTop, grain));
            DrawLine(x, y + topH / 2, x + cs, y + topH / 2, th->wallMortar);
            if (floorAbove) DrawRectangle(x, y, cs, 2, th->wallRimLight);
            if (floorLeft)  DrawRectangle(x, y, 2, topH, th->wallRimLight);
            if (floorRight) DrawRectangle(x + cs - 2, y, 2, topH, th->wallRimDark);

            if (floorBelow && frontH > 0) {
                int fy = y + topH;
                DrawRectangle(x, fy, cs, frontH, th->wallFront);
                DrawLine(x, fy, x + cs, fy, th->wallRimLight);
                DrawLine(x, fy + frontH - 1, x + cs, fy + frontH - 1, th->wallFrontLine);
            }
        }
    }

    // 5) Yumusak yuruyen mesaleli kasif
    float px = 0.0f, py = 0.0f;
    float fRow = 0.0f, fCol = 1.0f;
    if (t < 22.0f) {
        int i0 = (int)t;
        float frac = t - (float)i0;
        float sm = frac * frac * (3.0f - 2.0f * frac);
        Point a = walk[i0];
        Point b = walk[i0 + 1];
        px = ox + (a.col + (b.col - a.col) * sm) * cs + cs * 0.5f;
        py = oy + (a.row + (b.row - a.row) * sm) * cs + cs * 0.5f;
        fRow = (float)(b.row - a.row);
        fCol = (float)(b.col - a.col);
    } else {
        px = ox + walk[22].col * cs + cs * 0.5f;
        py = oy + walk[22].row * cs + cs * 0.5f;
        float winRing = fmodf(t - 22.0f, 1.5f) / 1.5f;
        DrawCircleLines((int)px, (int)py, cs * (0.35f + winRing * 1.1f),
                        withAlpha((Color){52, 211, 153, 255}, (unsigned char)(230 * (1.0f - winRing))));
    }

    float pr = cs * 0.34f;
    float flick = 1.0f + 0.08f * sinf(now * 14.0f);
    DrawCircleGradient((Vector2){px, py}, cs * 1.45f * flick, (Color){251, 191, 36, 95}, (Color){251, 191, 36, 0});
    DrawEllipse((int)px, (int)(py + pr * 0.78f), pr * 0.85f, pr * 0.36f, (Color){4, 6, 12, 185});
    DrawCircle((int)(px - fCol * pr * 0.30f), (int)(py - fRow * pr * 0.30f), pr * 0.90f, (Color){220, 38, 38, 255});
    DrawCircle((int)px, (int)py, pr * 0.80f, (Color){37, 99, 235, 255});
    DrawCircleLines((int)px, (int)py, pr * 0.80f, (Color){219, 234, 254, 255});
    float hx = px + fCol * pr * 0.14f;
    float hy = py + fRow * pr * 0.14f - pr * 0.08f;
    DrawCircle((int)hx, (int)hy, pr * 0.48f, (Color){253, 224, 71, 255});
    DrawCircleLines((int)hx, (int)hy, pr * 0.48f, (Color){180, 83, 9, 255});
    float torchX = px + (-fRow) * pr * 0.65f + fCol * pr * 0.24f;
    float torchY = py + (fCol) * pr * 0.65f + fRow * pr * 0.24f;
    DrawCircle((int)torchX, (int)torchY, pr * 0.34f * flick, (Color){251, 191, 36, 175});
    DrawCircle((int)torchX, (int)torchY, pr * 0.18f, (Color){254, 249, 195, 255});
}

static void drawRealisticMazeAndPlayer(const Maze* maze, const LevelKeys* levelKeys, const LevelTheme* theme,
                                       int offsetX, int offsetY, int cellSize,
                                       int playerRow, int playerCol, int facingRow, int facingCol) {
    float now = (float)GetTime();
    int exitLocked = !allKeysCollected(levelKeys);

    // 1. Katman: Temali Zeminler
    for (int r = 0; r < maze->rows; r++) {
        for (int c = 0; c < maze->cols; c++) {
            int x = offsetX + c * cellSize;
            int y = offsetY + r * cellSize;
            int cell = maze->grid[r][c];
            int cost = maze->costs[r][c];

            if (cell == 1) continue;

            int checker = (r + c) % 2;
            DrawRectangle(x, y, cellSize, cellSize, checker ? theme->floorA : theme->floorB);

            if (cellSize >= 9) {
                DrawRectangleLines(x, y, cellSize, cellSize, theme->floorGrid);
            }

            // Agirlikli Camur / Engebeli Zemin (cost > 1)
            if (cost > 1 && cell != 2 && cell != 3) {
                int extra = (cost - 2) * 8;
                Color mudBg = lightenColor(theme->mudBase, extra);
                DrawRectangle(x + 1, y + 1, cellSize - 2, cellSize - 2, mudBg);

                if (cellSize >= 14) {
                    DrawCircle((int)(x + cellSize * 0.28f), (int)(y + cellSize * 0.30f), cellSize * 0.10f, theme->mudSpot);
                    DrawCircle((int)(x + cellSize * 0.72f), (int)(y + cellSize * 0.68f), cellSize * 0.12f, theme->mudSpot);
                }
                if (cellSize >= 15) {
                    char costTxt[8];
                    snprintf(costTxt, sizeof(costTxt), "%d", cost);
                    float fSize = cellSize * 0.45f;
                    Vector2 tSz = MeasureTextEx(uiFontBold, costTxt, fSize, 0.5f);
                    drawTextBold(costTxt, x + (cellSize - tSz.x) * 0.5f, y + (cellSize - tSz.y) * 0.5f, fSize, (Color){254, 243, 199, 255});
                }
            }

            // Cozum Rotasi (BFS / A*)
            if (cell == 4) {
                float cx = x + cellSize * 0.5f;
                float cy = y + cellSize * 0.5f;
                float pulse = 0.85f + 0.15f * sinf(now * 5.0f + (r + c) * 0.5f);
                Color pathTile = theme->pathColor;
                pathTile.a = 55;
                DrawRectangle(x + 2, y + 2, cellSize - 4, cellSize - 4, pathTile);
                DrawCircle((int)cx, (int)cy, cellSize * 0.27f * pulse, theme->pathColor);
                DrawCircle((int)cx, (int)cy, cellSize * 0.15f, theme->pathCore);
            }

            // Baslangic Portali (cell == 2)
            if (cell == 2) {
                float cx = x + cellSize * 0.5f;
                float cy = y + cellSize * 0.5f;
                float pulse = 0.90f + 0.10f * sinf(now * 4.0f);
                DrawRectangle(x + 1, y + 1, cellSize - 2, cellSize - 2, (Color){6, 95, 70, 230});
                DrawCircle((int)cx, (int)cy, cellSize * 0.40f * pulse, (Color){16, 185, 129, 145});
                DrawCircleLines((int)cx, (int)cy, cellSize * 0.36f, (Color){110, 231, 183, 255});
                if (cellSize >= 14) {
                    float fSize = cellSize * 0.48f;
                    Vector2 sSz = MeasureTextEx(uiFontBold, "S", fSize, 0.5f);
                    drawTextBold("S", x + (cellSize - sSz.x) * 0.5f, y + (cellSize - sSz.y) * 0.5f, fSize, WHITE);
                }
            }

            // Cikis Kapisi (cell == 3)
            if (cell == 3) {
                float cx = x + cellSize * 0.5f;
                float cy = y + cellSize * 0.5f;
                float pulse = 0.88f + 0.12f * sinf(now * 5.5f);

                if (exitLocked) {
                    DrawRectangle(x + 1, y + 1, cellSize - 2, cellSize - 2, (Color){68, 22, 30, 245});
                    DrawRectangleLines(x + 2, y + 2, cellSize - 4, cellSize - 4, (Color){244, 63, 94, 235});
                    DrawLine(x + 3, y + 3, x + cellSize - 4, y + cellSize - 4, (Color){148, 163, 184, 150});
                    DrawLine(x + cellSize - 4, y + 3, x + 3, y + cellSize - 4, (Color){148, 163, 184, 150});
                    if (cellSize >= 14) {
                        float fSize = cellSize * 0.46f;
                        Vector2 eSz = MeasureTextEx(uiFontBold, "E", fSize, 0.5f);
                        drawTextBold("E", x + (cellSize - eSz.x) * 0.5f, y + (cellSize - eSz.y) * 0.5f, fSize, (Color){252, 165, 165, 255});
                    }
                    if (cellSize >= 18) {
                        drawPadlockIcon(x + cellSize - 7.0f, y + cellSize - 6.0f, 0.55f, (Color){253, 224, 71, 255});
                    }
                } else {
                    DrawRectangle(x + 1, y + 1, cellSize - 2, cellSize - 2, (Color){153, 27, 27, 240});
                    DrawCircle((int)cx, (int)cy, cellSize * 0.42f * pulse, (Color){245, 158, 11, 165});
                    DrawCircle((int)cx, (int)cy, cellSize * 0.28f, (Color){16, 185, 129, 240});
                    DrawCircleLines((int)cx, (int)cy, cellSize * 0.38f, (Color){253, 224, 71, 255});
                    if (cellSize >= 14) {
                        float fSize = cellSize * 0.48f;
                        Vector2 eSz = MeasureTextEx(uiFontBold, "E", fSize, 0.5f);
                        drawTextBold("E", x + (cellSize - eSz.x) * 0.5f, y + (cellSize - eSz.y) * 0.5f, fSize, (Color){254, 249, 195, 255});
                    }
                }
            }
        }
    }

    // Anahtarlar
    for (int k = 0; k < levelKeys->count; k++) {
        if (levelKeys->collected[k]) continue;
        int kr = levelKeys->pos[k].row;
        int kc = levelKeys->pos[k].col;
        int kx = offsetX + kc * cellSize;
        int ky = offsetY + kr * cellSize;
        DrawRectangleLines(kx + 1, ky + 1, cellSize - 2, cellSize - 2, (Color){250, 204, 21, 170});
        drawGoldenKeyIcon(kx + cellSize * 0.5f, ky + cellSize * 0.5f, cellSize, now, k);
    }

    // 2. Katman: Temali 2.5D Duvar Bloklari
    int frontFaceH = (cellSize >= 12) ? (int)(cellSize * 0.26f) : 0;
    if (frontFaceH > 10) frontFaceH = 10;

    for (int r = 0; r < maze->rows; r++) {
        for (int c = 0; c < maze->cols; c++) {
            if (maze->grid[r][c] != 1) continue;

            int x = offsetX + c * cellSize;
            int y = offsetY + r * cellSize;
            int hasFloorBelow = (r + 1 < maze->rows && maze->grid[r + 1][c] != 1);
            int hasFloorAbove = (r - 1 >= 0 && maze->grid[r - 1][c] != 1);
            int hasFloorLeft  = (c - 1 >= 0 && maze->grid[r][c - 1] != 1);
            int hasFloorRight = (c + 1 < maze->cols && maze->grid[r][c + 1] != 1);

            if (hasFloorBelow && cellSize >= 8) {
                DrawRectangle(x + 1, y + cellSize, cellSize, (int)(cellSize * 0.24f), (Color){4, 6, 12, 165});
            }

            int topH = hasFloorBelow ? (cellSize - frontFaceH) : cellSize;
            int grain = ((r * 37 + c * 19) % 3) * 4;
            Color stoneTop = lightenColor(theme->wallTop, grain);
            DrawRectangle(x, y, cellSize, topH, stoneTop);

            if (cellSize >= 11) {
                int midY = y + topH / 2;
                DrawLine(x, midY, x + cellSize, midY, theme->wallMortar);

                int brickOffset1 = ((r % 2) == 0) ? (cellSize / 2) : (cellSize / 4);
                int brickOffset2 = ((r % 2) == 0) ? (cellSize / 4) : ((cellSize * 3) / 4);
                DrawLine(x + brickOffset1, y, x + brickOffset1, midY, theme->wallMortar);
                DrawLine(x + brickOffset2, midY, x + brickOffset2, y + topH, theme->wallMortar);
            }

            if (hasFloorAbove) DrawRectangle(x, y, cellSize, 2, theme->wallRimLight);
            if (hasFloorLeft)  DrawRectangle(x, y, 2, topH, theme->wallRimLight);
            if (hasFloorRight) DrawRectangle(x + cellSize - 2, y, 2, topH, theme->wallRimDark);

            if (hasFloorBelow && frontFaceH > 0) {
                int fy = y + topH;
                DrawRectangle(x, fy, cellSize, frontFaceH, theme->wallFront);
                DrawLine(x, fy, x + cellSize, fy, theme->wallRimLight);
                DrawLine(x, fy + frontFaceH - 1, x + cellSize, fy + frontFaceH - 1, theme->wallFrontLine);
                if (cellSize >= 12) {
                    DrawLine(x + cellSize / 2, fy, x + cellSize / 2, fy + frontFaceH, theme->wallMortar);
                }
            }
        }
    }

    // 3. Katman: Mesaleli Kasif Karakteri
    float px = offsetX + playerCol * cellSize + cellSize * 0.5f;
    float py = offsetY + playerRow * cellSize + cellSize * 0.5f;
    float r = cellSize * 0.36f;
    if (r < 4.0f) r = 4.0f;

    float flicker = 1.0f + 0.08f * sinf(now * 14.0f);

    DrawCircleGradient((Vector2){px, py}, (float)cellSize * 1.15f * flicker, (Color){251, 191, 36, 85}, (Color){251, 191, 36, 0});
    DrawEllipse((int)px, (int)(py + r * 0.78f), r * 0.85f, r * 0.38f, (Color){4, 6, 12, 185});

    float capeX = px - facingCol * (r * 0.32f);
    float capeY = py - facingRow * (r * 0.32f);
    DrawCircle((int)capeX, (int)capeY, r * 0.92f, (Color){220, 38, 38, 255});

    DrawCircle((int)px, (int)py, r * 0.82f, (Color){37, 99, 235, 255});
    DrawCircleLines((int)px, (int)py, r * 0.82f, (Color){219, 234, 254, 255});

    float headX = px + facingCol * (r * 0.14f);
    float headY = py + facingRow * (r * 0.14f) - r * 0.08f;
    DrawCircle((int)headX, (int)headY, r * 0.50f, (Color){253, 224, 71, 255});
    DrawCircleLines((int)headX, (int)headY, r * 0.50f, (Color){180, 83, 9, 255});

    if (cellSize >= 14) {
        float eyeBaseX = headX + facingCol * (r * 0.24f);
        float eyeBaseY = headY + facingRow * (r * 0.24f);
        float perpX = (float)(-facingRow) * (r * 0.16f);
        float perpY = (float)(facingCol) * (r * 0.16f);
        DrawCircle((int)(eyeBaseX + perpX), (int)(eyeBaseY + perpY), r * 0.10f, (Color){15, 23, 42, 255});
        DrawCircle((int)(eyeBaseX - perpX), (int)(eyeBaseY - perpY), r * 0.10f, (Color){15, 23, 42, 255});

        float torchX = px + (float)(-facingRow) * (r * 0.68f) + facingCol * (r * 0.25f);
        float torchY = py + (float)(facingCol) * (r * 0.68f) + facingRow * (r * 0.25f);
        DrawCircle((int)torchX, (int)torchY, r * 0.34f * flicker, (Color){251, 191, 36, 165});
        DrawCircle((int)torchX, (int)torchY, r * 0.18f, (Color){254, 249, 195, 255});
    }
}

// ==================== KULLANICI KAYIT & GIRIS (CSV) ====================

static int authenticateUser(const char* filePath, const char* username, const char* password) {
    FILE* fp = fopen(filePath, "r");
    if (!fp) return 0;

    char line[128];
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\r\n")] = 0;
        char* comma = strchr(line, ',');
        if (!comma) continue;
        *comma = '\0';
        if (strcmp(line, username) == 0 && strcmp(comma + 1, password) == 0) {
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

// "admin" adi (buyuk/kucuk harf fark etmeksizin) disaridan kayit edilemez
static int isReservedUsername(const char* username) {
    const char* a = ADMIN_USERNAME;
    size_t i = 0;
    while (a[i] && username[i]) {
        char x = username[i], y = a[i];
        if (x >= 'A' && x <= 'Z') x = (char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z') y = (char)(y - 'A' + 'a');
        if (x != y) return 0;
        i++;
    }
    return a[i] == '\0' && username[i] == '\0';
}

static int isAdminUser(const char* username) {
    return strcmp(username, ADMIN_USERNAME) == 0;
}

// Kullanici dosyasinda admin hesabi yoksa varsayilan sifreyle olusturur
static void ensureAdminAccount(const char* filePath) {
    int hasTrailingNewline = 1;
    FILE* fp = fopen(filePath, "rb");
    if (fp) {
        char line[128];
        while (fgets(line, sizeof(line), fp)) {
            line[strcspn(line, "\r\n")] = 0;
            char* comma = strchr(line, ',');
            if (!comma) continue;
            *comma = '\0';
            if (strcmp(line, ADMIN_USERNAME) == 0) {
                fclose(fp);
                return;
            }
        }
        if (fseek(fp, -1, SEEK_END) == 0) {
            int last = fgetc(fp);
            hasTrailingNewline = (last == '\n');
        }
        fclose(fp);
    }

    fp = fopen(filePath, "ab");
    if (!fp) return;
    if (!hasTrailingNewline) fputc('\n', fp);
    fprintf(fp, "%s,%s\n", ADMIN_USERNAME, ADMIN_DEFAULT_PASSWORD);
    fclose(fp);
}

static int registerUser(const char* filePath, const char* username, const char* password) {
    if (isReservedUsername(username)) return -2;

    FILE* fp = fopen(filePath, "r");
    if (fp) {
        char line[128];
        while (fgets(line, sizeof(line), fp)) {
            line[strcspn(line, "\r\n")] = 0;
            char* comma = strchr(line, ',');
            if (!comma) continue;
            *comma = '\0';
            if (strcmp(line, username) == 0) {
                fclose(fp);
                return -1;
            }
        }
        fclose(fp);
    }

    fp = fopen(filePath, "a");
    if (!fp) return 0;
    fprintf(fp, "%s,%s\n", username, password);
    fclose(fp);
    return 1;
}

static void handleTextInput(char* buffer, int maxLen, int isFocused) {
    if (!isFocused) return;
    int key = GetCharPressed();
    while (key > 0) {
        int len = (int)strlen(buffer);
        if (key >= 33 && key <= 125 && key != ',' && len < maxLen) {
            buffer[len] = (char)key;
            buffer[len + 1] = '\0';
        }
        key = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE)) {
        int len = (int)strlen(buffer);
        if (len > 0) buffer[len - 1] = '\0';
    }
}

// ==================== ANA ARAYUZ DONGUSU ====================

void runMazeGUI(void) {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(1280, 800, "Labirent & Harita Oyun Motoru - 2D Arayuz");
    SetWindowMinSize(1024, 680);
    ToggleBorderlessWindowed();
    SetTargetFPS(60);
    initCustomFonts();
    srand((unsigned int)time(NULL));
    initAmbientParticles();

    const char* usersCsv = "data/kullanicilar.csv";
    const char* defaultCsv = "data/ornek_harita.csv";
    const char* savedCsv = "data/gui_harita.csv";
    const char* scoreCsv = "data/skorlar.csv";
    const char* scoreJson = "data/skorlar.json";
    ensureAdminAccount(usersCsv);

    AppScreen currentScreen = SCREEN_LOADING;
    AppScreen scoreboardReturnScreen = SCREEN_LEVEL_SELECT;
    int scoreboardLevel = 0;
    double pauseStartedAt = 0.0;

    float loadProgress = 0.0f;
    float loadDisplayProgress = 0.0f;
    int initStage = 0;
    int registeredUsersCount = 0;
    GameAudio audio;
    memset(&audio, 0, sizeof(GameAudio));

    int isRegisterTab = 0;
    int activeField = 0;
    int showPassword = 0;
    int shouldExitApp = 0;
    float complexityScroll = 0.0f;
    char complexityMsg[128] = "";

    char authUser[32] = "";
    char authPass[32] = "";
    char authMsg[128] = "Devam etmek icin oturum acin veya yeni kayit olusturun.";
    int authMsgError = 0;

    char loggedInUser[32] = "Misafir";
    int adminEditMode = 0;      // Admin duzenleme modu (sadece admin icin aktif olabilir)
    int adminWasLoggedIn = 0;

    int completedLevels[10] = {0};
    int bestStepsPerLevel[10] = {0};
    int lastCompletedLevel = -1;
    int hasVictoryBanner = 0;
    char levelSelectBanner[220] = "Seviyeler sirali olarak acilir. Oynamak icin acik bir kart sec.";

    Maze maze;
    memset(&maze, 0, sizeof(Maze));
    LevelKeys levelKeys;
    initLevelKeys(&levelKeys);

    int currentLevel = 0;
    char statusMsg[220] = "Seviye 1 yuklendi.";
    int playerRow = 0;
    int playerCol = 0;
    int facingRow = 0;
    int facingCol = 1;

    static Point undoStack[MAX_SIZE * MAX_SIZE];
    static int undoKeyMask[MAX_SIZE * MAX_SIZE];
    static Point redoStack[MAX_SIZE * MAX_SIZE];
    static int redoKeyMask[MAX_SIZE * MAX_SIZE];
    int undoTop = 0;
    int redoTop = 0;
    int manualSteps = 0;
    int won = 0;
    int manualTimerStarted = 0;
    double manualStartTime = GetTime();
    float moveHoldTimer = 0.0f;
    double lastLockedSfxTime = 0.0;

    PathResult lastBfs = {0};
    PathResult lastAstar = {0};

    while (!WindowShouldClose() && !shouldExitApp) {
        int isBorderlessFull = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);

        if (!isBorderlessFull && IsWindowMaximized()) {
            ClearWindowState(FLAG_WINDOW_MAXIMIZED);
            ToggleBorderlessWindowed();
            isBorderlessFull = 1;
        }

        if (IsKeyPressed(KEY_F11)) {
            ToggleBorderlessWindowed();
            isBorderlessFull = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
        }

        int screenWidth = GetScreenWidth();
        int screenHeight = GetScreenHeight();
        anyInteractiveHovered = 0;
        Vector2 mouse = GetMousePosition();
        float dt = GetFrameTime();
        float now = (float)GetTime();

        // ============================================================
        // EKRAN 0: YUKLENME EKRANI
        // ============================================================
        if (currentScreen == SCREEN_LOADING) {
            loadProgress += dt * 0.44f;
            if (loadProgress > 1.0f) loadProgress = 1.0f;

            int skipLoad = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
            if (skipLoad) loadProgress = 1.0f;

            if (initStage == 0 && loadProgress >= 0.16f) {
                initGameAudio(&audio);
                initStage = 1;
            }
            if (initStage == 1 && loadProgress >= 0.44f) {
                loadLevelScores(LEVEL_SCORES_CSV, bestStepsPerLevel);
                registeredUsersCount = countRegisteredUsers(usersCsv);
                initStage = 2;
            }
            if (initStage == 2 && loadProgress >= 0.72f) {
                loadSpecificLevel(&maze, &levelKeys, 0);
                resetPlayerToStart(&maze, &levelKeys, &playerRow, &playerCol, &facingRow, &facingCol,
                                   undoStack, undoKeyMask, &undoTop, &redoTop,
                                   &manualSteps, &won, &manualTimerStarted, &manualStartTime);
                snprintf(statusMsg, sizeof(statusMsg), "%s (%dx%d | %s) hazir!",
                         LEVELS[0].name, maze.rows, maze.cols, LEVEL_THEMES[0].name);
                initStage = 3;
            }

            loadDisplayProgress += (loadProgress - loadDisplayProgress) * ((dt * 8.0f > 1.0f) ? 1.0f : (dt * 8.0f));
            if (loadProgress >= 1.0f) loadDisplayProgress = 1.0f;

            const char* loadStepTxt = "Arayuz ve Turkce fontlar yukleniyor...";
            if (loadDisplayProgress >= 0.18f) loadStepTxt = "Prosedurel ses motoru ve efektler hazirlaniyor...";
            if (loadDisplayProgress >= 0.46f) loadStepTxt = "Kayitli skorlar ve acik seviyeler okunuyor...";
            if (loadDisplayProgress >= 0.74f) loadStepTxt = "10 farkli dunya temasi ve labirent uretiliyor...";
            if (loadDisplayProgress >= 0.96f) loadStepTxt = "Hazir! Giris ekranina yonlendiriliyor...";

            BeginDrawing();
            DrawRectangleGradientV(0, 0, screenWidth, screenHeight, (Color){12, 18, 34, 255}, (Color){6, 9, 18, 255});
            DrawCircleGradient((Vector2){screenWidth * 0.5f, screenHeight * 0.42f}, 360.0f, (Color){56, 189, 248, 36}, (Color){6, 9, 18, 0});
            DrawCircleGradient((Vector2){screenWidth * 0.35f, screenHeight * 0.68f}, 280.0f, (Color){16, 185, 129, 26}, (Color){6, 9, 18, 0});
            updateAndDrawParticles(screenWidth, screenHeight, (Color){125, 211, 252, 255}, 0, dt, now);

            float cx = screenWidth * 0.5f;
            float cy = screenHeight * 0.44f;

            float emblemSize = 112.0f;
            float pulse = 0.95f + 0.05f * sinf(now * 4.0f);
            DrawCircleGradient((Vector2){cx, cy - 58}, 92.0f * pulse, (Color){245, 158, 11, 50}, (Color){6, 9, 18, 0});
            Rectangle embRect = {cx - emblemSize * 0.5f, cy - 58 - emblemSize * 0.5f, emblemSize, emblemSize};
            DrawRectangleRounded(embRect, 0.22f, 12, (Color){18, 26, 44, 245});
            DrawRectangleRoundedLinesEx(embRect, 0.22f, 12, 2.2f, (Color){56, 189, 248, 255});

            float gx = embRect.x + 18;
            float gy = embRect.y + 18;
            float gs = 76.0f;
            DrawLineEx((Vector2){gx, gy + gs * 0.33f}, (Vector2){gx + gs * 0.66f, gy + gs * 0.33f}, 5.0f, (Color){148, 163, 184, 220});
            DrawLineEx((Vector2){gx + gs * 0.33f, gy + gs * 0.66f}, (Vector2){gx + gs, gy + gs * 0.66f}, 5.0f, (Color){148, 163, 184, 220});
            drawGoldenKeyIcon(cx, cy - 58, 46, now, 0);

            const char* mainTitle = "LABIRENT & HARITA OYUN MOTORU";
            Vector2 tSz = MeasureTextEx(uiFontBold, mainTitle, 32, 0.8f);
            drawTextBold(mainTitle, cx - tSz.x * 0.5f, cy + 20, 32, WHITE);

            const char* subTitle = "10 Temali Dunya  |  Anahtar Sistemi  |  BFS & A*  |  Skor Tablosu";
            Vector2 sSz = MeasureTextEx(uiFontRegular, subTitle, 16, 0.7f);
            drawTextReg(subTitle, cx - sSz.x * 0.5f, cy + 62, 16, (Color){56, 189, 248, 255});

            float barW = 480.0f;
            if (barW > screenWidth - 100.0f) barW = (float)screenWidth - 100.0f;
            float barH = 22.0f;
            float barX = cx - barW * 0.5f;
            float barY = cy + 114.0f;

            DrawRectangleRounded((Rectangle){barX, barY, barW, barH}, 0.5f, 10, (Color){19, 28, 46, 255});
            DrawRectangleRoundedLinesEx((Rectangle){barX, barY, barW, barH}, 0.5f, 10, 1.5f, (Color){71, 85, 105, 255});

            float fillW = (barW - 6.0f) * loadDisplayProgress;
            if (fillW > 8.0f) {
                DrawRectangleRounded((Rectangle){barX + 3, barY + 3, fillW, barH - 6}, 0.5f, 10, (Color){16, 185, 129, 255});
                DrawRectangleRounded((Rectangle){barX + 3, barY + 3, fillW, (barH - 6) * 0.45f}, 0.5f, 10, (Color){110, 231, 183, 140});
            }

            char pctTxt[16];
            snprintf(pctTxt, sizeof(pctTxt), "%%%d", (int)(loadDisplayProgress * 100.0f + 0.5f));
            Vector2 pSz = MeasureTextEx(uiFontBold, pctTxt, 15, 0.8f);
            drawTextBold(pctTxt, barX + barW - pSz.x, barY - 24, 15, (Color){251, 191, 36, 255});
            drawTextReg(loadStepTxt, barX, barY - 23, 14, (Color){203, 213, 225, 255});

            int tipIdx = ((int)(now / 1.8f)) % 4;
            Vector2 tipSz = MeasureTextEx(uiFontRegular, LOADING_TIPS[tipIdx], 14, 0.7f);
            drawTextReg(LOADING_TIPS[tipIdx], cx - tipSz.x * 0.5f, barY + 44, 14, (Color){148, 163, 184, 255});

            const char* skipHint = "(Hemen gecmek icin SPACE, ENTER veya sol tikla)";
            Vector2 skSz = MeasureTextEx(uiFontRegular, skipHint, 12, 0.7f);
            drawTextReg(skipHint, cx - skSz.x * 0.5f, (float)screenHeight - 40.0f, 12, (Color){100, 116, 139, 255});

            EndDrawing();

            if (loadDisplayProgress >= 1.0f && initStage >= 3) {
                currentScreen = SCREEN_AUTH;
            }
            continue;
        }

        // ============================================================
        // EKRAN 1: SINEMATIK & TEMA TEPKILI GIRIS EKRANI
        // ============================================================
        if (currentScreen == SCREEN_AUTH) {
            static int authThemeIdx = 0;
            static int authAutoCycle = 1;
            static float authThemeTimer = 0.0f;
            static float authTabAnim = 0.0f;
            static int authBlendInit = 0;
            static Color curBgTop, curBgBot, curAccent, curParticle;

            if (!authBlendInit) {
                curBgTop    = LEVEL_THEMES[0].bgTop;
                curBgBot    = LEVEL_THEMES[0].bgBottom;
                curAccent   = LEVEL_THEMES[0].accent;
                curParticle = LEVEL_THEMES[0].particleColor;
                authBlendInit = 1;
            }

            if (authAutoCycle) {
                authThemeTimer += dt;
                if (authThemeTimer >= 4.2f) {
                    authThemeTimer = 0.0f;
                    authThemeIdx = (authThemeIdx + 1) % 10;
                }
            }

            const LevelTheme* activeTh = &LEVEL_THEMES[authThemeIdx];
            float blendRate = (dt * 4.2f > 1.0f) ? 1.0f : (dt * 4.2f);
            curBgTop    = lerpColor(curBgTop,    activeTh->bgTop,         blendRate);
            curBgBot    = lerpColor(curBgBot,    activeTh->bgBottom,      blendRate);
            curAccent   = lerpColor(curAccent,   activeTh->accent,        blendRate);
            curParticle = lerpColor(curParticle, activeTh->particleColor, blendRate);

            float targetTab = isRegisterTab ? 1.0f : 0.0f;
            authTabAnim += (targetTab - authTabAnim) * ((dt * 12.0f > 1.0f) ? 1.0f : (dt * 12.0f));

            const float topBarH = 56.0f;
            float availH = (float)screenHeight - topBarH;
            float totalW = (float)screenWidth - 68.0f;
            if (totalW > 1240.0f) totalW = 1240.0f;

            float rightW = (totalW >= 1040.0f) ? 444.0f : 402.0f;
            float gap = (totalW >= 1080.0f) ? 48.0f : 28.0f;
            float leftW = totalW - rightW - gap;

            float groupH = 568.0f;
            if (availH - 42.0f < groupH) groupH = availH - 42.0f;
            if (groupH < 538.0f) groupH = 538.0f;

            float groupX = ((float)screenWidth - totalW) * 0.5f;
            float groupY = topBarH + (availH - groupH) * 0.5f;
            if (groupY < topBarH + 14.0f) groupY = topBarH + 14.0f;

            float leftX = groupX;
            float rightX = groupX + leftW + gap;
            Rectangle card = {rightX, groupY, rightW, groupH};

            float inPad = 28.0f;
            float inW = rightW - inPad * 2.0f;
            Rectangle tabBar    = {rightX + inPad, groupY + 96.0f, inW, 44.0f};
            Rectangle tabLogin  = {tabBar.x + 4.0f, tabBar.y + 4.0f, (tabBar.width - 8.0f) * 0.5f, tabBar.height - 8.0f};
            Rectangle tabReg    = {tabLogin.x + tabLogin.width, tabBar.y + 4.0f, tabLogin.width, tabBar.height - 8.0f};
            Rectangle boxUser   = {rightX + inPad, groupY + 180.0f, inW, 46.0f};
            Rectangle boxPass   = {rightX + inPad, groupY + 262.0f, inW - 56.0f, 46.0f};
            Rectangle btnEye    = {rightX + inPad + inW - 48.0f, groupY + 262.0f, 48.0f, 46.0f};
            Rectangle btnSubmit = {rightX + inPad, groupY + 328.0f, inW, 48.0f};
            Rectangle btnGuest  = {rightX + inPad, groupY + 404.0f, inW, 42.0f};

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (CheckCollisionPointRec(mouse, boxUser)) activeField = 0;
                else if (CheckCollisionPointRec(mouse, boxPass)) activeField = 1;
            }
            if (IsKeyPressed(KEY_TAB)) activeField = 1 - activeField;

            handleTextInput(authUser, 24, activeField == 0);
            handleTextInput(authPass, 24, activeField == 1);

            int completedCnt = 0;
            for (int i = 0; i < 10; i++) if (completedLevels[i]) completedCnt++;
            int totalScores = countTotalRecordedScores();

            BeginDrawing();
            // 1) Sinematik temali arka plan + ortam isiklari + hafif perspektif izgarasi
            DrawRectangleGradientV(0, 0, screenWidth, screenHeight, curBgTop, curBgBot);
            float orbX1 = screenWidth * 0.24f + sinf(now * 0.35f) * 40.0f;
            float orbY1 = screenHeight * 0.36f + cosf(now * 0.28f) * 28.0f;
            DrawCircleGradient((Vector2){orbX1, orbY1}, 460.0f, withAlpha(curAccent, 46), withAlpha(curBgBot, 0));
            DrawCircleGradient((Vector2){screenWidth * 0.84f, screenHeight * 0.66f}, 420.0f, withAlpha(curParticle, 30), withAlpha(curBgBot, 0));

            for (int gx = 0; gx < screenWidth; gx += 56) DrawLine(gx, 0, gx, screenHeight, (Color){255, 255, 255, 11});
            for (int gy = 0; gy < screenHeight; gy += 56) DrawLine(0, gy, screenWidth, gy, (Color){255, 255, 255, 11});
            updateAndDrawParticles(screenWidth, screenHeight, curParticle, activeTh->particleMode, dt, now);

            // Hafif kenar kararmasi (sinematik vinyet)
            DrawRectangleGradientV(0, 0, screenWidth, 110, (Color){2, 4, 10, 115}, (Color){2, 4, 10, 0});
            DrawRectangleGradientV(0, screenHeight - 120, screenWidth, 120, (Color){2, 4, 10, 0}, (Color){2, 4, 10, 145});

            // 2) Seffaf ince ust bar
            DrawRectangle(0, 0, screenWidth, (int)topBarH, (Color){8, 12, 22, 185});
            DrawLine(0, (int)topBarH, screenWidth, (int)topBarH, withAlpha(curAccent, 65));
            DrawCircle(28, 28, 6.0f, curAccent);
            DrawCircle(28, 28, 11.0f, withAlpha(curAccent, 55));
            drawTextBold("LABIRENT", 46, 17, 18, WHITE);
            drawTextReg("2D OYUN MOTORU", 142, 20, 13, (Color){148, 163, 184, 255});

            if (drawGlassBtn((Rectangle){(float)screenWidth - 364.0f, 11.0f, 94.0f, 34.0f},
                             audio.muted ? "Sessiz" : "Ses Acik", 12, curAccent, !audio.muted, mouse)) {
                audio.muted = !audio.muted;
                playSfx(&audio, audio.uiClick, 1.0f);
            }
            if (drawGlassBtn((Rectangle){(float)screenWidth - 262.0f, 11.0f, 144.0f, 34.0f},
                             isBorderlessFull ? "Pencere (F11)" : "Tam Ekran (F11)", 12, curAccent, 0, mouse)) {
                playSfx(&audio, audio.uiClick, 1.0f);
                ToggleBorderlessWindowed();
            }
            if (drawGlassBtn((Rectangle){(float)screenWidth - 110.0f, 11.0f, 86.0f, 34.0f},
                             "Kapat", 12, (Color){239, 68, 68, 255}, 0, mouse)) {
                shouldExitApp = 1;
            }

            // 3) SOL HERO VITRIN (kutusuz, nefes alan oyun tanitim alani)
            float heroY = groupY + 4.0f;
            float crestSz = 66.0f;
            drawCrestLogo(leftX + crestSz * 0.5f, heroY + crestSz * 0.5f + 4.0f, crestSz, now, curAccent);

            DrawRectangleRounded((Rectangle){leftX + crestSz + 18.0f, heroY + 4.0f, 156.0f, 20.0f}, 0.5f, 6, withAlpha(curAccent, 42));
            DrawRectangleRoundedLinesEx((Rectangle){leftX + crestSz + 18.0f, heroY + 4.0f, 156.0f, 20.0f}, 0.5f, 6, 1.0f, withAlpha(curAccent, 165));
            drawTextBold("10 TEMALI LABIRENT", leftX + crestSz + 30.0f, heroY + 8.0f, 11, WHITE);

            drawTextBold("LABIRENT DUNYASI", leftX + crestSz + 18.0f, heroY + 26.0f, 31, WHITE);
            drawTextReg("Anahtarlari topla, camurlari as ve en hizli rekoru kir.", leftX + crestSz + 19.0f, heroY + 62.0f, 14, (Color){203, 213, 225, 255});

            float showcaseY = heroY + 100.0f;
            float showcaseH = groupH - 252.0f;
            if (showcaseH < 248.0f) showcaseH = 248.0f;
            if (showcaseH > 322.0f) showcaseH = 322.0f;
            drawHeroMazeShowcase((Rectangle){leftX, showcaseY, leftW, showcaseH}, authThemeIdx, curAccent, now);

            // Tiklanabilir 10 tema secici seridi + otomatik ilerleme cubugu
            float stripY = showcaseY + showcaseH + 14.0f;
            DrawRectangleRounded((Rectangle){leftX, stripY, leftW, 44.0f}, 0.28f, 8, (Color){11, 16, 28, 195});
            DrawRectangleRoundedLinesEx((Rectangle){leftX, stripY, leftW, 44.0f}, 0.28f, 8, 1.0f, withAlpha(curAccent, 85));

            drawTextBold("TEMA:", leftX + 16.0f, stripY + 15.0f, 11, (Color){148, 163, 184, 255});
            float dotStart = leftX + 70.0f;
            float dotStep = (leftW - 156.0f) / 10.0f;
            if (dotStep > 32.0f) dotStep = 32.0f;
            for (int ti = 0; ti < 10; ti++) {
                float dcx = dotStart + ti * dotStep + dotStep * 0.5f;
                float dcy = stripY + 22.0f;
                int sel = (authThemeIdx == ti);
                Rectangle hit = {dcx - 12.0f, dcy - 14.0f, 24.0f, 28.0f};
                int hov = CheckCollisionPointRec(mouse, hit);
                if (hov) anyInteractiveHovered = 1;

                if (sel) {
                    DrawCircleLines((int)dcx, (int)dcy, 10.5f, WHITE);
                    DrawCircle((int)dcx, (int)dcy, 7.2f, LEVEL_THEMES[ti].accent);
                } else {
                    DrawCircle((int)dcx, (int)dcy, hov ? 6.8f : 5.2f, withAlpha(LEVEL_THEMES[ti].accent, hov ? 255 : 175));
                }

                if (hov && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    authThemeIdx = ti;
                    authThemeTimer = 0.0f;
                    authAutoCycle = 0;
                    playSfx(&audio, audio.uiClick, 0.95f + ti * 0.03f);
                }
            }

            if (drawGlassBtn((Rectangle){leftX + leftW - 76.0f, stripY + 9.0f, 64.0f, 26.0f},
                             authAutoCycle ? "Oto On" : "Sabit", 11, curAccent, authAutoCycle, mouse)) {
                authAutoCycle = !authAutoCycle;
                authThemeTimer = 0.0f;
                playSfx(&audio, audio.uiClick, 1.0f);
            }

            if (authAutoCycle) {
                float progW = (leftW - 24.0f) * (authThemeTimer / 4.2f);
                DrawRectangleRounded((Rectangle){leftX + 12.0f, stripY + 40.0f, progW, 2.5f}, 0.5f, 4, curAccent);
            }

            // 3 cam istatistik cipi (ikonlu)
            float statY = stripY + 58.0f;
            float statGap = 14.0f;
            float statW = (leftW - statGap * 2.0f) / 3.0f;
            float statH = 66.0f;

            char stVal[3][24];
            snprintf(stVal[0], sizeof(stVal[0]), "%d", registeredUsersCount);
            snprintf(stVal[1], sizeof(stVal[1]), "%d / 10", completedCnt);
            snprintf(stVal[2], sizeof(stVal[2]), "%d", totalScores);
            static const char* stLbl[3] = {"Kayitli Oyuncu", "Acilan Seviye", "Toplam Rekor"};
            Color stCols[3] = {(Color){56, 189, 248, 255}, (Color){52, 211, 153, 255}, (Color){251, 191, 36, 255}};

            for (int s = 0; s < 3; s++) {
                float sx = leftX + s * (statW + statGap);
                DrawRectangleRounded((Rectangle){sx, statY, statW, statH}, 0.20f, 8, (Color){12, 18, 30, 200});
                DrawRectangleRoundedLinesEx((Rectangle){sx, statY, statW, statH}, 0.20f, 8, 1.0f, withAlpha(stCols[s], 95));

                float icx = sx + 26.0f;
                float icy = statY + statH * 0.5f;
                DrawCircle((int)icx, (int)icy, 15.0f, withAlpha(stCols[s], 35));
                if (s == 0) {
                    drawUserIcon(icx, icy, 0.95f, stCols[s]);
                } else if (s == 1) {
                    float pct = (float)completedCnt / 10.0f;
                    DrawRing((Vector2){icx, icy}, 7.0f, 10.0f, 0.0f, 360.0f, 20, withAlpha(stCols[s], 55));
                    if (pct > 0.01f) DrawRing((Vector2){icx, icy}, 7.0f, 10.0f, -90.0f, -90.0f + 360.0f * pct, 24, stCols[s]);
                } else {
                    DrawRectangleRounded((Rectangle){icx - 7.5f, icy - 1.0f, 4.0f, 8.0f}, 0.4f, 4, withAlpha(stCols[s], 185));
                    DrawRectangleRounded((Rectangle){icx - 2.0f, icy - 7.0f, 4.0f, 14.0f}, 0.4f, 4, stCols[s]);
                    DrawRectangleRounded((Rectangle){icx + 3.5f, icy - 4.0f, 4.0f, 11.0f}, 0.4f, 4, withAlpha(stCols[s], 215));
                }

                drawTextBold(stVal[s], sx + 50.0f, statY + 13.0f, 20, WHITE);
                drawTextReg(stLbl[s], sx + 50.0f, statY + 38.0f, 11, (Color){148, 163, 184, 255});
            }

            // 4) SAG CAM GIRIS KARTI
            DrawRectangleRounded((Rectangle){card.x - 4, card.y + 10, card.width + 8, card.height}, 0.05f, 12, (Color){2, 4, 10, 210});
            DrawRectangleRounded((Rectangle){card.x - 2, card.y - 2, card.width + 4, card.height + 4}, 0.05f, 12, withAlpha(curAccent, 42));
            DrawRectangleRounded(card, 0.05f, 12, (Color){15, 21, 35, 236});
            DrawRectangleRoundedLinesEx(card, 0.05f, 12, 1.4f, withAlpha(curAccent, 130));
            DrawRectangleRounded((Rectangle){card.x + 28, card.y + 1, card.width - 56, 3.5f}, 0.5f, 6, curAccent);

            const char* cardTitle = isRegisterTab ? "Hesap Olustur" : "Tekrar Hos Geldin";
            const char* cardSub   = isRegisterTab ? "Sirali ilerlemeni ve skorlarini kaydet" : "Kalinan seviyeden devam etmek icin giris yap";
            drawTextBold(cardTitle, rightX + inPad, groupY + 26.0f, 27, WHITE);
            drawTextReg(cardSub, rightX + inPad, groupY + 61.0f, 13, (Color){148, 163, 184, 255});

            // Kayan animasyonlu sekme cubugu
            DrawRectangleRounded(tabBar, 0.30f, 8, (Color){9, 13, 24, 245});
            DrawRectangleRoundedLinesEx(tabBar, 0.30f, 8, 1.0f, (Color){51, 65, 85, 160});
            float pillX = tabLogin.x + authTabAnim * tabLogin.width;
            Color tabCol = isRegisterTab ? (Color){16, 185, 129, 255} : curAccent;
            DrawRectangleRounded((Rectangle){pillX, tabLogin.y, tabLogin.width, tabLogin.height}, 0.28f, 8, withAlpha(tabCol, 220));

            if (CheckCollisionPointRec(mouse, tabLogin)) {
                anyInteractiveHovered = 1;
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    playSfx(&audio, audio.uiClick, 1.0f);
                    isRegisterTab = 0;
                    authMsgError = 0;
                    snprintf(authMsg, sizeof(authMsg), "Kayitli hesabinizla giris yapin.");
                }
            }
            if (CheckCollisionPointRec(mouse, tabReg)) {
                anyInteractiveHovered = 1;
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    playSfx(&audio, audio.uiClick, 1.0f);
                    isRegisterTab = 1;
                    authMsgError = 0;
                    snprintf(authMsg, sizeof(authMsg), "Yeni oyuncu hesabi olusturun.");
                }
            }
            Vector2 tlSz = MeasureTextEx(uiFontBold, "Oturum Ac", 14, 0.8f);
            Vector2 trSz = MeasureTextEx(uiFontBold, "Kayit Ol", 14, 0.8f);
            drawTextBold("Oturum Ac", tabLogin.x + (tabLogin.width - tlSz.x) * 0.5f, tabLogin.y + 10.0f, 14,
                         isRegisterTab ? (Color){148, 163, 184, 255} : WHITE);
            drawTextBold("Kayit Ol", tabReg.x + (tabReg.width - trSz.x) * 0.5f, tabReg.y + 10.0f, 14,
                         isRegisterTab ? WHITE : (Color){148, 163, 184, 255});

            // Kullanici adi alani (ikonlu + placeholder)
            drawTextBold("KULLANICI ADI", rightX + inPad, groupY + 158.0f, 11, (Color){148, 163, 184, 255});
            if (CheckCollisionPointRec(mouse, boxUser)) anyInteractiveHovered = 1;
            if (activeField == 0) {
                DrawRectangleRoundedLinesEx((Rectangle){boxUser.x - 2, boxUser.y - 2, boxUser.width + 4, boxUser.height + 4},
                                            0.26f, 8, 2.5f, withAlpha(curAccent, 70));
            }
            DrawRectangleRounded(boxUser, 0.24f, 8, (Color){10, 15, 27, 245});
            DrawRectangleRoundedLinesEx(boxUser, 0.24f, 8, 1.4f, activeField == 0 ? curAccent : (Color){51, 65, 85, 210});
            drawUserIcon(boxUser.x + 22.0f, boxUser.y + 23.0f, 0.95f, activeField == 0 ? curAccent : (Color){100, 116, 139, 255});

            if (authUser[0] == '\0') {
                drawTextReg("Kullanici adini yaz...", boxUser.x + 44.0f, boxUser.y + 14.0f, 15, (Color){71, 85, 105, 255});
            } else {
                drawTextBold(authUser, boxUser.x + 44.0f, boxUser.y + 13.0f, 17, WHITE);
            }
            if (activeField == 0 && ((int)(now * 2.2f) % 2 == 0)) {
                Vector2 sz = MeasureTextEx(uiFontBold, authUser, 17, 0.8f);
                DrawRectangle((int)(boxUser.x + 46.0f + sz.x), (int)(boxUser.y + 11.0f), 2, 24, curAccent);
            }

            // Sifre alani (asma kilit ikonlu + goz butonu)
            drawTextBold("SIFRE", rightX + inPad, groupY + 240.0f, 11, (Color){148, 163, 184, 255});
            if (CheckCollisionPointRec(mouse, boxPass)) anyInteractiveHovered = 1;
            if (activeField == 1) {
                DrawRectangleRoundedLinesEx((Rectangle){boxPass.x - 2, boxPass.y - 2, boxPass.width + 4, boxPass.height + 4},
                                            0.26f, 8, 2.5f, withAlpha(curAccent, 70));
            }
            DrawRectangleRounded(boxPass, 0.24f, 8, (Color){10, 15, 27, 245});
            DrawRectangleRoundedLinesEx(boxPass, 0.24f, 8, 1.4f, activeField == 1 ? curAccent : (Color){51, 65, 85, 210});
            drawPadlockIcon(boxPass.x + 22.0f, boxPass.y + 23.0f, 0.90f, activeField == 1 ? curAccent : (Color){100, 116, 139, 255});

            char displayPass[32];
            if (showPassword) {
                strcpy(displayPass, authPass);
            } else {
                int pLen = (int)strlen(authPass);
                for (int i = 0; i < pLen; i++) displayPass[i] = '*';
                displayPass[pLen] = '\0';
            }
            if (authPass[0] == '\0') {
                drawTextReg("Sifreni gir...", boxPass.x + 44.0f, boxPass.y + 14.0f, 15, (Color){71, 85, 105, 255});
            } else {
                drawTextBold(displayPass, boxPass.x + 44.0f, boxPass.y + 13.0f, 17, WHITE);
            }
            if (activeField == 1 && ((int)(now * 2.2f) % 2 == 0)) {
                Vector2 sz = MeasureTextEx(uiFontBold, displayPass, 17, 0.8f);
                DrawRectangle((int)(boxPass.x + 46.0f + sz.x), (int)(boxPass.y + 11.0f), 2, 24, curAccent);
            }

            int eyeHov = CheckCollisionPointRec(mouse, btnEye);
            if (eyeHov) anyInteractiveHovered = 1;
            DrawRectangleRounded(btnEye, 0.24f, 8, eyeHov ? (Color){30, 41, 64, 245} : (Color){10, 15, 27, 245});
            DrawRectangleRoundedLinesEx(btnEye, 0.24f, 8, 1.3f, eyeHov ? curAccent : (Color){51, 65, 85, 210});
            drawEyeIcon(btnEye.x + btnEye.width * 0.5f, btnEye.y + btnEye.height * 0.5f, 1.0f, showPassword,
                        eyeHov ? WHITE : (Color){148, 163, 184, 255});
            if (eyeHov && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                playSfx(&audio, audio.uiClick, 1.0f);
                showPassword = !showPassword;
            }

            // Ana CTA Butonu
            int submitted = drawHeroCtaBtn(
                btnSubmit,
                isRegisterTab ? "Kayit Ol ve Maceraya Basla" : "Oyuna Giris Yap",
                16,
                isRegisterTab ? (Color){16, 185, 129, 255} : curAccent,
                now, mouse
            ) || IsKeyPressed(KEY_ENTER);

            if (submitted) {
                if (strlen(authUser) < 2 || strlen(authPass) < 2) {
                    playSfx(&audio, audio.locked, 1.0f);
                    authMsgError = 1;
                    snprintf(authMsg, sizeof(authMsg), "Kullanici adi ve sifre en az 2 karakter olmali!");
                } else if (isRegisterTab) {
                    int regRes = registerUser(usersCsv, authUser, authPass);
                    if (regRes == 1) {
                        playSfx(&audio, audio.keyPickup, 1.0f);
                        registeredUsersCount = countRegisteredUsers(usersCsv);
                        strcpy(loggedInUser, authUser);
                        loadUserProgress(LEVEL_SCORES_CSV, loggedInUser, completedLevels);
                        currentLevel = 0;
                        lastCompletedLevel = -1;
                        hasVictoryBanner = 0;
                        snprintf(levelSelectBanner, sizeof(levelSelectBanner), "Hos geldin %s! Kaydin tamamlandi, acik bir seviye sec.", loggedInUser);
                        currentScreen = SCREEN_LEVEL_SELECT;
                    } else if (regRes == -2) {
                        playSfx(&audio, audio.locked, 1.0f);
                        authMsgError = 1;
                        snprintf(authMsg, sizeof(authMsg), "Bu kullanici adi ayrilmis! Baska bir ad sec.");
                    } else if (regRes == -1) {
                        playSfx(&audio, audio.locked, 1.0f);
                        authMsgError = 1;
                        snprintf(authMsg, sizeof(authMsg), "Bu kullanici adi zaten alinmis!");
                    } else {
                        playSfx(&audio, audio.locked, 1.0f);
                        authMsgError = 1;
                        snprintf(authMsg, sizeof(authMsg), "Kayit dosyasi (data/kullanicilar.csv) acilamadi!");
                    }
                } else {
                    if (authenticateUser(usersCsv, authUser, authPass)) {
                        playSfx(&audio, audio.keyPickup, 1.0f);
                        strcpy(loggedInUser, authUser);
                        loadUserProgress(LEVEL_SCORES_CSV, loggedInUser, completedLevels);
                        currentLevel = 0;
                        lastCompletedLevel = -1;
                        hasVictoryBanner = 0;
                        snprintf(levelSelectBanner, sizeof(levelSelectBanner), "Hos geldin %s! Acik seviyelerden devam edebilirsin.", loggedInUser);
                        currentScreen = SCREEN_LEVEL_SELECT;
                    } else {
                        playSfx(&audio, audio.locked, 1.0f);
                        authMsgError = 1;
                        snprintf(authMsg, sizeof(authMsg), "Hatali kullanici adi veya sifre!");
                    }
                }
            }

            // "veya" ayraci
            float divY = groupY + 390.0f;
            float midX = rightX + rightW * 0.5f;
            DrawLineEx((Vector2){rightX + inPad, divY}, (Vector2){midX - 24.0f, divY}, 1.0f, (Color){51, 65, 85, 190});
            DrawLineEx((Vector2){midX + 24.0f, divY}, (Vector2){rightX + rightW - inPad, divY}, 1.0f, (Color){51, 65, 85, 190});
            drawTextReg("veya", midX - 13.0f, divY - 7.0f, 12, (Color){100, 116, 139, 255});

            if (drawGlassBtn(btnGuest, "Misafir Olarak Hemen Oyna", 14, curAccent, 0, mouse)) {
                playSfx(&audio, audio.uiClick, 1.0f);
                strcpy(loggedInUser, "Misafir");
                loadUserProgress(LEVEL_SCORES_CSV, loggedInUser, completedLevels);
                currentLevel = 0;
                lastCompletedLevel = -1;
                hasVictoryBanner = 0;
                snprintf(levelSelectBanner, sizeof(levelSelectBanner), "Misafir oturumu acildi. Sirayla seviyeleri tamamla.");
                currentScreen = SCREEN_LEVEL_SELECT;
            }

            // Durum / Hata bildirim bandi
            float msgY = groupY + 462.0f;
            Color msgCol = authMsgError ? (Color){248, 113, 113, 255} : curAccent;
            DrawRectangleRounded((Rectangle){rightX + inPad, msgY, inW, 44.0f}, 0.24f, 8,
                                 authMsgError ? (Color){68, 22, 30, 235} : (Color){11, 17, 30, 225});
            DrawRectangleRoundedLinesEx((Rectangle){rightX + inPad, msgY, inW, 44.0f}, 0.24f, 8, 1.0f, withAlpha(msgCol, 145));
            DrawRectangleRounded((Rectangle){rightX + inPad + 8.0f, msgY + 10.0f, 4.0f, 24.0f}, 0.5f, 4, msgCol);
            drawTextReg(authMsg, rightX + inPad + 20.0f, msgY + 15.0f, 12, WHITE);

            // Alt kisayol tus rozetleri
            float kcY = groupY + 522.0f;
            float kcX = rightX + inPad + 14.0f;
            drawKeycapBadge(kcX, kcY, "TAB", "Gecis", &kcX);
            drawKeycapBadge(kcX, kcY, "ENTER", "Giris", &kcX);
            drawKeycapBadge(kcX, kcY, "F11", "Tam Ekran", NULL);

            EndDrawing();
            SetMouseCursor(anyInteractiveHovered ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
            continue;
        }

        // ============================================================
        // EKRAN 2: SEVIYE SECIM HARITASI (SIRALI KILIT & TEMALI KARTLAR)
        // ============================================================
        if (currentScreen == SCREEN_LEVEL_SELECT) {
            float marginX = 34.0f;
            float containerW = (float)screenWidth - marginX * 2.0f;
            if (containerW > 1760.0f) containerW = 1760.0f;
            float containerX = ((float)screenWidth - containerW) * 0.5f;
            float topY = 22.0f;

            int completedCount = 0;
            for (int i = 0; i < 10; i++) {
                if (completedLevels[i]) completedCount++;
            }

            BeginDrawing();
            DrawRectangleGradientV(0, 0, screenWidth, screenHeight, (Color){15, 23, 42, 255}, (Color){10, 16, 28, 255});
            DrawCircleGradient((Vector2){screenWidth * 0.18f, screenHeight * 0.28f}, 420.0f, (Color){37, 99, 235, 30}, (Color){10, 16, 28, 0});
            DrawCircleGradient((Vector2){screenWidth * 0.82f, screenHeight * 0.72f}, 460.0f, (Color){16, 185, 129, 24}, (Color){10, 16, 28, 0});

            for (int gx = 0; gx < screenWidth; gx += 48) DrawLine(gx, 0, gx, screenHeight, (Color){30, 41, 59, 70});
            for (int gy = 0; gy < screenHeight; gy += 48) DrawLine(0, gy, screenWidth, gy, (Color){30, 41, 59, 70});
            updateAndDrawParticles(screenWidth, screenHeight, (Color){148, 163, 184, 255}, 0, dt, now);

            DrawRectangleRounded((Rectangle){containerX, topY, containerW, 78}, 0.12f, 10, (Color){20, 29, 46, 245});
            DrawRectangleRoundedLinesEx((Rectangle){containerX, topY, containerW, 78}, 0.12f, 10, 1.6f, (Color){71, 85, 105, 255});

            drawTextBold("SEVIYE SECIM HARITASI", containerX + 24, topY + 13, 24, WHITE);
            char progressInfo[128];
            snprintf(progressInfo, sizeof(progressInfo), "Oyuncu: %s  |  Ilerleme: %d / 10 Tamamlandi (Sirali)", loggedInUser, completedCount);
            drawTextReg(progressInfo, containerX + 24, topY + 46, 14, (Color){56, 189, 248, 255});

            float hdrRight = containerX + containerW;
            if (drawPlumpButton((Rectangle){hdrRight - 646, topY + 18, 122, 42},
                                "Karmasiklik", 13,
                                (Color){109, 40, 217, 255}, (Color){139, 92, 246, 255},
                                (Color){196, 181, 253, 255}, 0, mouse) || IsKeyPressed(KEY_F3)) {
                playSfx(&audio, audio.uiClick, 1.0f);
                complexityScroll = 0.0f;
                complexityMsg[0] = '\0';
                currentScreen = SCREEN_COMPLEXITY;
            }

            if (drawPlumpButton((Rectangle){hdrRight - 516, topY + 18, 118, 42},
                                "Skor Tablosu", 13,
                                (Color){217, 119, 6, 255}, (Color){245, 158, 11, 255},
                                (Color){253, 224, 71, 255}, 0, mouse)) {
                playSfx(&audio, audio.uiClick, 1.0f);
                scoreboardLevel = currentLevel;
                scoreboardReturnScreen = SCREEN_LEVEL_SELECT;
                currentScreen = SCREEN_SCOREBOARD;
            }

            if (drawPlumpButton((Rectangle){hdrRight - 390, topY + 18, 98, 42},
                                audio.muted ? "Sessiz" : "Ses Acik", 13,
                                audio.muted ? (Color){71, 85, 105, 255} : (Color){5, 150, 105, 255},
                                audio.muted ? (Color){100, 116, 139, 255} : (Color){16, 185, 129, 255},
                                (Color){148, 163, 184, 255}, 0, mouse)) {
                audio.muted = !audio.muted;
                playSfx(&audio, audio.uiClick, 1.0f);
            }

            if (drawPlumpButton((Rectangle){hdrRight - 284, topY + 18, 110, 42},
                                isBorderlessFull ? "Pencere" : "Tam Ekran", 13,
                                (Color){51, 65, 85, 255}, (Color){37, 99, 235, 255},
                                (Color){100, 116, 139, 255}, 0, mouse)) {
                playSfx(&audio, audio.uiClick, 1.0f);
                ToggleBorderlessWindowed();
            }

            if (drawPlumpButton((Rectangle){hdrRight - 166, topY + 18, 82, 42},
                                "Cikis", 13,
                                (Color){51, 65, 85, 255}, (Color){71, 85, 105, 255},
                                (Color){148, 163, 184, 255}, 0, mouse)) {
                playSfx(&audio, audio.uiClick, 1.0f);
                currentScreen = SCREEN_AUTH;
                isRegisterTab = 0;
                activeField = 0;
                showPassword = 0;
                authUser[0] = '\0';
                authPass[0] = '\0';
                memset(completedLevels, 0, sizeof(completedLevels));
                currentLevel = 0;
                lastCompletedLevel = -1;
                hasVictoryBanner = 0;
                authMsgError = 0;
                snprintf(authMsg, sizeof(authMsg), "Oturum kapatildi.");
            }

            if (drawPlumpButton((Rectangle){hdrRight - 76, topY + 18, 66, 42},
                                "Kapat", 13,
                                (Color){185, 28, 28, 255}, (Color){239, 68, 68, 255},
                                (Color){252, 165, 165, 255}, 0, mouse)) {
                shouldExitApp = 1;
            }

            float bannerY = topY + 90.0f;
            Color bannerBg = hasVictoryBanner ? (Color){6, 78, 59, 245} : (Color){20, 29, 46, 245};
            Color bannerBorder = hasVictoryBanner ? (Color){16, 185, 129, 255} : (Color){71, 85, 105, 255};
            DrawRectangleRounded((Rectangle){containerX, bannerY, containerW, 54}, 0.14f, 10, bannerBg);
            DrawRectangleRoundedLinesEx((Rectangle){containerX, bannerY, containerW, 54}, 0.14f, 10, 1.6f, bannerBorder);
            drawTextBold(levelSelectBanner, containerX + 24, bannerY + 17, 16, WHITE);

            if (hasVictoryBanner && lastCompletedLevel >= 0 && lastCompletedLevel < 9) {
                char nextLbl[48];
                snprintf(nextLbl, sizeof(nextLbl), "Sonraki: Seviye %d ->", lastCompletedLevel + 2);
                if (drawPlumpButton((Rectangle){containerX + containerW - 225, bannerY + 8, 205, 38},
                                    nextLbl, 14,
                                    (Color){5, 150, 105, 255}, (Color){16, 185, 129, 255},
                                    WHITE, 0, mouse)) {
                    playSfx(&audio, audio.uiClick, 1.0f);
                    currentLevel = lastCompletedLevel + 1;
                    loadSpecificLevel(&maze, &levelKeys, currentLevel);
                    memset(&lastBfs, 0, sizeof(PathResult));
                    memset(&lastAstar, 0, sizeof(PathResult));
                    resetPlayerToStart(&maze, &levelKeys, &playerRow, &playerCol, &facingRow, &facingCol,
                                       undoStack, undoKeyMask, &undoTop, &redoTop,
                                       &manualSteps, &won, &manualTimerStarted, &manualStartTime);
                    moveHoldTimer = 0.0f;
                    snprintf(statusMsg, sizeof(statusMsg), "%s (%dx%d | %s) | Anahtar: %d",
                             LEVELS[currentLevel].name, maze.rows, maze.cols, LEVEL_THEMES[currentLevel].name, levelKeys.count);
                    currentScreen = SCREEN_GAME;
                }
            }

            float gridTopY = bannerY + 68.0f;
            float gap = 18.0f;
            float cardW = (containerW - gap * 4.0f) / 5.0f;
            float availH = (float)screenHeight - gridTopY - 22.0f;
            float cardH = (availH - gap) * 0.5f;
            if (cardH > 350.0f) cardH = 350.0f;
            if (cardH < 200.0f) cardH = 200.0f;

            for (int i = 0; i < 10; i++) {
                int rIdx = i / 5;
                int cIdx = i % 5;
                float cx = containerX + cIdx * (cardW + gap);
                float cy = gridTopY + rIdx * (cardH + gap);
                Rectangle lvlRect = {cx, cy, cardW, cardH};

                int hovered = CheckCollisionPointRec(mouse, lvlRect);
                if (hovered) anyInteractiveHovered = 1;
                int isDone = completedLevels[i];
                int unlocked = isLevelUnlocked(i, completedLevels);
                const LevelTheme* th = &LEVEL_THEMES[i];
                Color accent = unlocked ? (isDone ? (Color){16, 185, 129, 255} : th->accent) : (Color){71, 85, 105, 255};

                Color cardBg = unlocked ? (hovered ? lightenColor(th->bgTop, 16) : th->bgTop) : (Color){16, 21, 31, 235};
                DrawRectangleRounded((Rectangle){cx + 2, cy + 7, cardW, cardH}, 0.07f, 10, (Color){4, 7, 14, 200});
                DrawRectangleRounded(lvlRect, 0.07f, 10, cardBg);
                DrawRectangleRoundedLinesEx(lvlRect, 0.07f, 10, hovered ? 2.4f : 1.5f, (hovered && unlocked) ? WHITE : accent);

                DrawRectangleRounded((Rectangle){cx + 14, cy + 12, cardW - 28, 7}, 0.5f, 6, accent);

                char numTitle[24];
                snprintf(numTitle, sizeof(numTitle), "SEVIYE %02d", i + 1);
                drawTextBold(numTitle, cx + 16, cy + 28, 20, unlocked ? WHITE : (Color){148, 163, 184, 255});

                const char* badgeTxt = isDone ? "TAMAM" : (unlocked ? "ACIK" : "KILITLI");
                Color badgeBg = isDone ? (Color){6, 95, 70, 255} : (unlocked ? (Color){30, 58, 138, 235} : (Color){51, 28, 36, 255});
                Color badgeFg = isDone ? (Color){110, 231, 183, 255} : (unlocked ? (Color){191, 219, 254, 255} : (Color){252, 165, 165, 255});
                float badgeW = unlocked ? 58.0f : 64.0f;
                DrawRectangleRounded((Rectangle){cx + cardW - badgeW - 14, cy + 29, badgeW, 22}, 0.35f, 6, badgeBg);
                drawTextBold(badgeTxt, cx + cardW - badgeW - 5, cy + 34, 11, badgeFg);

                char themeSub[64];
                snprintf(themeSub, sizeof(themeSub), "%s  •  %s", th->name, LEVELS[i].difficultyLabel);
                drawTextBold(themeSub, cx + 16, cy + 56, 15, accent);

                DrawRectangleRounded((Rectangle){cx + 16, cy + 81, 20, 7}, 0.4f, 4, unlocked ? th->floorA : (Color){30, 41, 59, 255});
                DrawRectangleRounded((Rectangle){cx + 40, cy + 81, 20, 7}, 0.4f, 4, unlocked ? th->wallTop : (Color){51, 65, 85, 255});
                DrawRectangleRounded((Rectangle){cx + 64, cy + 81, 20, 7}, 0.4f, 4, unlocked ? th->accent : (Color){71, 85, 105, 255});

                float infoBoxY = cy + 96.0f;
                float infoBoxH = cardH - 146.0f;
                if (infoBoxH < 52.0f) infoBoxH = 52.0f;
                DrawRectangleRounded((Rectangle){cx + 14, infoBoxY, cardW - 28, infoBoxH}, 0.12f, 8, (Color){10, 15, 26, 225});
                DrawRectangleRoundedLinesEx((Rectangle){cx + 14, infoBoxY, cardW - 28, infoBoxH}, 0.12f, 8, 1.0f, (Color){44, 58, 82, 255});

                int dispR = clampOddToMaxSize(LEVELS[i].rows);
                int dispC = clampOddToMaxSize(LEVELS[i].cols);
                char dimText[40];
                snprintf(dimText, sizeof(dimText), "Boyut: %d x %d", dispR, dispC);
                drawTextBold(dimText, cx + 22, infoBoxY + 9, 13, unlocked ? (Color){226, 232, 240, 255} : (Color){100, 116, 139, 255});

                if (!unlocked) {
                    char reqTxt[48];
                    snprintf(reqTxt, sizeof(reqTxt), "Once Seviye %d bitmeli", i);
                    drawPadlockIcon(cx + cardW - 34, infoBoxY + infoBoxH * 0.48f, 1.15f, (Color){148, 163, 184, 210});
                    drawTextReg(reqTxt, cx + 22, infoBoxY + 30, 12, (Color){248, 113, 113, 220});
                } else {
                    if (LEVELS[i].keyCount > 0) {
                        char keyInfo[48];
                        snprintf(keyInfo, sizeof(keyInfo), "Anahtar: %d Adet", LEVELS[i].keyCount);
                        drawTextBold(keyInfo, cx + 22, infoBoxY + 30, 13, (Color){250, 204, 21, 255});
                    } else {
                        drawTextReg("Anahtar: Yok (Acik)", cx + 22, infoBoxY + 30, 12, (Color){148, 163, 184, 255});
                    }

                    if (infoBoxH >= 78.0f) {
                        drawTextReg(LEVELS[i].weighted ? "Camur + Alternatif Yol" : "Standart Labirent",
                                    cx + 22, infoBoxY + 51, 12, (Color){148, 163, 184, 255});
                    }

                    if (infoBoxH >= 100.0f) {
                        if (leaderboards[i].count > 0) {
                            char bestTxt[56];
                            snprintf(bestTxt, sizeof(bestTxt), "Rekor: %.2f sn", leaderboards[i].entries[0].seconds);
                            drawTextBold(bestTxt, cx + 22, infoBoxY + 72, 13, (Color){52, 211, 153, 255});
                        } else {
                            drawTextReg("Rekor: Yok", cx + 22, infoBoxY + 72, 12, (Color){100, 116, 139, 255});
                        }
                    }
                }

                Rectangle playPill = {cx + 14, cy + cardH - 42, cardW - 28, 30};
                Color pillFill = unlocked ? (hovered ? accent : darkenColor(accent, 0.56f)) : (Color){39, 46, 62, 255};
                DrawRectangleRounded(playPill, 0.26f, 8, pillFill);
                DrawRectangleRoundedLinesEx(playPill, 0.26f, 8, 1.2f, (unlocked && hovered) ? WHITE : accent);
                const char* btnTxt = !unlocked ? "Kilitli" : (isDone ? "Tekrar Oyna" : "Seviyeyi Baslat");
                Vector2 bSz = MeasureTextEx(uiFontBold, btnTxt, 13, 0.8f);
                drawTextBold(btnTxt, playPill.x + (playPill.width - bSz.x) * 0.5f, playPill.y + 8, 13,
                             unlocked ? WHITE : (Color){148, 163, 184, 255});

                if (hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    if (!unlocked) {
                        playSfx(&audio, audio.locked, 1.0f);
                        hasVictoryBanner = 0;
                        snprintf(levelSelectBanner, sizeof(levelSelectBanner),
                                 "Seviye %d kilitli! Acmak icin once Seviye %d bolumunu tamamla.", i + 1, i);
                    } else {
                        playSfx(&audio, audio.uiClick, 1.0f);
                        currentLevel = i;
                        loadSpecificLevel(&maze, &levelKeys, currentLevel);
                        memset(&lastBfs, 0, sizeof(PathResult));
                        memset(&lastAstar, 0, sizeof(PathResult));
                        resetPlayerToStart(&maze, &levelKeys, &playerRow, &playerCol, &facingRow, &facingCol,
                                           undoStack, undoKeyMask, &undoTop, &redoTop,
                                           &manualSteps, &won, &manualTimerStarted, &manualStartTime);
                        moveHoldTimer = 0.0f;
                        snprintf(statusMsg, sizeof(statusMsg), "%s (%dx%d | %s) | Anahtar: %d",
                                 LEVELS[currentLevel].name, maze.rows, maze.cols, LEVEL_THEMES[currentLevel].name, levelKeys.count);
                        currentScreen = SCREEN_GAME;
                    }
                }
            }

            EndDrawing();
            SetMouseCursor(anyInteractiveHovered ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
            continue;
        }

        // ============================================================
        // EKRAN 5: ZAMAN / UZAY KARMASIKLIGI ANALIZ TABLOSU
        // ============================================================
        if (currentScreen == SCREEN_COMPLEXITY) {
            float marginX = 34.0f;
            float containerW = (float)screenWidth - marginX * 2.0f;
            if (containerW > 1680.0f) containerW = 1680.0f;
            float containerX = ((float)screenWidth - containerW) * 0.5f;
            float topY = 22.0f;

            BeginDrawing();
            DrawRectangleGradientV(0, 0, screenWidth, screenHeight, (Color){15, 23, 42, 255}, (Color){10, 16, 28, 255});
            DrawCircleGradient((Vector2){screenWidth * 0.20f, screenHeight * 0.25f}, 420.0f, (Color){139, 92, 246, 28}, (Color){10, 16, 28, 0});
            for (int gx = 0; gx < screenWidth; gx += 48) DrawLine(gx, 0, gx, screenHeight, (Color){30, 41, 59, 60});
            for (int gy = 0; gy < screenHeight; gy += 48) DrawLine(0, gy, screenWidth, gy, (Color){30, 41, 59, 60});

            DrawRectangleRounded((Rectangle){containerX, topY, containerW, 78}, 0.12f, 10, (Color){20, 29, 46, 245});
            DrawRectangleRoundedLinesEx((Rectangle){containerX, topY, containerW, 78}, 0.12f, 10, 1.6f, (Color){71, 85, 105, 255});
            drawTextBold("ZAMAN / UZAY KARMASIKLIGI ANALIZI", containerX + 24, topY + 13, 24, (Color){196, 181, 253, 255});
            drawTextReg(complexityMsg[0] ? complexityMsg : "Her ana operasyon icin en iyi / ortalama / en kotu durum ve uzay karmasikligi (fare tekeri ile kaydir).",
                        containerX + 24, topY + 46, 14, complexityMsg[0] ? (Color){110, 231, 183, 255} : (Color){148, 163, 184, 255});

            float hdrRight = containerX + containerW;
            if (drawPlumpButton((Rectangle){hdrRight - 382, topY + 18, 160, 42}, "CSV'ye Aktar", 13,
                                (Color){5, 150, 105, 255}, (Color){16, 185, 129, 255},
                                (Color){110, 231, 183, 255}, 0, mouse)) {
                playSfx(&audio, audio.uiClick, 1.0f);
                if (exportComplexityTableToCSV("data/karmasiklik_analizi.csv")) {
                    snprintf(complexityMsg, sizeof(complexityMsg), "Tablo 'data/karmasiklik_analizi.csv' dosyasina kaydedildi.");
                } else {
                    snprintf(complexityMsg, sizeof(complexityMsg), "HATA: data/karmasiklik_analizi.csv yazilamadi!");
                }
            }
            if (drawPlumpButton((Rectangle){hdrRight - 212, topY + 18, 110, 42}, "Geri Don", 13,
                                (Color){37, 99, 235, 255}, (Color){59, 130, 246, 255},
                                (Color){147, 197, 253, 255}, 0, mouse) || IsKeyPressed(KEY_BACKSPACE)) {
                playSfx(&audio, audio.uiClick, 1.0f);
                currentScreen = SCREEN_LEVEL_SELECT;
            }
            if (drawPlumpButton((Rectangle){hdrRight - 94, topY + 18, 78, 42}, "Kapat", 13,
                                (Color){185, 28, 28, 255}, (Color){239, 68, 68, 255},
                                (Color){252, 165, 165, 255}, 0, mouse)) {
                shouldExitApp = 1;
            }

            // Tablo alani
            float tableY = topY + 94.0f;
            float footerH = 44.0f;
            float tableH = (float)screenHeight - tableY - footerH - 22.0f;
            int rowCount = getComplexityRowCount();
            float headH = 34.0f;
            float rowH = (tableH - headH) / (float)(rowCount > 0 ? rowCount : 1);
            if (rowH > 32.0f) rowH = 32.0f;
            if (rowH < 24.0f) rowH = 24.0f;
            float bodyH = tableH - headH;
            float totalH = rowH * (float)rowCount;
            float maxScroll = totalH > bodyH ? totalH - bodyH : 0.0f;
            complexityScroll -= GetMouseWheelMove() * 36.0f;
            if (complexityScroll < 0.0f) complexityScroll = 0.0f;
            if (complexityScroll > maxScroll) complexityScroll = maxScroll;

            DrawRectangleRounded((Rectangle){containerX, tableY, containerW, tableH}, 0.02f, 8, (Color){18, 25, 40, 240});
            DrawRectangleRoundedLinesEx((Rectangle){containerX, tableY, containerW, tableH}, 0.02f, 8, 1.4f, (Color){71, 85, 105, 255});

            const float frac[6] = {0.19f, 0.25f, 0.10f, 0.14f, 0.17f, 0.15f};
            float colX[6];
            float accX = containerX + 18.0f;
            float innerW = containerW - 36.0f;
            for (int c = 0; c < 6; c++) {
                colX[c] = accX;
                accX += innerW * frac[c];
            }
            const char* heads[6] = {"Yapi / Algoritma", "Operasyon", "En Iyi", "Ortalama", "En Kotu", "Uzay"};
            DrawRectangle((int)containerX + 2, (int)tableY + 2, (int)containerW - 4, (int)headH - 2, (Color){30, 41, 59, 255});
            for (int c = 0; c < 6; c++) {
                drawTextBold(heads[c], colX[c], tableY + 9.0f, 14, (Color){196, 181, 253, 255});
            }

            BeginScissorMode((int)containerX + 2, (int)(tableY + headH), (int)containerW - 4, (int)bodyH);
            int groupIdx = 0;
            const char* prevStructure = "";
            for (int i = 0; i < rowCount; i++) {
                const ComplexityRow* row = getComplexityRow(i);
                if (!row) continue;
                if (strcmp(row->structure, prevStructure) != 0) {
                    groupIdx++;
                    prevStructure = row->structure;
                }
                float ry2 = tableY + headH + i * rowH - complexityScroll;
                if (ry2 + rowH < tableY + headH || ry2 > tableY + tableH) continue;

                Color stripe = (groupIdx % 2) ? (Color){24, 33, 52, 255} : (Color){18, 25, 40, 255};
                Rectangle rr = {containerX + 2, ry2, containerW - 4, rowH};
                if (CheckCollisionPointRec(mouse, rr)) stripe = (Color){39, 52, 80, 255};
                DrawRectangleRec(rr, stripe);

                float ty = ry2 + (rowH - 14.0f) * 0.5f;
                drawTextBold(row->structure, colX[0], ty, 13, WHITE);
                drawTextReg(row->operation, colX[1], ty, 13, (Color){203, 213, 225, 255});
                drawTextReg(row->best, colX[2], ty, 13, (Color){52, 211, 153, 255});
                drawTextReg(row->average, colX[3], ty, 13, (Color){250, 204, 21, 255});
                drawTextReg(row->worst, colX[4], ty, 13, (Color){248, 113, 113, 255});
                drawTextReg(row->space, colX[5], ty, 13, (Color){147, 197, 253, 255});
            }
            EndScissorMode();

            drawTextReg("n: eleman sayisi | L: anahtar uzunlugu | A: alfabe (128) | V: dugum | E: kenar | d: yol uzunlugu | k: anahtar sayisi | a(n): ters Ackermann",
                        containerX + 6, tableY + tableH + 10.0f, 12, (Color){148, 163, 184, 255});

            EndDrawing();
            SetMouseCursor(anyInteractiveHovered ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
            continue;
        }

        // ============================================================
        // EKRAN 4: HER LABIRENT ICIN AYRI SKOR TABLOSU
        // ============================================================
        if (currentScreen == SCREEN_SCOREBOARD) {
            float marginX = 34.0f;
            float containerW = (float)screenWidth - marginX * 2.0f;
            if (containerW > 1680.0f) containerW = 1680.0f;
            float containerX = ((float)screenWidth - containerW) * 0.5f;
            float topY = 22.0f;

            const LevelTheme* selTh = &LEVEL_THEMES[scoreboardLevel];
            int selUnlocked = isLevelUnlocked(scoreboardLevel, completedLevels);

            BeginDrawing();
            DrawRectangleGradientV(0, 0, screenWidth, screenHeight, selTh->bgTop, selTh->bgBottom);
            DrawCircleGradient((Vector2){screenWidth * 0.25f, screenHeight * 0.20f}, 380.0f, (Color){selTh->accent.r, selTh->accent.g, selTh->accent.b, 32}, selTh->bgBottom);
            for (int gx = 0; gx < screenWidth; gx += 48) DrawLine(gx, 0, gx, screenHeight, (Color){30, 41, 59, 60});
            for (int gy = 0; gy < screenHeight; gy += 48) DrawLine(0, gy, screenWidth, gy, (Color){30, 41, 59, 60});
            updateAndDrawParticles(screenWidth, screenHeight, selTh->particleColor, selTh->particleMode, dt, now);

            DrawRectangleRounded((Rectangle){containerX, topY, containerW, 78}, 0.12f, 10, (Color){20, 29, 46, 245});
            DrawRectangleRoundedLinesEx((Rectangle){containerX, topY, containerW, 78}, 0.12f, 10, 1.6f, (Color){71, 85, 105, 255});
            drawTextBold("SKOR TABLOSU (HER LABIRENT AYRI)", containerX + 24, topY + 13, 24, (Color){251, 191, 36, 255});
            drawTextReg("Sureler saniye bazli kaydedilir (data/seviye_skorlari.csv).", containerX + 24, topY + 46, 14, (Color){148, 163, 184, 255});

            float hdrRight = containerX + containerW;
            if (drawPlumpButton((Rectangle){hdrRight - 362, topY + 18, 142, 42},
                                selUnlocked ? "Seviyeyi Oyna" : "Seviye Kilitli", 13,
                                selUnlocked ? (Color){5, 150, 105, 255} : (Color){64, 72, 88, 255},
                                selUnlocked ? (Color){16, 185, 129, 255} : (Color){78, 86, 104, 255},
                                selUnlocked ? (Color){110, 231, 183, 255} : (Color){148, 163, 184, 255}, 0, mouse)) {
                if (!selUnlocked) {
                    playSfx(&audio, audio.locked, 1.0f);
                } else {
                    playSfx(&audio, audio.uiClick, 1.0f);
                    currentLevel = scoreboardLevel;
                    loadSpecificLevel(&maze, &levelKeys, currentLevel);
                    memset(&lastBfs, 0, sizeof(PathResult));
                    memset(&lastAstar, 0, sizeof(PathResult));
                    resetPlayerToStart(&maze, &levelKeys, &playerRow, &playerCol, &facingRow, &facingCol,
                                       undoStack, undoKeyMask, &undoTop, &redoTop,
                                       &manualSteps, &won, &manualTimerStarted, &manualStartTime);
                    moveHoldTimer = 0.0f;
                    snprintf(statusMsg, sizeof(statusMsg), "%s (%dx%d | %s) yuklendi.",
                             LEVELS[currentLevel].name, maze.rows, maze.cols, LEVEL_THEMES[currentLevel].name);
                    currentScreen = SCREEN_GAME;
                }
            }

            if (drawPlumpButton((Rectangle){hdrRight - 212, topY + 18, 110, 42},
                                "Geri Don", 13,
                                (Color){37, 99, 235, 255}, (Color){59, 130, 246, 255},
                                (Color){147, 197, 253, 255}, 0, mouse)) {
                playSfx(&audio, audio.uiClick, 1.0f);
                if (scoreboardReturnScreen == SCREEN_GAME && manualTimerStarted) {
                    manualStartTime += (GetTime() - pauseStartedAt);
                }
                currentScreen = scoreboardReturnScreen;
            }

            if (drawPlumpButton((Rectangle){hdrRight - 94, topY + 18, 78, 42},
                                "Kapat", 13,
                                (Color){185, 28, 28, 255}, (Color){239, 68, 68, 255},
                                (Color){252, 165, 165, 255}, 0, mouse)) {
                shouldExitApp = 1;
            }

            float contentY = topY + 94.0f;
            float contentH = (float)screenHeight - contentY - 22.0f;
            float leftW = containerW * 0.34f;
            if (leftW < 290.0f) leftW = 290.0f;
            if (leftW > 430.0f) leftW = 430.0f;
            float rightX = containerX + leftW + 20.0f;
            float rightW = containerW - leftW - 20.0f;

            float listGap = 6.0f;
            float itemH = (contentH - listGap * 9.0f) / 10.0f;
            if (itemH < 40.0f) itemH = 40.0f;

            for (int i = 0; i < 10; i++) {
                float iy = contentY + i * (itemH + listGap);
                Rectangle rowRect = {containerX, iy, leftW, itemH};
                int hovered = CheckCollisionPointRec(mouse, rowRect);
                if (hovered) anyInteractiveHovered = 1;
                int selected = (scoreboardLevel == i);
                int unlocked = isLevelUnlocked(i, completedLevels);
                const LevelTheme* ith = &LEVEL_THEMES[i];

                DrawRectangleRounded(rowRect, 0.22f, 8,
                                     selected ? (Color){30, 41, 66, 255} : (hovered ? (Color){24, 34, 54, 255} : (Color){18, 26, 41, 245}));
                DrawRectangleRoundedLinesEx(rowRect, 0.22f, 8, selected ? 2.0f : 1.1f, selected ? ith->accent : (hovered ? WHITE : (Color){51, 65, 85, 255}));
                DrawRectangleRounded((Rectangle){containerX + 6, iy + 8, 5, itemH - 16}, 0.5f, 4, unlocked ? ith->accent : (Color){71, 85, 105, 255});

                int dispR = clampOddToMaxSize(LEVELS[i].rows);
                int dispC = clampOddToMaxSize(LEVELS[i].cols);
                char lTitle[56];
                snprintf(lTitle, sizeof(lTitle), "Sev %d (%dx%d) - %s", i + 1, dispR, dispC, ith->name);
                drawTextBold(lTitle, containerX + 18, iy + itemH * 0.5f - 16, 13, unlocked ? WHITE : (Color){148, 163, 184, 255});

                char lSub[52];
                if (!unlocked) {
                    snprintf(lSub, sizeof(lSub), "Kilitli (Once Sev %d)", i);
                } else if (LEVELS[i].keyCount > 0) {
                    snprintf(lSub, sizeof(lSub), "%s | %d Anahtar", LEVELS[i].difficultyLabel, LEVELS[i].keyCount);
                } else {
                    snprintf(lSub, sizeof(lSub), "%s | %d kayit", LEVELS[i].difficultyLabel, leaderboards[i].count);
                }
                drawTextReg(lSub, containerX + 18, iy + itemH * 0.5f + 2, 12,
                            !unlocked ? (Color){248, 113, 113, 210} : (LEVELS[i].keyCount > 0 ? (Color){250, 204, 21, 235} : (Color){148, 163, 184, 255}));

                char timeBadge[32];
                Color timeCol = (Color){100, 116, 139, 255};
                if (leaderboards[i].count > 0) {
                    snprintf(timeBadge, sizeof(timeBadge), "%.2f sn", leaderboards[i].entries[0].seconds);
                    timeCol = (Color){52, 211, 153, 255};
                } else {
                    snprintf(timeBadge, sizeof(timeBadge), "--");
                }
                Vector2 tbSz = MeasureTextEx(uiFontBold, timeBadge, 14, 0.8f);
                drawTextBold(timeBadge, containerX + leftW - tbSz.x - 14, iy + (itemH - tbSz.y) * 0.5f, 14, timeCol);

                if (hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    playSfx(&audio, audio.uiClick, 1.0f);
                    scoreboardLevel = i;
                }
            }

            LevelLeaderboard* lb = &leaderboards[scoreboardLevel];
            int selR = clampOddToMaxSize(LEVELS[scoreboardLevel].rows);
            int selC = clampOddToMaxSize(LEVELS[scoreboardLevel].cols);

            DrawRectangleRounded((Rectangle){rightX, contentY, rightW, 88}, 0.12f, 10, (Color){20, 29, 46, 245});
            DrawRectangleRoundedLinesEx((Rectangle){rightX, contentY, rightW, 88}, 0.12f, 10, 1.5f, selTh->accent);

            char selHeading[96];
            snprintf(selHeading, sizeof(selHeading), "SEVIYE %02d  -  %s (%dx%d)",
                     scoreboardLevel + 1, selTh->name, selR, selC);
            drawTextBold(selHeading, rightX + 22, contentY + 14, 22, WHITE);

            char selStats[140];
            if (lb->count > 0) {
                snprintf(selStats, sizeof(selStats), "En Iyi Sure: %.2f sn   |   En Az Adim: %d   |   Kayit: %d   |   Anahtar: %d",
                         lb->entries[0].seconds, bestStepsPerLevel[scoreboardLevel], lb->count, LEVELS[scoreboardLevel].keyCount);
            } else {
                snprintf(selStats, sizeof(selStats), "Bu labirent henuz tamamlanmadi.   |   Anahtar: %d", LEVELS[scoreboardLevel].keyCount);
            }
            drawTextReg(selStats, rightX + 22, contentY + 50, 14, selTh->accent);

            float tableY = contentY + 100.0f;
            float tableH = contentH - 100.0f;
            DrawRectangleRounded((Rectangle){rightX, tableY, rightW, tableH}, 0.04f, 10, (Color){16, 23, 38, 245});
            DrawRectangleRoundedLinesEx((Rectangle){rightX, tableY, rightW, tableH}, 0.04f, 10, 1.4f, (Color){51, 65, 85, 255});

            DrawRectangleRounded((Rectangle){rightX + 8, tableY + 8, rightW - 16, 36}, 0.2f, 8, (Color){26, 36, 56, 255});
            float colRank   = rightX + 24;
            float colPlayer = rightX + 90;
            float colTime   = rightX + rightW * 0.44f;
            float colSteps  = rightX + rightW * 0.64f;
            float colDate   = rightX + rightW * 0.78f;

            drawTextBold("SIRA", colRank, tableY + 17, 13, (Color){148, 163, 184, 255});
            drawTextBold("OYUNCU", colPlayer, tableY + 17, 13, (Color){148, 163, 184, 255});
            drawTextBold("SURE (SN)", colTime, tableY + 17, 13, (Color){251, 191, 36, 255});
            drawTextBold("ADIM", colSteps, tableY + 17, 13, (Color){148, 163, 184, 255});
            drawTextBold("TARIH", colDate, tableY + 17, 13, (Color){148, 163, 184, 255});

            if (lb->count == 0) {
                const char* emptyMsg = "Bu labirent icin henuz skor kaydi bulunmuyor.";
                const char* emptySub = selUnlocked
                    ? "Sag ustteki 'Seviyeyi Oyna' butonuyla ilk rekoru sen kir!"
                    : "Bu seviye kilitli; once bir onceki bolumu tamamla.";
                Vector2 eSz = MeasureTextEx(uiFontBold, emptyMsg, 17, 0.8f);
                Vector2 sSz = MeasureTextEx(uiFontRegular, emptySub, 14, 0.7f);
                drawTextBold(emptyMsg, rightX + (rightW - eSz.x) * 0.5f, tableY + tableH * 0.45f, 17, (Color){148, 163, 184, 255});
                drawTextReg(emptySub, rightX + (rightW - sSz.x) * 0.5f, tableY + tableH * 0.45f + 30, 14, (Color){100, 116, 139, 255});
            } else {
                float rowH = 38.0f;
                int maxVisible = (int)((tableH - 58.0f) / rowH);
                if (maxVisible > lb->count) maxVisible = lb->count;

                for (int r = 0; r < maxVisible; r++) {
                    float ry = tableY + 50.0f + r * rowH;
                    Color rowBg = (r % 2 == 0) ? (Color){21, 30, 48, 220} : (Color){17, 25, 40, 220};
                    if (r == 0) rowBg = (Color){34, 48, 60, 235};
                    DrawRectangleRounded((Rectangle){rightX + 10, ry, rightW - 20, rowH - 4}, 0.16f, 6, rowBg);

                    Color rankColor = (Color){203, 213, 225, 255};
                    if (r == 0) rankColor = (Color){251, 191, 36, 255};
                    else if (r == 1) rankColor = (Color){226, 232, 240, 255};
                    else if (r == 2) rankColor = (Color){217, 119, 6, 255};

                    char rankTxt[16];
                    snprintf(rankTxt, sizeof(rankTxt), "#%d", r + 1);
                    drawTextBold(rankTxt, colRank, ry + 9, 15, rankColor);

                    const LevelScoreEntry* e = &lb->entries[r];
                    drawTextBold(e->player, colPlayer, ry + 9, 15, WHITE);

                    char secTxt[32];
                    snprintf(secTxt, sizeof(secTxt), "%.2f sn", e->seconds);
                    drawTextBold(secTxt, colTime, ry + 9, 15, (Color){52, 211, 153, 255});

                    char stpTxt[24];
                    snprintf(stpTxt, sizeof(stpTxt), "%d", e->steps);
                    drawTextReg(stpTxt, colSteps, ry + 9, 15, (Color){203, 213, 225, 255});

                    drawTextReg(e->date, colDate, ry + 10, 13, (Color){148, 163, 184, 255});
                }
            }

            EndDrawing();
            SetMouseCursor(anyInteractiveHovered ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
            continue;
        }

        // ============================================================
        // EKRAN 3: TEMALI 2D LABIRENT OYUN & ALGORITMA EKRANI
        // ============================================================
        const LevelTheme* activeTheme = &LEVEL_THEMES[currentLevel];

        const float outerPad = 16.0f;
        const float rightPanelW = 420.0f;
        float rightPanelX = (float)screenWidth - rightPanelW - outerPad;
        float rightPanelY = outerPad;
        float rightPanelH = (float)screenHeight - outerPad * 2.0f;

        float mapAreaX = outerPad;
        float mapAreaY = outerPad;
        float mapAreaW = rightPanelX - outerPad * 2.0f;
        float mapAreaH = (float)screenHeight - outerPad * 2.0f;

        int cellW = (int)mapAreaW / (maze.cols > 0 ? maze.cols : 1);
        int cellH = (int)mapAreaH / (maze.rows > 0 ? maze.rows : 1);
        int cellSize = (cellW < cellH) ? cellW : cellH;
        if (cellSize < 4) cellSize = 4;

        int gridPixelW = cellSize * maze.cols;
        int gridPixelH = cellSize * maze.rows;
        int offsetX = (int)mapAreaX + ((int)mapAreaW - gridPixelW) / 2;
        int offsetY = (int)mapAreaY + ((int)mapAreaH - gridPixelH) / 2;

        // ---- ADMIN YETKISI ----
        int isAdmin = isAdminUser(loggedInUser);
        if (isAdmin && !adminWasLoggedIn) adminEditMode = 1; // admin girince duzenleme acik baslar
        if (!isAdmin) adminEditMode = 0;
        adminWasLoggedIn = isAdmin;
        if (isAdmin && IsKeyPressed(KEY_F2)) {
            adminEditMode = !adminEditMode;
            playSfx(&audio, audio.uiClick, 1.0f);
            snprintf(statusMsg, sizeof(statusMsg), adminEditMode ? "Admin duzenleme modu ACIK." : "Admin duzenleme modu KAPALI.");
        }

        // Harita uzerinde fare ile duvar & zemin maliyeti duzenleme (SADECE ADMIN)
        if (mouse.x >= offsetX && mouse.x < offsetX + gridPixelW &&
            mouse.y >= offsetY && mouse.y < offsetY + gridPixelH) {
            int clickedCol = (int)((mouse.x - offsetX) / cellSize);
            int clickedRow = (int)((mouse.y - offsetY) / cellSize);
            int onKey = (findKeyAtCell(&levelKeys, clickedRow, clickedCol) != -1);

            if ((IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) &&
                !(isAdmin && adminEditMode)) {
                playSfx(&audio, audio.locked, 0.6f);
                if (isAdmin) {
                    snprintf(statusMsg, sizeof(statusMsg), "Duzenleme modu kapali. Acmak icin ADMIN dugmesine veya F2'ye bas.");
                } else {
                    snprintf(statusMsg, sizeof(statusMsg), "Haritayi sadece admin duzenleyebilir!");
                }
            } else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (!(clickedRow == playerRow && clickedCol == playerCol) && !onKey) {
                    if (maze.grid[clickedRow][clickedCol] == 1) {
                        if (removeDynamicObstacle(&maze, clickedRow, clickedCol) == 1) {
                            playSfx(&audio, audio.uiClick, 1.1f);
                            snprintf(statusMsg, sizeof(statusMsg), "(%d,%d) noktasindaki duvar kaldirildi.", clickedRow, clickedCol);
                        }
                    } else if (maze.grid[clickedRow][clickedCol] == 0 || maze.grid[clickedRow][clickedCol] == 4) {
                        if (addDynamicObstacle(&maze, clickedRow, clickedCol) == 1) {
                            playSfx(&audio, audio.uiClick, 0.85f);
                            snprintf(statusMsg, sizeof(statusMsg), "(%d,%d) noktasina engel eklendi.", clickedRow, clickedCol);
                        }
                    }
                }
            } else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
                if (!onKey && maze.grid[clickedRow][clickedCol] != 1 &&
                    maze.grid[clickedRow][clickedCol] != 2 &&
                    maze.grid[clickedRow][clickedCol] != 3) {
                    int nextCost = maze.costs[clickedRow][clickedCol] + 2;
                    if (nextCost > 9) nextCost = 1;
                    if (setCellTerrainCost(&maze, clickedRow, clickedCol, nextCost) == 1) {
                        clearSolutionPath(&maze);
                        playSfx(&audio, audio.uiClick, 0.95f);
                        snprintf(statusMsg, sizeof(statusMsg), "(%d,%d) zemin maliyeti %d yapildi.", clickedRow, clickedCol, nextCost);
                    }
                }
            }
        }

        // Klavye Kontrolleri
        int dRow = 0, dCol = 0;
        int pressedUp    = IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP);
        int pressedDown  = IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN);
        int pressedLeft  = IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT);
        int pressedRight = IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT);

        int downUp    = IsKeyDown(KEY_W) || IsKeyDown(KEY_UP);
        int downDown  = IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN);
        int downLeft  = IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT);
        int downRight = IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT);

        if (pressedUp || pressedDown || pressedLeft || pressedRight) {
            if (pressedUp) dRow = -1;
            else if (pressedDown) dRow = 1;
            else if (pressedLeft) dCol = -1;
            else if (pressedRight) dCol = 1;
            moveHoldTimer = 0.20f;
        } else if (downUp || downDown || downLeft || downRight) {
            moveHoldTimer -= dt;
            if (moveHoldTimer <= 0.0f) {
                if (downUp) dRow = -1;
                else if (downDown) dRow = 1;
                else if (downLeft) dCol = -1;
                else if (downRight) dCol = 1;
                moveHoldTimer = 0.08f;
            }
        } else {
            moveHoldTimer = 0.0f;
        }

        if ((dRow != 0 || dCol != 0) && !won) {
            facingRow = dRow;
            facingCol = dCol;
            int nr = playerRow + dRow;
            int nc = playerCol + dCol;
            if (nr >= 0 && nr < maze.rows && nc >= 0 && nc < maze.cols && maze.grid[nr][nc] != 1) {
                if (nr == maze.endRow && nc == maze.endCol && !allKeysCollected(&levelKeys)) {
                    if (GetTime() - lastLockedSfxTime > 0.35) {
                        playSfx(&audio, audio.locked, 1.0f);
                        lastLockedSfxTime = GetTime();
                    }
                    snprintf(statusMsg, sizeof(statusMsg),
                             "Cikis kilitli! Once tum anahtarlari bulun (%d/%d).",
                             levelKeys.collectedCount, levelKeys.count);
                } else {
                    if (!manualTimerStarted) {
                        manualTimerStarted = 1;
                        manualStartTime = GetTime();
                    }
                    playerRow = nr;
                    playerCol = nc;
                    manualSteps++;

                    int hitKey = findKeyAtCell(&levelKeys, playerRow, playerCol);
                    int gotKeyNow = 0;
                    if (hitKey != -1 && !levelKeys.collected[hitKey]) {
                        levelKeys.collected[hitKey] = 1;
                        levelKeys.collectedCount++;
                        gotKeyNow = 1;
                        playSfx(&audio, audio.keyPickup, 1.0f);
                        if (allKeysCollected(&levelKeys)) {
                            snprintf(statusMsg, sizeof(statusMsg),
                                     "Tum anahtarlar alindi (%d/%d)! Cikis kapisi ACILDI!",
                                     levelKeys.collectedCount, levelKeys.count);
                        } else {
                            snprintf(statusMsg, sizeof(statusMsg),
                                     "Anahtar alindi (%d/%d)! Kalan anahtari bulun.",
                                     levelKeys.collectedCount, levelKeys.count);
                        }
                    }

                    if (undoTop < MAX_SIZE * MAX_SIZE) {
                        undoStack[undoTop] = (Point){playerRow, playerCol};
                        undoKeyMask[undoTop] = getKeyMask(&levelKeys);
                        undoTop++;
                    }
                    redoTop = 0;

                    if (playerRow == maze.endRow && playerCol == maze.endCol && allKeysCollected(&levelKeys)) {
                        won = 1;
                        playSfx(&audio, audio.win, 1.0f);
                        double elapsedSec = manualTimerStarted ? (GetTime() - manualStartTime) : 0.0;
                        double elapsedMs = elapsedSec * 1000.0;

                        saveScoreToCSV(scoreCsv, loggedInUser, LEVELS[currentLevel].name, manualSteps, elapsedMs);
                        exportScoreToJSON(scoreJson, loggedInUser, LEVELS[currentLevel].name, manualSteps, elapsedMs);
                        recordLevelCompletionScore(LEVEL_SCORES_CSV, currentLevel, loggedInUser, elapsedSec, manualSteps);

                        completedLevels[currentLevel] = 1;
                        if (bestStepsPerLevel[currentLevel] == 0 || manualSteps < bestStepsPerLevel[currentLevel]) {
                            bestStepsPerLevel[currentLevel] = manualSteps;
                        }
                        lastCompletedLevel = currentLevel;
                        hasVictoryBanner = 1;
                        if (currentLevel < 9) {
                            snprintf(levelSelectBanner, sizeof(levelSelectBanner),
                                     "TEBRIKLER! %s %.2f sn (%d adim) bitti! Seviye %d ACILDI!",
                                     LEVELS[currentLevel].name, elapsedSec, manualSteps, currentLevel + 2);
                        } else {
                            snprintf(levelSelectBanner, sizeof(levelSelectBanner),
                                     "EFSANE! Tum 10 seviye tamamlandi! (%s: %.2f sn, %d adim)",
                                     LEVELS[currentLevel].name, elapsedSec, manualSteps);
                        }
                        currentScreen = SCREEN_LEVEL_SELECT;
                    } else if (!gotKeyNow) {
                        playStepSfx(&audio);
                    }
                }
            }
        }

        if (IsKeyPressed(KEY_Z) && undoTop > 1 && !won) {
            undoTop--;
            if (redoTop < MAX_SIZE * MAX_SIZE) {
                redoStack[redoTop] = undoStack[undoTop];
                redoKeyMask[redoTop] = undoKeyMask[undoTop];
                redoTop++;
            }
            playerRow = undoStack[undoTop - 1].row;
            playerCol = undoStack[undoTop - 1].col;
            applyKeyMask(&levelKeys, undoKeyMask[undoTop - 1]);
            manualSteps++;
            playSfx(&audio, audio.uiClick, 0.8f);
            snprintf(statusMsg, sizeof(statusMsg), "Hamle geri alindi -> (%d,%d)", playerRow, playerCol);
        }

        if (IsKeyPressed(KEY_Y) && redoTop > 0 && !won) {
            redoTop--;
            Point next = redoStack[redoTop];
            int nextMask = redoKeyMask[redoTop];
            undoStack[undoTop] = next;
            undoKeyMask[undoTop] = nextMask;
            undoTop++;
            playerRow = next.row;
            playerCol = next.col;
            applyKeyMask(&levelKeys, nextMask);
            manualSteps++;
            playSfx(&audio, audio.uiClick, 1.1f);
            snprintf(statusMsg, sizeof(statusMsg), "Hamle yinelendi -> (%d,%d)", playerRow, playerCol);
        }

        double liveElapsedSec = manualTimerStarted ? (GetTime() - manualStartTime) : 0.0;

        // ==================== CIZIM ASAMASI ====================
        BeginDrawing();
        DrawRectangleGradientV(0, 0, screenWidth, screenHeight, activeTheme->bgTop, activeTheme->bgBottom);
        updateAndDrawParticles(screenWidth, screenHeight, activeTheme->particleColor, activeTheme->particleMode, dt, now);

        DrawRectangleRounded((Rectangle){mapAreaX - 4, mapAreaY - 4, mapAreaW + 8, mapAreaH + 8}, 0.02f, 10, activeTheme->bgBottom);
        DrawRectangleRoundedLinesEx((Rectangle){mapAreaX - 4, mapAreaY - 4, mapAreaW + 8, mapAreaH + 8}, 0.02f, 10, 1.8f, activeTheme->accent);

        drawRealisticMazeAndPlayer(&maze, &levelKeys, activeTheme, offsetX, offsetY, cellSize, playerRow, playerCol, facingRow, facingCol);

        // ==================== SAG KONTROL PANELI ====================
        DrawRectangleRounded((Rectangle){rightPanelX, rightPanelY, rightPanelW, rightPanelH}, 0.03f, 10, (Color){18, 25, 40, 246});
        DrawRectangleRoundedLinesEx((Rectangle){rightPanelX, rightPanelY, rightPanelW, rightPanelH}, 0.03f, 10, 1.6f, activeTheme->accent);

        float rx = rightPanelX + 16.0f;
        float ry = rightPanelY + 12.0f;

        if (isAdmin) {
            // ADMIN PANELI: duzenleme modunu ac/kapat (F2 ile de degisir)
            if (drawPlumpButton((Rectangle){rx, ry, 96, 34}, adminEditMode ? "ADMIN: ACIK" : "ADMIN: KAPALI", 11,
                                adminEditMode ? (Color){5, 150, 105, 255} : (Color){120, 53, 15, 255},
                                adminEditMode ? (Color){16, 185, 129, 255} : (Color){180, 83, 9, 255},
                                (Color){253, 224, 71, 255}, adminEditMode, mouse)) {
                adminEditMode = !adminEditMode;
                playSfx(&audio, audio.uiClick, 1.0f);
                snprintf(statusMsg, sizeof(statusMsg), adminEditMode ? "Admin duzenleme modu ACIK." : "Admin duzenleme modu KAPALI.");
            }
        } else {
            DrawRectangleRounded((Rectangle){rx, ry, 96, 34}, 0.25f, 8, (Color){13, 19, 31, 255});
            DrawRectangleRoundedLinesEx((Rectangle){rx, ry, 96, 34}, 0.25f, 8, 1.0f, (Color){51, 65, 85, 255});
            char userBadge[24];
            snprintf(userBadge, sizeof(userBadge), "%.8s", loggedInUser);
            drawTextBold(userBadge, rx + 10, ry + 9, 13, activeTheme->accent);
        }

        if (drawPlumpButton((Rectangle){rx + 102, ry, 80, 34}, "Seviyeler", 12,
                            (Color){37, 99, 235, 255}, (Color){59, 130, 246, 255},
                            (Color){147, 197, 253, 255}, 0, mouse)) {
            playSfx(&audio, audio.uiClick, 1.0f);
            hasVictoryBanner = 0;
            snprintf(levelSelectBanner, sizeof(levelSelectBanner), "Seviyeler sirali acilir. Acik bir seviye karti sec.");
            currentScreen = SCREEN_LEVEL_SELECT;
        }

        if (drawPlumpButton((Rectangle){rx + 188, ry, 64, 34}, "Skorlar", 12,
                            (Color){217, 119, 6, 255}, (Color){245, 158, 11, 255},
                            (Color){253, 224, 71, 255}, 0, mouse)) {
            playSfx(&audio, audio.uiClick, 1.0f);
            scoreboardLevel = currentLevel;
            scoreboardReturnScreen = SCREEN_GAME;
            pauseStartedAt = GetTime();
            currentScreen = SCREEN_SCOREBOARD;
        }

        if (drawPlumpButton((Rectangle){rx + 258, ry, 66, 34}, audio.muted ? "Sessiz" : "Ses On", 12,
                            audio.muted ? (Color){71, 85, 105, 255} : (Color){5, 150, 105, 255},
                            audio.muted ? (Color){100, 116, 139, 255} : (Color){16, 185, 129, 255},
                            (Color){148, 163, 184, 255}, 0, mouse)) {
            audio.muted = !audio.muted;
            playSfx(&audio, audio.uiClick, 1.0f);
        }

        if (drawPlumpButton((Rectangle){rx + 330, ry, 58, 34}, "Cikis", 12,
                            (Color){185, 28, 28, 255}, (Color){239, 68, 68, 255},
                            (Color){252, 165, 165, 255}, 0, mouse)) {
            playSfx(&audio, audio.uiClick, 1.0f);
            currentScreen = SCREEN_AUTH;
            isRegisterTab = 0;
            activeField = 0;
            showPassword = 0;
            authUser[0] = '\0';
            authPass[0] = '\0';
            memset(completedLevels, 0, sizeof(completedLevels));
            currentLevel = 0;
            lastCompletedLevel = -1;
            hasVictoryBanner = 0;
            authMsgError = 0;
            snprintf(authMsg, sizeof(authMsg), "Oturum kapatildi.");
        }

        char secLbl[64];
        snprintf(secLbl, sizeof(secLbl), "SEVIYE & TEMA (%s)", activeTheme->name);
        drawTextBold(secLbl, rx, ry + 43, 12, activeTheme->accent);

        if (drawPlumpButton((Rectangle){rx, ry + 62, 42, 34}, "<", 19,
                            (Color){51, 65, 85, 255}, (Color){71, 85, 105, 255},
                            (Color){148, 163, 184, 255}, 0, mouse)) {
            int target = (currentLevel + 9) % 10;
            if (!isLevelUnlocked(target, completedLevels)) {
                playSfx(&audio, audio.locked, 1.0f);
                snprintf(statusMsg, sizeof(statusMsg), "Seviye %d kilitli! Once Seviye %d tamamlanmali.", target + 1, target);
            } else {
                playSfx(&audio, audio.uiClick, 1.0f);
                currentLevel = target;
                loadSpecificLevel(&maze, &levelKeys, currentLevel);
                memset(&lastBfs, 0, sizeof(PathResult));
                memset(&lastAstar, 0, sizeof(PathResult));
                resetPlayerToStart(&maze, &levelKeys, &playerRow, &playerCol, &facingRow, &facingCol,
                                   undoStack, undoKeyMask, &undoTop, &redoTop,
                                   &manualSteps, &won, &manualTimerStarted, &manualStartTime);
                snprintf(statusMsg, sizeof(statusMsg), "%s (%dx%d | %s) | Anahtar: %d",
                         LEVELS[currentLevel].name, maze.rows, maze.cols, LEVEL_THEMES[currentLevel].name, levelKeys.count);
            }
        }

        DrawRectangleRounded((Rectangle){rx + 50, ry + 62, 288, 34}, 0.22f, 8, (Color){13, 19, 31, 255});
        DrawRectangleRoundedLinesEx((Rectangle){rx + 50, ry + 62, 288, 34}, 0.22f, 8, 1.3f, activeTheme->accent);
        char levelTitle[72];
        snprintf(levelTitle, sizeof(levelTitle), "%s | %dx%d | %s",
                 LEVELS[currentLevel].name, maze.rows, maze.cols, activeTheme->name);
        Vector2 lvlTxtSize = MeasureTextEx(uiFontBold, levelTitle, 14, 0.8f);
        drawTextBold(levelTitle, rx + 50 + (288 - lvlTxtSize.x) * 0.5f, ry + 71, 14, WHITE);

        if (drawPlumpButton((Rectangle){rx + 346, ry + 62, 42, 34}, ">", 19,
                            (Color){51, 65, 85, 255}, (Color){71, 85, 105, 255},
                            (Color){148, 163, 184, 255}, 0, mouse)) {
            int target = (currentLevel + 1) % 10;
            if (!isLevelUnlocked(target, completedLevels)) {
                playSfx(&audio, audio.locked, 1.0f);
                snprintf(statusMsg, sizeof(statusMsg), "Seviye %d kilitli! Once Seviye %d tamamlanmali.", target + 1, target);
            } else {
                playSfx(&audio, audio.uiClick, 1.0f);
                currentLevel = target;
                loadSpecificLevel(&maze, &levelKeys, currentLevel);
                memset(&lastBfs, 0, sizeof(PathResult));
                memset(&lastAstar, 0, sizeof(PathResult));
                resetPlayerToStart(&maze, &levelKeys, &playerRow, &playerCol, &facingRow, &facingCol,
                                   undoStack, undoKeyMask, &undoTop, &redoTop,
                                   &manualSteps, &won, &manualTimerStarted, &manualStartTime);
                snprintf(statusMsg, sizeof(statusMsg), "%s (%dx%d | %s) | Anahtar: %d",
                         LEVELS[currentLevel].name, maze.rows, maze.cols, LEVEL_THEMES[currentLevel].name, levelKeys.count);
            }
        }

        for (int i = 0; i < 10; i++) {
            int rowIdx = i / 5;
            int colIdx = i % 5;
            Rectangle pill = {rx + colIdx * 78.5f, ry + 103.0f + rowIdx * 34.0f, 73.5f, 29.0f};
            int unlocked = isLevelUnlocked(i, completedLevels);
            char pillLabel[16];
            if (unlocked) snprintf(pillLabel, sizeof(pillLabel), "Sev %d", i + 1);
            else snprintf(pillLabel, sizeof(pillLabel), "K:%d", i + 1);

            Color baseCol = unlocked ? (completedLevels[i] ? (Color){15, 118, 110, 255} : (Color){51, 65, 85, 255}) : (Color){32, 36, 48, 255};
            Color hovCol  = unlocked ? LEVEL_THEMES[i].accent : (Color){52, 38, 46, 255};
            Color brdCol  = unlocked ? (Color){100, 116, 139, 255} : (Color){71, 85, 105, 180};

            if (drawPlumpButton(pill, pillLabel, 12, baseCol, hovCol, brdCol, currentLevel == i, mouse)) {
                if (!unlocked) {
                    playSfx(&audio, audio.locked, 1.0f);
                    snprintf(statusMsg, sizeof(statusMsg), "Seviye %d kilitli! Once Seviye %d tamamlanmali.", i + 1, i);
                } else {
                    playSfx(&audio, audio.uiClick, 1.0f);
                    currentLevel = i;
                    loadSpecificLevel(&maze, &levelKeys, currentLevel);
                    memset(&lastBfs, 0, sizeof(PathResult));
                    memset(&lastAstar, 0, sizeof(PathResult));
                    resetPlayerToStart(&maze, &levelKeys, &playerRow, &playerCol, &facingRow, &facingCol,
                                       undoStack, undoKeyMask, &undoTop, &redoTop,
                                       &manualSteps, &won, &manualTimerStarted, &manualStartTime);
                    snprintf(statusMsg, sizeof(statusMsg), "%s (%dx%d | %s) | Anahtar: %d",
                             LEVELS[currentLevel].name, maze.rows, maze.cols, LEVEL_THEMES[currentLevel].name, levelKeys.count);
                }
            }
        }

        if (drawPlumpButton((Rectangle){rx, ry + 178, 189, 34}, "CSV Yukle", 14,
                            (Color){51, 65, 85, 255}, (Color){71, 85, 105, 255},
                            (Color){148, 163, 184, 255}, 0, mouse)) {
            playSfx(&audio, audio.uiClick, 1.0f);
            // Once CSV Kaydet ile kaydedilen harita aranir, yoksa varsayilan ornek harita yuklenir
            const char* loadedFrom = NULL;
            if (loadMazeFromCSV(savedCsv, &maze)) {
                loadedFrom = savedCsv;
                loadMapExtras(MAP_EXTRAS_CSV, &maze, &levelKeys);
            } else if (loadMazeFromCSV(defaultCsv, &maze)) {
                loadedFrom = defaultCsv;
                initLevelKeys(&levelKeys);
            }

            if (loadedFrom) {
                memset(&lastBfs, 0, sizeof(PathResult));
                memset(&lastAstar, 0, sizeof(PathResult));
                resetPlayerToStart(&maze, &levelKeys, &playerRow, &playerCol, &facingRow, &facingCol,
                                   undoStack, undoKeyMask, &undoTop, &redoTop,
                                   &manualSteps, &won, &manualTimerStarted, &manualStartTime);
                snprintf(statusMsg, sizeof(statusMsg), "'%s' yuklendi (%dx%d) | Anahtar: %d%s",
                         loadedFrom, maze.rows, maze.cols, levelKeys.count,
                         (loadedFrom == defaultCsv) ? " | Kayitli harita yok, ornek harita acildi" : "");
            } else {
                snprintf(statusMsg, sizeof(statusMsg), "HATA: '%s' ve '%s' bulunamadi!", savedCsv, defaultCsv);
            }
        }

        if (drawPlumpButton((Rectangle){rx + 199, ry + 178, 189, 34}, "CSV Kaydet", 14,
                            (Color){51, 65, 85, 255}, (Color){71, 85, 105, 255},
                            (Color){148, 163, 184, 255}, 0, mouse)) {
            playSfx(&audio, audio.uiClick, 1.0f);
            clearSolutionPath(&maze);
            if (saveMazeToCSV(savedCsv, &maze)) {
                saveMapExtras(MAP_EXTRAS_CSV, &maze, &levelKeys);
                snprintf(statusMsg, sizeof(statusMsg), "Harita '%s' konumuna kaydedildi (%dx%d).", savedCsv, maze.rows, maze.cols);
            } else {
                snprintf(statusMsg, sizeof(statusMsg), "HATA: '%s' yazilamadi! 'data' klasoru var mi?", savedCsv);
            }
        }

        if (drawPlumpButton((Rectangle){rx, ry + 218, 189, 34}, "Rastgele Uret", 14,
                            (Color){29, 78, 216, 255}, (Color){59, 130, 246, 255},
                            (Color){147, 197, 253, 255}, 0, mouse)) {
            playSfx(&audio, audio.uiClick, 1.0f);
            buildLevelMaze(&maze, &levelKeys, currentLevel, 1);
            memset(&lastBfs, 0, sizeof(PathResult));
            memset(&lastAstar, 0, sizeof(PathResult));
            resetPlayerToStart(&maze, &levelKeys, &playerRow, &playerCol, &facingRow, &facingCol,
                               undoStack, undoKeyMask, &undoTop, &redoTop,
                               &manualSteps, &won, &manualTimerStarted, &manualStartTime);
            snprintf(statusMsg, sizeof(statusMsg), "Yeni harita (%s): S:(%d,%d) E:(%d,%d)",
                     activeTheme->name, maze.startRow, maze.startCol, maze.endRow, maze.endCol);
        }

        if (drawPlumpButton((Rectangle){rx + 199, ry + 218, 189, 34}, "Sifirla & Basa Don", 14,
                            (Color){185, 28, 28, 255}, (Color){239, 68, 68, 255},
                            (Color){252, 165, 165, 255}, 0, mouse)) {
            playSfx(&audio, audio.uiClick, 0.9f);
            clearSolutionPath(&maze);
            resetPlayerToStart(&maze, &levelKeys, &playerRow, &playerCol, &facingRow, &facingCol,
                               undoStack, undoKeyMask, &undoTop, &redoTop,
                               &manualSteps, &won, &manualTimerStarted, &manualStartTime);
            snprintf(statusMsg, sizeof(statusMsg), "Rota ve anahtarlar sifirlandi.");
        }

        if (drawPlumpButton((Rectangle){rx, ry + 258, 189, 38}, "BFS ile Coz", 15,
                            (Color){5, 150, 105, 255}, (Color){16, 185, 129, 255},
                            (Color){110, 231, 183, 255}, 0, mouse)) {
            playSfx(&audio, audio.uiClick, 1.0f);
            clearSolutionPath(&maze);
            lastBfs = solveMazeWithKeys(&maze, &levelKeys, 0);
            if (lastBfs.found) {
                applyPathToMaze(&maze, &lastBfs);
                saveScoreToCSV(scoreCsv, loggedInUser, "BFS-2D", lastBfs.steps, lastBfs.elapsedMs);
                exportScoreToJSON(scoreJson, loggedInUser, "BFS-2D", lastBfs.steps, lastBfs.elapsedMs);
                snprintf(statusMsg, sizeof(statusMsg), "BFS: %d adim, maliyet %d (%.2f ms)", lastBfs.steps, lastBfs.totalCost, lastBfs.elapsedMs);
            } else {
                snprintf(statusMsg, sizeof(statusMsg), "BFS hedefe ulasan yol bulamadi!");
            }
        }

        if (drawPlumpButton((Rectangle){rx + 199, ry + 258, 189, 38}, "A* ile Coz", 15,
                            (Color){217, 119, 6, 255}, (Color){245, 158, 11, 255},
                            (Color){253, 224, 71, 255}, 0, mouse)) {
            playSfx(&audio, audio.uiClick, 1.0f);
            clearSolutionPath(&maze);
            lastAstar = solveMazeWithKeys(&maze, &levelKeys, 1);
            if (lastAstar.found) {
                applyPathToMaze(&maze, &lastAstar);
                saveScoreToCSV(scoreCsv, loggedInUser, "A*-2D", lastAstar.steps, lastAstar.elapsedMs);
                exportScoreToJSON(scoreJson, loggedInUser, "A*-2D", lastAstar.steps, lastAstar.elapsedMs);
                snprintf(statusMsg, sizeof(statusMsg), "A*: %d adim, maliyet %d (%.2f ms)", lastAstar.steps, lastAstar.totalCost, lastAstar.elapsedMs);
            } else {
                snprintf(statusMsg, sizeof(statusMsg), "A* hedefe ulasan yol bulamadi!");
            }
        }

        // Dinamik Alt Bilgi Kartlari
        float cardsTopY = ry + 304.0f;
        float panelBottomY = rightPanelY + rightPanelH - 12.0f;
        float remH = panelBottomY - cardsTopY;
        float boxGap = 8.0f;

        float algoBoxH = remH * 0.28f;
        if (algoBoxH > 102.0f) algoBoxH = 102.0f;
        if (algoBoxH < 84.0f) algoBoxH = 84.0f;

        float stackBoxH = remH * 0.42f;
        if (stackBoxH > 142.0f) stackBoxH = 142.0f;
        if (stackBoxH < 114.0f) stackBoxH = 114.0f;

        float algoBoxY = cardsTopY;
        DrawRectangleRounded((Rectangle){rx, algoBoxY, 388, algoBoxH}, 0.12f, 8, (Color){13, 19, 31, 255});
        DrawRectangleRoundedLinesEx((Rectangle){rx, algoBoxY, 388, algoBoxH}, 0.12f, 8, 1.1f, (Color){51, 65, 85, 255});
        drawTextBold("ALGORITMA KARSILASTIRMASI (S -> E)", rx + 14, algoBoxY + 8, 12, (Color){56, 189, 248, 255});

        char bfsLine[96];
        if (lastBfs.found) {
            snprintf(bfsLine, sizeof(bfsLine), "BFS -> %d adim | Maliyet: %d | %.2f ms", lastBfs.steps, lastBfs.totalCost, lastBfs.elapsedMs);
        } else {
            snprintf(bfsLine, sizeof(bfsLine), "BFS -> Henuz calistirilmadi");
        }
        drawTextReg(bfsLine, rx + 14, algoBoxY + 26, 13, (Color){52, 211, 153, 255});

        char astarLine[96];
        if (lastAstar.found) {
            snprintf(astarLine, sizeof(astarLine), "A*  -> %d adim | Maliyet: %d | %.2f ms", lastAstar.steps, lastAstar.totalCost, lastAstar.elapsedMs);
        } else {
            snprintf(astarLine, sizeof(astarLine), "A*  -> Henuz calistirilmadi");
        }
        drawTextReg(astarLine, rx + 14, algoBoxY + 46, 13, (Color){251, 191, 36, 255});
        drawTextReg("BFS en kisa adimi, A* en dusuk maliyeti secer.", rx + 14, algoBoxY + algoBoxH - 20, 12, (Color){148, 163, 184, 255});

        float stackBoxY = algoBoxY + algoBoxH + boxGap;
        DrawRectangleRounded((Rectangle){rx, stackBoxY, 388, stackBoxH}, 0.12f, 8, (Color){13, 19, 31, 255});
        DrawRectangleRoundedLinesEx((Rectangle){rx, stackBoxY, 388, stackBoxH}, 0.12f, 8, 1.1f, (Color){51, 65, 85, 255});
        drawTextBold("OYUN DURUMU, SURE & ANAHTAR", rx + 14, stackBoxY + 8, 12, (Color){245, 158, 11, 255});

        char timerAndKeyLine[96];
        if (levelKeys.count > 0) {
            snprintf(timerAndKeyLine, sizeof(timerAndKeyLine), "Sure: %.2f sn   |   Anahtar: %d / %d (%s)",
                     liveElapsedSec, levelKeys.collectedCount, levelKeys.count,
                     allKeysCollected(&levelKeys) ? "ACIK" : "KILITLI");
        } else {
            snprintf(timerAndKeyLine, sizeof(timerAndKeyLine), "Sure: %.2f sn   |   Anahtar: Yok (Acik)", liveElapsedSec);
        }
        drawTextBold(timerAndKeyLine, rx + 14, stackBoxY + 26, 13,
                     (levelKeys.count > 0 && !allKeysCollected(&levelKeys)) ? (Color){250, 204, 21, 255} : (Color){52, 211, 153, 255});

        char stackStat[112];
        snprintf(stackStat, sizeof(stackStat), "Konum:(%d,%d) | S:(%d,%d) E:(%d,%d) | Adim:%d",
                 playerRow, playerCol, maze.startRow, maze.startCol, maze.endRow, maze.endCol, manualSteps);
        drawTextReg(stackStat, rx + 14, stackBoxY + 47, 13, WHITE);
        drawTextReg("WASD / Yon Tuslari : Basili Tut & Hareket Et", rx + 14, stackBoxY + 67, 12, (Color){203, 213, 225, 255});
        drawTextReg("Z / Y Tuslari      : Geri Al (Undo) / Yinele (Redo)", rx + 14, stackBoxY + 85, 12, (Color){203, 213, 225, 255});
        if (isAdmin) {
            drawTextReg("Sol / Sag Tik (ADMIN): Duvar Ekle-Sil / Maliyet  [F2]", rx + 14, stackBoxY + 103, 12,
                        adminEditMode ? (Color){110, 231, 183, 255} : (Color){203, 213, 225, 255});
        } else {
            drawTextReg("Harita duzenleme   : Sadece admin yapabilir", rx + 14, stackBoxY + 103, 12, (Color){203, 213, 225, 255});
        }

        float statusBoxY = stackBoxY + stackBoxH + boxGap;
        float statusBoxH = panelBottomY - statusBoxY;
        if (statusBoxH < 48.0f) statusBoxH = 48.0f;
        DrawRectangleRounded((Rectangle){rx, statusBoxY, 388, statusBoxH}, 0.14f, 8, (Color){13, 19, 31, 255});
        DrawRectangleRoundedLinesEx((Rectangle){rx, statusBoxY, 388, statusBoxH}, 0.14f, 8, 1.1f, (Color){51, 65, 85, 255});
        drawTextBold("DURUM:", rx + 14, statusBoxY + 8, 12, (Color){148, 163, 184, 255});
        drawTextReg(statusMsg, rx + 14, statusBoxY + 26, 13, WHITE);

        EndDrawing();
        SetMouseCursor(anyInteractiveHovered ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
    }

    unloadGameAudio(&audio);
    if (uiFontBold.texture.id != uiFontRegular.texture.id &&
        uiFontBold.texture.id != GetFontDefault().texture.id) {
        UnloadFont(uiFontBold);
    }
    if (uiFontRegular.texture.id != GetFontDefault().texture.id) {
        UnloadFont(uiFontRegular);
    }
    CloseWindow();
}