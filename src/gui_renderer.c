#include "raylib.h"
#include "../include/gui_renderer.h"
#include "../include/io_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef enum {
    SCREEN_AUTH = 0,
    SCREEN_GAME = 1
} AppScreen;

typedef struct {
    const char* name;
    const char* difficultyLabel;
    int rows;
    int cols;
    int weighted;
    int mudPercent;
    int maxMudCost;
    unsigned int seed;
} LevelConfig;

static const LevelConfig LEVELS[10] = {
    {"Seviye 1",  "Cok Kolay",  7,  7, 0,  0, 1, 101},
    {"Seviye 2",  "Kolay",      9,  9, 0,  0, 1, 202},
    {"Seviye 3",  "Kolay+",    11, 11, 1, 15, 3, 303},
    {"Seviye 4",  "Orta",      13, 13, 1, 20, 4, 404},
    {"Seviye 5",  "Orta+",     15, 15, 1, 25, 5, 505},
    {"Seviye 6",  "Zor",       17, 17, 1, 30, 6, 606},
    {"Seviye 7",  "Zor+",      19, 19, 1, 35, 7, 707},
    {"Seviye 8",  "Cok Zor",   23, 23, 1, 40, 8, 808},
    {"Seviye 9",  "Uzman",     27, 27, 1, 45, 9, 909},
    {"Seviye 10", "Usta",      31, 31, 1, 50, 9, 1010}
};

static Font uiFont;
static int anyInteractiveHovered = 0;

static void initCustomFont(void) {
    int codepoints[256];
    int count = 0;
    for (int i = 32; i <= 126; i++) {
        codepoints[count++] = i;
    }
    int trChars[] = {0x00C7, 0x00E7, 0x011E, 0x011F, 0x0130, 0x0131, 0x00D6, 0x00F6, 0x015E, 0x015F, 0x00DC, 0x00FC};
    for (int i = 0; i < 12; i++) {
        codepoints[count++] = trChars[i];
    }

    const char* fontPaths[] = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/tahoma.ttf"
    };

    uiFont = GetFontDefault();
    for (int i = 0; i < 3; i++) {
        if (FileExists(fontPaths[i])) {
            Font loaded = LoadFontEx(fontPaths[i], 32, codepoints, count);
            if (loaded.texture.id != 0) {
                uiFont = loaded;
                SetTextureFilter(uiFont.texture, TEXTURE_FILTER_BILINEAR);
                break;
            }
        }
    }
}

static void drawTextUI(const char* text, float x, float y, float fontSize, Color color) {
    DrawTextEx(uiFont, text, (Vector2){x, y}, fontSize, 0.8f, color);
}

static int drawModernButton(Rectangle rect, const char* label, float fontSize,
                            Color baseColor, Color hoverColor, Color borderColor,
                            int isSelected, Vector2 mouse) {
    int hovered = CheckCollisionPointRec(mouse, rect);
    if (hovered) anyInteractiveHovered = 1;

    int pressed = hovered && IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    float yOffset = pressed ? 2.0f : 0.0f;

    // Alt golge
    if (!pressed) {
        DrawRectangleRounded((Rectangle){rect.x, rect.y + 3.0f, rect.width, rect.height}, 0.24f, 10, (Color){8, 12, 20, 140});
    }

    Rectangle drawRect = {rect.x, rect.y + yOffset, rect.width, rect.height};
    Color fill = isSelected ? hoverColor : (hovered ? hoverColor : baseColor);

    DrawRectangleRounded(drawRect, 0.24f, 10, fill);
    DrawRectangleRoundedLinesEx(drawRect, 0.24f, 10, isSelected ? 2.0f : 1.2f,
                                (hovered || isSelected) ? WHITE : borderColor);

    Vector2 textSize = MeasureTextEx(uiFont, label, fontSize, 0.8f);
    float tx = drawRect.x + (drawRect.width - textSize.x) * 0.5f;
    float ty = drawRect.y + (drawRect.height - textSize.y) * 0.5f;
    drawTextUI(label, tx, ty, fontSize, WHITE);

    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static void resetPlayerToStart(const Maze* maze, int* pRow, int* pCol,
                               Point* undoStack, int* undoTop, int* redoTop,
                               int* manualSteps, int* won, clock_t* startClock) {
    *pRow = maze->startRow;
    *pCol = maze->startCol;
    *undoTop = 0;
    *redoTop = 0;
    *manualSteps = 0;
    *won = 0;
    *startClock = clock();
    undoStack[(*undoTop)++] = (Point){*pRow, *pCol};
}

static void loadSpecificLevel(Maze* maze, int levelIdx) {
    if (levelIdx < 0) levelIdx = 0;
    if (levelIdx > 9) levelIdx = 9;

    LevelConfig cfg = LEVELS[levelIdx];
    srand(cfg.seed);
    generateMazeKruskal(maze, cfg.rows, cfg.cols, 0);
    if (cfg.weighted) {
        assignRandomTerrainCosts(maze, cfg.mudPercent, cfg.maxMudCost);
    }
    srand((unsigned int)time(NULL));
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
        const char* fileUser = line;
        const char* filePass = comma + 1;

        if (strcmp(fileUser, username) == 0 && strcmp(filePass, password) == 0) {
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

static int registerUser(const char* filePath, const char* username, const char* password) {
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
                return -1; // Kullanici adi zaten kayitli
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
    const int screenWidth = 1280;
    const int screenHeight = 800;

    InitWindow(screenWidth, screenHeight, "Labirent & Harita Oyun Motoru - 2D Arayuz");
    SetTargetFPS(60);
    initCustomFont();

    const char* usersCsv = "data/kullanicilar.csv";
    const char* defaultCsv = "data/ornek_harita.csv";
    const char* savedCsv = "data/gui_harita.csv";
    const char* scoreCsv = "data/skorlar.csv";
    const char* scoreJson = "data/skorlar.json";

    AppScreen currentScreen = SCREEN_AUTH;
    int isRegisterTab = 0; // 0: Oturum Ac, 1: Kayit Ol
    int activeField = 0;   // 0: Kullanici Adi, 1: Sifre
    int showPassword = 0;

    char authUser[32] = "";
    char authPass[32] = "";
    char authMsg[128] = "Devam etmek icin oturum acin veya yeni kayit olusturun.";
    int authMsgError = 0;

    char loggedInUser[32] = "Misafir";

    Maze maze;
    memset(&maze, 0, sizeof(Maze));

    int currentLevel = 0; // 0..9 -> Seviye 1..10
    loadSpecificLevel(&maze, currentLevel);

    char statusMsg[160] = "Seviye 1 (7x7 - Cok Kolay) yuklendi.";
    int playerRow = maze.startRow;
    int playerCol = maze.startCol;
    Point undoStack[MAX_SIZE * MAX_SIZE];
    Point redoStack[MAX_SIZE * MAX_SIZE];
    int undoTop = 0;
    int redoTop = 0;
    int manualSteps = 0;
    int won = 0;
    clock_t manualStartClock = clock();

    resetPlayerToStart(&maze, &playerRow, &playerCol, undoStack, &undoTop, &redoTop, &manualSteps, &won, &manualStartClock);

    PathResult lastBfs = {0};
    PathResult lastAstar = {0};

    while (!WindowShouldClose()) {
        anyInteractiveHovered = 0;
        Vector2 mouse = GetMousePosition();

        // ============================================================
        // EKRAN 1: OTURUM ACMA & KAYIT OLMA EKRANI
        // ============================================================
        if (currentScreen == SCREEN_AUTH) {
            Rectangle card = {400, 115, 480, 560};
            Rectangle tabLogin = {435, 215, 200, 44};
            Rectangle tabReg   = {645, 215, 200, 44};
            Rectangle boxUser  = {435, 305, 410, 46};
            Rectangle boxPass  = {435, 392, 330, 46};
            Rectangle btnEye   = {773, 392, 72, 46};
            Rectangle btnSubmit = {435, 465, 410, 48};
            Rectangle btnGuest  = {435, 526, 410, 42};

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (CheckCollisionPointRec(mouse, boxUser)) activeField = 0;
                else if (CheckCollisionPointRec(mouse, boxPass)) activeField = 1;
            }
            if (IsKeyPressed(KEY_TAB)) {
                activeField = 1 - activeField;
            }

            handleTextInput(authUser, 24, activeField == 0);
            handleTextInput(authPass, 24, activeField == 1);

            BeginDrawing();
            ClearBackground((Color){13, 18, 28, 255});

            // Arka plan dekoratif izgara
            for (int gx = 0; gx < screenWidth; gx += 40) {
                DrawLine(gx, 0, gx, screenHeight, (Color){24, 32, 48, 120});
            }
            for (int gy = 0; gy < screenHeight; gy += 40) {
                DrawLine(0, gy, screenWidth, gy, (Color){24, 32, 48, 120});
            }

            // Ana Kart Golge + Govde
            DrawRectangleRounded((Rectangle){card.x, card.y + 8, card.width, card.height}, 0.04f, 12, (Color){5, 8, 15, 190});
            DrawRectangleRounded(card, 0.04f, 12, (Color){24, 31, 45, 255});
            DrawRectangleRoundedLinesEx(card, 0.04f, 12, 1.5f, (Color){56, 72, 99, 255});

            drawTextUI("LABIRENT OYUN MOTORU", 475, 142, 28, (Color){248, 250, 252, 255});
            drawTextUI("2D Strateji ve Yol Bulma Platformu", 502, 176, 16, (Color){148, 163, 184, 255});

            if (drawModernButton(tabLogin, "Oturum Ac", 18,
                                 (Color){36, 45, 64, 255}, (Color){37, 99, 235, 255},
                                 (Color){71, 85, 105, 255}, isRegisterTab == 0, mouse)) {
                isRegisterTab = 0;
                authMsgError = 0;
                snprintf(authMsg, sizeof(authMsg), "Kayitli hesabinizla giris yapin.");
            }

            if (drawModernButton(tabReg, "Kayit Ol", 18,
                                 (Color){36, 45, 64, 255}, (Color){16, 185, 129, 255},
                                 (Color){71, 85, 105, 255}, isRegisterTab == 1, mouse)) {
                isRegisterTab = 1;
                authMsgError = 0;
                snprintf(authMsg, sizeof(authMsg), "Yeni oyuncu hesabi olusturun.");
            }

            // Kullanici Adi Alani
            drawTextUI("Kullanici Adi:", 435, 280, 16, (Color){203, 213, 225, 255});
            if (CheckCollisionPointRec(mouse, boxUser)) anyInteractiveHovered = 1;
            DrawRectangleRounded(boxUser, 0.2f, 8, (Color){15, 21, 33, 255});
            DrawRectangleRoundedLinesEx(boxUser, 0.2f, 8, 1.5f,
                                        activeField == 0 ? (Color){56, 189, 248, 255} : (Color){71, 85, 105, 255});
            drawTextUI(authUser, boxUser.x + 14, boxUser.y + 12, 19, WHITE);
            if (activeField == 0 && ((int)(GetTime() * 2) % 2 == 0)) {
                Vector2 sz = MeasureTextEx(uiFont, authUser, 19, 0.8f);
                DrawRectangle((int)(boxUser.x + 16 + sz.x), (int)(boxUser.y + 11), 2, 24, (Color){56, 189, 248, 255});
            }

            // Sifre Alani
            drawTextUI("Sifre:", 435, 367, 16, (Color){203, 213, 225, 255});
            if (CheckCollisionPointRec(mouse, boxPass)) anyInteractiveHovered = 1;
            DrawRectangleRounded(boxPass, 0.2f, 8, (Color){15, 21, 33, 255});
            DrawRectangleRoundedLinesEx(boxPass, 0.2f, 8, 1.5f,
                                        activeField == 1 ? (Color){56, 189, 248, 255} : (Color){71, 85, 105, 255});

            char displayPass[32];
            if (showPassword) {
                strcpy(displayPass, authPass);
            } else {
                int pLen = (int)strlen(authPass);
                for (int i = 0; i < pLen; i++) displayPass[i] = '*';
                displayPass[pLen] = '\0';
            }
            drawTextUI(displayPass, boxPass.x + 14, boxPass.y + 12, 19, WHITE);
            if (activeField == 1 && ((int)(GetTime() * 2) % 2 == 0)) {
                Vector2 sz = MeasureTextEx(uiFont, displayPass, 19, 0.8f);
                DrawRectangle((int)(boxPass.x + 16 + sz.x), (int)(boxPass.y + 11), 2, 24, (Color){56, 189, 248, 255});
            }

            if (drawModernButton(btnEye, showPassword ? "Gizle" : "Goster", 15,
                                 (Color){51, 65, 85, 255}, (Color){71, 85, 105, 255},
                                 (Color){100, 116, 139, 255}, 0, mouse)) {
                showPassword = !showPassword;
            }

            // Giris / Kayit Butonu
            int submitted = drawModernButton(
                btnSubmit,
                isRegisterTab ? "Kayit Ol ve Basla" : "Oturum Ac",
                19,
                isRegisterTab ? (Color){5, 150, 105, 255} : (Color){37, 99, 235, 255},
                isRegisterTab ? (Color){16, 185, 129, 255} : (Color){59, 130, 246, 255},
                WHITE, 0, mouse
            ) || IsKeyPressed(KEY_ENTER);

            if (submitted) {
                if (strlen(authUser) < 2 || strlen(authPass) < 2) {
                    authMsgError = 1;
                    snprintf(authMsg, sizeof(authMsg), "Kullanici adi ve sifre en az 2 karakter olmali!");
                } else if (isRegisterTab) {
                    int regRes = registerUser(usersCsv, authUser, authPass);
                    if (regRes == 1) {
                        strcpy(loggedInUser, authUser);
                        currentScreen = SCREEN_GAME;
                        snprintf(statusMsg, sizeof(statusMsg), "Hos geldin %s! Kayit tamamlandi.", loggedInUser);
                    } else if (regRes == -1) {
                        authMsgError = 1;
                        snprintf(authMsg, sizeof(authMsg), "Bu kullanici adi zaten alinmis!");
                    } else {
                        authMsgError = 1;
                        snprintf(authMsg, sizeof(authMsg), "Kayit dosyasi (data/kullanicilar.csv) acilamadi!");
                    }
                } else {
                    if (authenticateUser(usersCsv, authUser, authPass)) {
                        strcpy(loggedInUser, authUser);
                        currentScreen = SCREEN_GAME;
                        snprintf(statusMsg, sizeof(statusMsg), "Hos geldin %s! Oturum acildi.", loggedInUser);
                    } else {
                        authMsgError = 1;
                        snprintf(authMsg, sizeof(authMsg), "Hatali kullanici adi veya sifre!");
                    }
                }
            }

            if (drawModernButton(btnGuest, "Misafir Olarak Oyna", 16,
                                 (Color){51, 65, 85, 255}, (Color){71, 85, 105, 255},
                                 (Color){100, 116, 139, 255}, 0, mouse)) {
                strcpy(loggedInUser, "Misafir");
                currentScreen = SCREEN_GAME;
                snprintf(statusMsg, sizeof(statusMsg), "Misafir oturumu ile baslatildi.");
            }

            // Durum Kutusu
            Color msgBg = authMsgError ? (Color){127, 29, 29, 255} : (Color){30, 41, 59, 255};
            DrawRectangleRounded((Rectangle){435, 585, 410, 56}, 0.2f, 8, msgBg);
            drawTextUI(authMsg, 448, 603, 15, WHITE);

            EndDrawing();
            SetMouseCursor(anyInteractiveHovered ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
            continue;
        }

        // ============================================================
        // EKRAN 2: 2D LABIRENT OYUN & ALGORITMA EKRANI
        // ============================================================
        const int mapAreaX = 24;
        const int mapAreaY = 24;
        const int mapAreaW = 800;
        const int mapAreaH = 752;

        int cellW = mapAreaW / (maze.cols > 0 ? maze.cols : 1);
        int cellH = mapAreaH / (maze.rows > 0 ? maze.rows : 1);
        int cellSize = (cellW < cellH) ? cellW : cellH;
        if (cellSize < 4) cellSize = 4;

        int gridPixelW = cellSize * maze.cols;
        int gridPixelH = cellSize * maze.rows;
        int offsetX = mapAreaX + (mapAreaW - gridPixelW) / 2;
        int offsetY = mapAreaY + (mapAreaH - gridPixelH) / 2;

        // Harita uzerinde fare ile duvar & zemin maliyeti duzenleme
        if (mouse.x >= offsetX && mouse.x < offsetX + gridPixelW &&
            mouse.y >= offsetY && mouse.y < offsetY + gridPixelH) {
            int clickedCol = (int)((mouse.x - offsetX) / cellSize);
            int clickedRow = (int)((mouse.y - offsetY) / cellSize);

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                if (!(clickedRow == playerRow && clickedCol == playerCol)) {
                    if (maze.grid[clickedRow][clickedCol] == 1) {
                        if (removeDynamicObstacle(&maze, clickedRow, clickedCol) == 1) {
                            snprintf(statusMsg, sizeof(statusMsg), "(%d,%d) noktasindaki duvar kaldirildi.", clickedRow, clickedCol);
                        }
                    } else if (maze.grid[clickedRow][clickedCol] == 0 || maze.grid[clickedRow][clickedCol] == 4) {
                        if (addDynamicObstacle(&maze, clickedRow, clickedCol) == 1) {
                            snprintf(statusMsg, sizeof(statusMsg), "(%d,%d) noktasina engel eklendi.", clickedRow, clickedCol);
                        }
                    }
                }
            } else if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
                if (maze.grid[clickedRow][clickedCol] != 1) {
                    int nextCost = maze.costs[clickedRow][clickedCol] + 2;
                    if (nextCost > 9) nextCost = 1;
                    if (setCellTerrainCost(&maze, clickedRow, clickedCol, nextCost) == 1) {
                        clearSolutionPath(&maze);
                        snprintf(statusMsg, sizeof(statusMsg), "(%d,%d) zemin maliyeti %d yapildi.", clickedRow, clickedCol, nextCost);
                    }
                }
            }
        }

        // Klavye Kontrolleri (WASD / Yon Tuslari + Z Undo / Y Redo)
        int dRow = 0, dCol = 0;
        if (IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) dRow = -1;
        else if (IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN)) dRow = 1;
        else if (IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT)) dCol = -1;
        else if (IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT)) dCol = 1;

        if ((dRow != 0 || dCol != 0) && !won) {
            int nr = playerRow + dRow;
            int nc = playerCol + dCol;
            if (nr >= 0 && nr < maze.rows && nc >= 0 && nc < maze.cols && maze.grid[nr][nc] != 1) {
                if (manualSteps == 0) manualStartClock = clock();
                playerRow = nr;
                playerCol = nc;
                manualSteps++;
                if (undoTop < MAX_SIZE * MAX_SIZE) {
                    undoStack[undoTop++] = (Point){playerRow, playerCol};
                }
                redoTop = 0;

                if (playerRow == maze.endRow && playerCol == maze.endCol) {
                    won = 1;
                    double elapsedMs = ((double)(clock() - manualStartClock) / CLOCKS_PER_SEC) * 1000.0;
                    saveScoreToCSV(scoreCsv, loggedInUser, LEVELS[currentLevel].name, manualSteps, elapsedMs);
                    exportScoreToJSON(scoreJson, loggedInUser, LEVELS[currentLevel].name, manualSteps, elapsedMs);
                    snprintf(statusMsg, sizeof(statusMsg), "TEBRIKLER! %s %d adimda tamamlandi!", LEVELS[currentLevel].name, manualSteps);
                }
            }
        }

        if (IsKeyPressed(KEY_Z) && undoTop > 1 && !won) {
            Point current = undoStack[--undoTop];
            if (redoTop < MAX_SIZE * MAX_SIZE) redoStack[redoTop++] = current;
            playerRow = undoStack[undoTop - 1].row;
            playerCol = undoStack[undoTop - 1].col;
            manualSteps++;
            snprintf(statusMsg, sizeof(statusMsg), "Hamle geri alindi -> (%d,%d)", playerRow, playerCol);
        }

        if (IsKeyPressed(KEY_Y) && redoTop > 0 && !won) {
            Point next = redoStack[--redoTop];
            undoStack[undoTop++] = next;
            playerRow = next.row;
            playerCol = next.col;
            manualSteps++;
            snprintf(statusMsg, sizeof(statusMsg), "Hamle yinelendi -> (%d,%d)", playerRow, playerCol);
        }

        // ==================== CIZIM ASAMASI ====================
        BeginDrawing();
        ClearBackground((Color){13, 18, 28, 255});

        // Sol Harita Paneli
        DrawRectangleRounded((Rectangle){mapAreaX - 6, mapAreaY - 6, mapAreaW + 12, mapAreaH + 12}, 0.02f, 10, (Color){24, 31, 45, 255});
        DrawRectangleRoundedLinesEx((Rectangle){mapAreaX - 6, mapAreaY - 6, mapAreaW + 12, mapAreaH + 12}, 0.02f, 10, 1.5f, (Color){51, 65, 85, 255});

        for (int r = 0; r < maze.rows; r++) {
            for (int c = 0; c < maze.cols; c++) {
                int x = offsetX + c * cellSize;
                int y = offsetY + r * cellSize;
                int cell = maze.grid[r][c];
                int cost = maze.costs[r][c];

                Color cellColor = (Color){226, 232, 240, 255};
                if (cell == 1) cellColor = (Color){33, 41, 56, 255};
                else if (cell == 2) cellColor = (Color){34, 197, 94, 255};
                else if (cell == 3) cellColor = (Color){239, 68, 68, 255};
                else if (cell == 4) cellColor = (Color){56, 189, 248, 255};
                else if (cost > 1) {
                    int shade = 235 - cost * 17;
                    if (shade < 85) shade = 85;
                    cellColor = (Color){245, (unsigned char)shade, 95, 255};
                }

                DrawRectangle(x, y, cellSize, cellSize, cellColor);
                if (cellSize >= 10) {
                    DrawRectangleLines(x, y, cellSize, cellSize, (Color){15, 23, 42, 85});
                }

                if (cellSize >= 18) {
                    float fSize = (float)(cellSize * 0.52f);
                    if (cell == 2) {
                        drawTextUI("S", x + cellSize * 0.32f, y + cellSize * 0.22f, fSize, WHITE);
                    } else if (cell == 3) {
                        drawTextUI("E", x + cellSize * 0.32f, y + cellSize * 0.22f, fSize, WHITE);
                    } else if (cell != 1 && cost > 1) {
                        char costTxt[8];
                        snprintf(costTxt, sizeof(costTxt), "%d", cost);
                        drawTextUI(costTxt, x + cellSize * 0.34f, y + cellSize * 0.22f, fSize - 2, (Color){30, 41, 59, 255});
                    }
                }
            }
        }

        // Oyuncu Dairesi
        int px = offsetX + playerCol * cellSize + cellSize / 2;
        int py = offsetY + playerRow * cellSize + cellSize / 2;
        float radius = cellSize * 0.36f;
        if (radius < 3.0f) radius = 3.0f;
        DrawCircle(px, py + 2, radius, (Color){0, 0, 0, 110});
        DrawCircle(px, py, radius, (Color){245, 158, 11, 255});
        DrawCircleLines(px, py, radius, WHITE);

        // ==================== SAG KONTROL PANELI ====================
        DrawRectangleRounded((Rectangle){844, 18, 412, 764}, 0.03f, 10, (Color){24, 31, 45, 255});
        DrawRectangleRoundedLinesEx((Rectangle){844, 18, 412, 764}, 0.03f, 10, 1.5f, (Color){51, 65, 85, 255});

        // Ust Kullanici Bilgi & Cikis Bari
        DrawRectangleRounded((Rectangle){860, 34, 265, 38}, 0.25f, 8, (Color){15, 21, 33, 255});
        char userBadge[48];
        snprintf(userBadge, sizeof(userBadge), "Oyuncu: %s", loggedInUser);
        drawTextUI(userBadge, 874, 43, 17, (Color){56, 189, 248, 255});

        if (drawModernButton((Rectangle){1135, 34, 105, 38}, "Cikis Yap", 15,
                             (Color){153, 27, 27, 255}, (Color){220, 38, 38, 255},
                             (Color){248, 113, 113, 255}, 0, mouse)) {
            currentScreen = SCREEN_AUTH;
            authPass[0] = '\0';
            authMsgError = 0;
            snprintf(authMsg, sizeof(authMsg), "Oturum kapatildi.");
        }

        // Bolum 1: 10 Seviye Secici
        drawTextUI("SEVIYE SECIMI (1 - 10)", 860, 86, 15, (Color){148, 163, 184, 255});

        if (drawModernButton((Rectangle){860, 110, 44, 38}, "<", 20,
                             (Color){51, 65, 85, 255}, (Color){71, 85, 105, 255},
                             (Color){100, 116, 139, 255}, 0, mouse)) {
            currentLevel = (currentLevel + 9) % 10;
            loadSpecificLevel(&maze, currentLevel);
            memset(&lastBfs, 0, sizeof(PathResult));
            memset(&lastAstar, 0, sizeof(PathResult));
            resetPlayerToStart(&maze, &playerRow, &playerCol, undoStack, &undoTop, &redoTop, &manualSteps, &won, &manualStartClock);
            snprintf(statusMsg, sizeof(statusMsg), "%s (%dx%d - %s) yuklendi.",
                     LEVELS[currentLevel].name, LEVELS[currentLevel].rows, LEVELS[currentLevel].cols, LEVELS[currentLevel].difficultyLabel);
        }

        DrawRectangleRounded((Rectangle){912, 110, 276, 38}, 0.22f, 8, (Color){15, 21, 33, 255});
        DrawRectangleRoundedLinesEx((Rectangle){912, 110, 276, 38}, 0.22f, 8, 1.2f, (Color){56, 189, 248, 180});
        char levelTitle[64];
        snprintf(levelTitle, sizeof(levelTitle), "%s | %dx%d (%s)",
                 LEVELS[currentLevel].name, LEVELS[currentLevel].rows, LEVELS[currentLevel].cols, LEVELS[currentLevel].difficultyLabel);
        Vector2 lvlTxtSize = MeasureTextEx(uiFont, levelTitle, 16, 0.8f);
        drawTextUI(levelTitle, 912 + (276 - lvlTxtSize.x) * 0.5f, 120, 16, WHITE);

        if (drawModernButton((Rectangle){1196, 110, 44, 38}, ">", 20,
                             (Color){51, 65, 85, 255}, (Color){71, 85, 105, 255},
                             (Color){100, 116, 139, 255}, 0, mouse)) {
            currentLevel = (currentLevel + 1) % 10;
            loadSpecificLevel(&maze, currentLevel);
            memset(&lastBfs, 0, sizeof(PathResult));
            memset(&lastAstar, 0, sizeof(PathResult));
            resetPlayerToStart(&maze, &playerRow, &playerCol, undoStack, &undoTop, &redoTop, &manualSteps, &won, &manualStartClock);
            snprintf(statusMsg, sizeof(statusMsg), "%s (%dx%d - %s) yuklendi.",
                     LEVELS[currentLevel].name, LEVELS[currentLevel].rows, LEVELS[currentLevel].cols, LEVELS[currentLevel].difficultyLabel);
        }

        // 1..10 Hizli Seviye Butonlari
        for (int i = 0; i < 10; i++) {
            int rowIdx = i / 5;
            int colIdx = i % 5;
            Rectangle pill = {860.0f + colIdx * 77.0f, 156.0f + rowIdx * 40.0f, 72.0f, 34.0f};
            char pillLabel[16];
            snprintf(pillLabel, sizeof(pillLabel), "Sev %d", i + 1);

            if (drawModernButton(pill, pillLabel, 14,
                                 (Color){36, 45, 64, 255}, (Color){37, 99, 235, 255},
                                 (Color){71, 85, 105, 255}, currentLevel == i, mouse)) {
                currentLevel = i;
                loadSpecificLevel(&maze, currentLevel);
                memset(&lastBfs, 0, sizeof(PathResult));
                memset(&lastAstar, 0, sizeof(PathResult));
                resetPlayerToStart(&maze, &playerRow, &playerCol, undoStack, &undoTop, &redoTop, &manualSteps, &won, &manualStartClock);
                snprintf(statusMsg, sizeof(statusMsg), "%s (%dx%d - %s) yuklendi.",
                         LEVELS[currentLevel].name, LEVELS[currentLevel].rows, LEVELS[currentLevel].cols, LEVELS[currentLevel].difficultyLabel);
            }
        }

        // Bolum 2: Harita & Algoritma Butonlari
        if (drawModernButton((Rectangle){860, 248, 185, 38}, "CSV Yukle", 16,
                             (Color){51, 65, 85, 255}, (Color){71, 85, 105, 255},
                             (Color){100, 116, 139, 255}, 0, mouse)) {
            if (loadMazeFromCSV(defaultCsv, &maze)) {
                memset(&lastBfs, 0, sizeof(PathResult));
                memset(&lastAstar, 0, sizeof(PathResult));
                resetPlayerToStart(&maze, &playerRow, &playerCol, undoStack, &undoTop, &redoTop, &manualSteps, &won, &manualStartClock);
                snprintf(statusMsg, sizeof(statusMsg), "'%s' yuklendi (%dx%d).", defaultCsv, maze.rows, maze.cols);
            } else {
                snprintf(statusMsg, sizeof(statusMsg), "HATA: '%s' bulunamadi!", defaultCsv);
            }
        }

        if (drawModernButton((Rectangle){1055, 248, 185, 38}, "CSV Kaydet", 16,
                             (Color){51, 65, 85, 255}, (Color){71, 85, 105, 255},
                             (Color){100, 116, 139, 255}, 0, mouse)) {
            clearSolutionPath(&maze);
            if (saveMazeToCSV(savedCsv, &maze)) {
                snprintf(statusMsg, sizeof(statusMsg), "Harita '%s' konumuna kaydedildi.", savedCsv);
            }
        }

        if (drawModernButton((Rectangle){860, 294, 185, 38}, "Rastgele Uret", 16,
                             (Color){29, 78, 216, 255}, (Color){37, 99, 235, 255},
                             (Color){96, 165, 250, 255}, 0, mouse)) {
            generateMazeKruskal(&maze, LEVELS[currentLevel].rows, LEVELS[currentLevel].cols, 1);
            memset(&lastBfs, 0, sizeof(PathResult));
            memset(&lastAstar, 0, sizeof(PathResult));
            resetPlayerToStart(&maze, &playerRow, &playerCol, undoStack, &undoTop, &redoTop, &manualSteps, &won, &manualStartClock);
            snprintf(statusMsg, sizeof(statusMsg), "%dx%d yeni rastgele harita uretildi.", maze.rows, maze.cols);
        }

        if (drawModernButton((Rectangle){1055, 294, 185, 38}, "Sifirla & Basa Don", 16,
                             (Color){185, 28, 28, 255}, (Color){220, 38, 38, 255},
                             (Color){248, 113, 113, 255}, 0, mouse)) {
            clearSolutionPath(&maze);
            resetPlayerToStart(&maze, &playerRow, &playerCol, undoStack, &undoTop, &redoTop, &manualSteps, &won, &manualStartClock);
            snprintf(statusMsg, sizeof(statusMsg), "Rota temizlendi, oyuncu baslangica dondu.");
        }

        if (drawModernButton((Rectangle){860, 344, 185, 44}, "BFS ile Coz", 17,
                             (Color){5, 150, 105, 255}, (Color){16, 185, 129, 255},
                             (Color){110, 231, 183, 255}, 0, mouse)) {
            clearSolutionPath(&maze);
            lastBfs = solveMazeBFS(&maze);
            if (lastBfs.found) {
                applyPathToMaze(&maze, &lastBfs);
                saveScoreToCSV(scoreCsv, loggedInUser, "BFS-2D", lastBfs.steps, lastBfs.elapsedMs);
                exportScoreToJSON(scoreJson, loggedInUser, "BFS-2D", lastBfs.steps, lastBfs.elapsedMs);
                snprintf(statusMsg, sizeof(statusMsg), "BFS: %d adim, maliyet %d (%.2f ms)", lastBfs.steps, lastBfs.totalCost, lastBfs.elapsedMs);
            } else {
                snprintf(statusMsg, sizeof(statusMsg), "BFS hedefe ulasan yol bulamadi!");
            }
        }

        if (drawModernButton((Rectangle){1055, 344, 185, 44}, "A* ile Coz", 17,
                             (Color){217, 119, 6, 255}, (Color){245, 158, 11, 255},
                             (Color){253, 224, 71, 255}, 0, mouse)) {
            clearSolutionPath(&maze);
            lastAstar = solveMazeAStar(&maze);
            if (lastAstar.found) {
                applyPathToMaze(&maze, &lastAstar);
                saveScoreToCSV(scoreCsv, loggedInUser, "A*-2D", lastAstar.steps, lastAstar.elapsedMs);
                exportScoreToJSON(scoreJson, loggedInUser, "A*-2D", lastAstar.steps, lastAstar.elapsedMs);
                snprintf(statusMsg, sizeof(statusMsg), "A*: %d adim, maliyet %d (%.2f ms)", lastAstar.steps, lastAstar.totalCost, lastAstar.elapsedMs);
            } else {
                snprintf(statusMsg, sizeof(statusMsg), "A* hedefe ulasan yol bulamadi!");
            }
        }

        // Algoritma Karsilastirma Karti
        DrawRectangleRounded((Rectangle){860, 402, 380, 134}, 0.08f, 8, (Color){15, 21, 33, 255});
        drawTextUI("ALGORITMA KARSILASTIRMASI", 874, 412, 15, (Color){56, 189, 248, 255});

        char bfsInfo[96];
        if (lastBfs.found) {
            snprintf(bfsInfo, sizeof(bfsInfo), "BFS -> Adim: %d | Maliyet: %d | Gezilen: %d | %.2fms",
                     lastBfs.steps, lastBfs.totalCost, lastBfs.visitedCount, lastBfs.elapsedMs);
        } else {
            snprintf(bfsInfo, sizeof(bfsInfo), "BFS -> Henuz calistirilmadi");
        }
        drawTextUI(bfsInfo, 874, 438, 15, (Color){110, 231, 183, 255});

        char astarInfo[96];
        if (lastAstar.found) {
            snprintf(astarInfo, sizeof(astarInfo), "A*  -> Adim: %d | Maliyet: %d | Gezilen: %d | %.2fms",
                     lastAstar.steps, lastAstar.totalCost, lastAstar.visitedCount, lastAstar.elapsedMs);
        } else {
            snprintf(astarInfo, sizeof(astarInfo), "A*  -> Henuz calistirilmadi");
        }
        drawTextUI(astarInfo, 874, 464, 15, (Color){253, 224, 71, 255});

        drawTextUI("BFS en kisa adimi, A* en dusuk zemin maliyetini secer.", 874, 502, 14, (Color){148, 163, 184, 255});

        // Manuel Oyun & Kontroller Karti
        DrawRectangleRounded((Rectangle){860, 548, 380, 140}, 0.08f, 8, (Color){15, 21, 33, 255});
        drawTextUI("MANUEL OYUN & STACK DURUMU", 874, 558, 15, (Color){245, 158, 11, 255});

        char manualStats[96];
        snprintf(manualStats, sizeof(manualStats), "Konum: (%d,%d) | Adim: %d | Undo: %d | Redo: %d",
                 playerRow, playerCol, manualSteps, (undoTop > 0 ? undoTop - 1 : 0), redoTop);
        drawTextUI(manualStats, 874, 584, 15, WHITE);

        drawTextUI("WASD / Yon Tuslari : Hareket Et", 874, 612, 14, (Color){203, 213, 225, 255});
        drawTextUI("Z / Y Tuslari      : Geri Al (Undo) / Yinele (Redo)", 874, 633, 14, (Color){203, 213, 225, 255});
        drawTextUI("Sol / Sag Tik      : Duvar Ekle-Sil / Zemin Maliyeti", 874, 654, 14, (Color){203, 213, 225, 255});

        // Alt Durum Cubugu (Bolum gecilince Sonraki Seviye butonu cikar)
        if (won && currentLevel < 9) {
            DrawRectangleRounded((Rectangle){860, 700, 240, 64}, 0.1f, 8, (Color){21, 128, 61, 255});
            drawTextUI("BOLUM TAMAMLANDI!", 872, 710, 15, WHITE);
            char winSub[48];
            snprintf(winSub, sizeof(winSub), "Toplam %d adim.", manualSteps);
            drawTextUI(winSub, 872, 732, 14, (Color){187, 247, 208, 255});

            if (drawModernButton((Rectangle){1108, 700, 132, 64}, "Sonraki ->", 17,
                                 (Color){5, 150, 105, 255}, (Color){16, 185, 129, 255},
                                 WHITE, 0, mouse)) {
                currentLevel++;
                loadSpecificLevel(&maze, currentLevel);
                memset(&lastBfs, 0, sizeof(PathResult));
                memset(&lastAstar, 0, sizeof(PathResult));
                resetPlayerToStart(&maze, &playerRow, &playerCol, undoStack, &undoTop, &redoTop, &manualSteps, &won, &manualStartClock);
                snprintf(statusMsg, sizeof(statusMsg), "%s (%dx%d - %s) yuklendi.",
                         LEVELS[currentLevel].name, LEVELS[currentLevel].rows, LEVELS[currentLevel].cols, LEVELS[currentLevel].difficultyLabel);
            }
        } else {
            DrawRectangleRounded((Rectangle){860, 700, 380, 64}, 0.1f, 8,
                                 won ? (Color){21, 128, 61, 255} : (Color){36, 45, 64, 255});
            drawTextUI("DURUM:", 874, 709, 13, (Color){148, 163, 184, 255});
            drawTextUI(statusMsg, 874, 730, 15, WHITE);
        }

        EndDrawing();
        SetMouseCursor(anyInteractiveHovered ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
    }

    if (uiFont.texture.id != GetFontDefault().texture.id) {
        UnloadFont(uiFont);
    }
    CloseWindow();
}
