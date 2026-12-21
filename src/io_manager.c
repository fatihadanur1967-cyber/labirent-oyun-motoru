#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "../include/io_manager.h"

// ==========================================
// 1. STACK (UNDO / REDO) OPERASYONLARI
// ==========================================

void initStack(MoveStack* s) {
    s->top = -1;
}

int isStackEmpty(const MoveStack* s) {
    return s->top == -1;
}

int isStackFull(const MoveStack* s) {
    return s->top >= MAX_STACK - 1;
}

int pushMove(MoveStack* s, Point p) {
    if (isStackFull(s)) {
        return 0; // Yığın dolu
    }
    s->items[++(s->top)] = p;
    return 1;
}

Point popMove(MoveStack* s) {
    Point invalid = {-1, -1};
    if (isStackEmpty(s)) {
        return invalid;
    }
    return s->items[(s->top)--];
}

Point peekMove(const MoveStack* s) {
    Point invalid = {-1, -1};
    if (isStackEmpty(s)) {
        return invalid;
    }
    return s->items[s->top];
}

void clearStack(MoveStack* s) {
    s->top = -1;
}

// ==========================================
// 2. DOSYA GİRİŞ / ÇIKIŞ (CSV & JSON)
// ==========================================

int loadMazeFromCSV(const char* filename, Maze* maze) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        printf("Hata: '%s' dosyasi acilamadi!\n", filename);
        return 0;
    }

    char line[1024];
    int row = 0;
    int cols = 0;
    int hasStart = 0, hasEnd = 0;

    while (fgets(line, sizeof(line), file) && row < MAX_SIZE) {
        // Satır sonu karakterlerini temizle
        line[strcspn(line, "\r\n")] = 0;
        if (strlen(line) == 0) continue;

        int col = 0;
        char* token = strtok(line, ",");
        while (token != NULL && col < MAX_SIZE) {
            int val = atoi(token);
            maze->grid[row][col] = val;
            maze->costs[row][col] = (val == 1) ? 9999 : 1; // Varsayılan zemin maliyeti

            if (val == 2) {
                maze->startRow = row;
                maze->startCol = col;
                hasStart = 1;
            } else if (val == 3) {
                maze->endRow = row;
                maze->endCol = col;
                hasEnd = 1;
            }

            col++;
            token = strtok(NULL, ",");
        }

        if (row == 0) {
            cols = col;
        }
        row++;
    }

    fclose(file);

    if (row == 0 || cols == 0 || !hasStart || !hasEnd) {
        printf("Hata: CSV haritasi gecersiz (Baslangic '2' veya Bitis '3' eksik).\n");
        return 0;
    }

    maze->rows = row;
    maze->cols = cols;
    return 1;
}

int saveMazeToCSV(const char* filename, const Maze* maze) {
    FILE* file = fopen(filename, "w");
    if (!file) {
        printf("Hata: '%s' dosyasina yazilamadi!\n", filename);
        return 0;
    }

    for (int i = 0; i < maze->rows; i++) {
        for (int j = 0; j < maze->cols; j++) {
            fprintf(file, "%d", maze->grid[i][j]);
            if (j < maze->cols - 1) {
                fprintf(file, ",");
            }
        }
        fprintf(file, "\n");
    }

    fclose(file);
    return 1;
}

int saveScoreToCSV(const char* filename, const char* playerName, const char* algorithm, int steps, double timeMs) {
    // Dosya daha önce yoksa başlık satırı eklemek için kontrol et
    FILE* check = fopen(filename, "r");
    int isNewFile = (check == NULL);
    if (check) fclose(check);

    FILE* file = fopen(filename, "a");
    if (!file) {
        printf("Hata: Skor dosyasi ('%s') acilamadi!\n", filename);
        return 0;
    }

    if (isNewFile) {
        fprintf(file, "Oyuncu,Algoritma,AdimSayisi,Sure_ms\n");
    }

    fprintf(file, "%s,%s,%d,%.3f\n", playerName, algorithm, steps, timeMs);
    fclose(file);
    return 1;
}

int exportScoreToJSON(const char* filename, const char* playerName, const char* algorithm, int steps, double timeMs) {
    FILE* file = fopen(filename, "r+");
    if (!file) {
        // Dosya yoksa geçerli bir JSON dizisi başlat
        file = fopen(filename, "w");
        if (!file) return 0;
        fprintf(file, "[\n  {\n    \"oyuncu\": \"%s\",\n    \"algoritma\": \"%s\",\n    \"adim_sayisi\": %d,\n    \"sure_ms\": %.3f\n  }\n]\n",
                playerName, algorithm, steps, timeMs);
        fclose(file);
        return 1;
    }

    // Dosya varsa sondaki ']' karakterini bulup üzerine yeni kaydı ekle
    fseek(file, 0, SEEK_END);
    long pos = ftell(file);
    int foundBracket = 0;

    while (pos > 0) {
        pos--;
        fseek(file, pos, SEEK_SET);
        int ch = fgetc(file);
        if (ch == ']') {
            foundBracket = 1;
            break;
        }
    }

    if (foundBracket) {
        fseek(file, pos, SEEK_SET);
        fprintf(file, ",\n  {\n    \"oyuncu\": \"%s\",\n    \"algoritma\": \"%s\",\n    \"adim_sayisi\": %d,\n    \"sure_ms\": %.3f\n  }\n]\n",
                playerName, algorithm, steps, timeMs);
    }

    fclose(file);
    return 1;
}

void printScoresFromCSV(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        printf("\nHenuz kayitli bir skor dosyasi bulunamadi (%s).\n", filename);
        return;
    }

    char line[256];
    int lineNum = 0;
    printf("\n====================================================\n");
    printf("                  SKOR TABLOSU (CSV)                \n");
    printf("====================================================\n");

    while (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\r\n")] = 0;
        if (lineNum == 0) {
            printf("%-15s | %-12s | %-10s | %-10s\n", "Oyuncu", "Yontem", "Adim", "Sure (ms)");
            printf("----------------------------------------------------\n");
        } else {
            char* name = strtok(line, ",");
            char* algo = strtok(NULL, ",");
            char* steps = strtok(NULL, ",");
            char* timeStr = strtok(NULL, ",");
            if (name && algo && steps && timeStr) {
                printf("%-15s | %-12s | %-10s | %-10s\n", name, algo, steps, timeStr);
            }
        }
        lineNum++;
    }
    printf("====================================================\n");
    fclose(file);
}

// ==========================================
// 3. MANUEL OYUN MODU (WASD + UNDO / REDO)
// ==========================================

static void drawManualMaze(const Maze* maze, Point playerPos) {
    printf("\n");
    for (int i = 0; i < maze->rows; i++) {
        for (int j = 0; j < maze->cols; j++) {
            if (i == playerPos.row && j == playerPos.col) {
                printf("P "); // Oyuncu
            } else if (maze->grid[i][j] == 1) {
                printf("# "); // Duvar
            } else if (maze->grid[i][j] == 2) {
                printf("S "); // Başlangıç
            } else if (maze->grid[i][j] == 3) {
                printf("E "); // Bitiş (Hedef)
            } else {
                printf(". "); // Açık Yol
            }
        }
        printf("\n");
    }
}

int playManualMode(Maze* maze, const char* playerName, const char* scoreFile) {
    MoveStack undoStack;
    MoveStack redoStack;
    initStack(&undoStack);
    initStack(&redoStack);

    Point current = {maze->startRow, maze->startCol};
    int steps = 0;
    char input[32];

    clock_t startTime = clock();

    while (1) {
        drawManualMaze(maze, current);
        printf("\nAdim: %d | Undo Hakki: %d | Redo Hakki: %d\n", steps, undoStack.top + 1, redoStack.top + 1);
        printf("Hareket: [W] Yukari, [S] Asagi, [A] Sol, [D] Sag | [Z] Geri Al (Undo), [Y] Ileri Al (Redo), [Q] Cikis\n");
        printf("Seciminiz: ");

        if (!fgets(input, sizeof(input), stdin)) break;
        char cmd = (char)toupper((unsigned char)input[0]);

        if (cmd == 'Q') {
            printf("Manuel oyundan cikildi.\n");
            return 0;
        }

        if (cmd == 'Z') {
            // UNDO İŞLEMİ
            if (isStackEmpty(&undoStack)) {
                printf("--> Geri alinacak hamle yok!\n");
            } else {
                pushMove(&redoStack, current);
                current = popMove(&undoStack);
                steps--;
                printf("--> Hamle geri alindi (Undo).\n");
            }
            continue;
        }

        if (cmd == 'Y') {
            // REDO İŞLEMİ
            if (isStackEmpty(&redoStack)) {
                printf("--> Ileri alinacak hamle yok!\n");
            } else {
                pushMove(&undoStack, current);
                current = popMove(&redoStack);
                steps++;
                printf("--> Hamle ileri alindi (Redo).\n");
            }
            continue;
        }

        int nextRow = current.row;
        int nextCol = current.col;

        if (cmd == 'W') nextRow--;
        else if (cmd == 'S') nextRow++;
        else if (cmd == 'A') nextCol--;
        else if (cmd == 'D') nextCol++;
        else {
            printf("--> Gecersiz tus! Sadece W, A, S, D, Z, Y veya Q kullanin.\n");
            continue;
        }

        // Sınır ve duvar kontrolü
        if (nextRow < 0 || nextRow >= maze->rows || nextCol < 0 || nextCol >= maze->cols) {
            printf("--> Harita siniri disina cikamazsiniz!\n");
            continue;
        }
        if (maze->grid[nextRow][nextCol] == 1) {
            printf("--> Duvara carptiniz!\n");
            continue;
        }

        // Geçerli hamle: Mevcut konumu Undo yığınına at ve Redo geçmişini sıfırla
        pushMove(&undoStack, current);
        clearStack(&redoStack);

        current.row = nextRow;
        current.col = nextCol;
        steps++;

        // Hedefe ulaşıldı mı?
        if (current.row == maze->endRow && current.col == maze->endCol) {
            clock_t endTime = clock();
            double elapsedMs = ((double)(endTime - startTime) / CLOCKS_PER_SEC) * 1000.0;

            drawManualMaze(maze, current);
            printf("\nTEBRIKLER %s! Labirenti %d adimda (%.2f ms) cozdunuz!\n", playerName, steps, elapsedMs);

            saveScoreToCSV(scoreFile, playerName, "Manuel", steps, elapsedMs);
            exportScoreToJSON("data/skorlar.json", playerName, "Manuel", steps, elapsedMs);
            return 1;
        }
    }

    return 0;
}