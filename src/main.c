#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/io_manager.h"

static void printMenu(const char* playerName, int mazeLoaded) {
    printf("\n====================================================\n");
    printf("   LABIRENT / HARITA OYUN MOTORU (Oyuncu: %s)\n", playerName);
    printf("====================================================\n");
    printf("Harita Durumu: %s\n", mazeLoaded ? "[YUKLU]" : "[YUKLU DEGIL]");
    printf("----------------------------------------------------\n");
    printf("1. CSV Dosyasindan Harita Yukle\n");
    printf("2. Mevcut Haritayi Goruntule\n");
    printf("3. Labirenti Kendin Coz (WASD + Undo/Redo Stack)\n");
    printf("4. Mevcut Haritayi Yeni CSV Olarak Kaydet\n");
    printf("5. Skor Tablosunu Goruntule (CSV)\n");
    printf("6. Otomatik Cozucu: BFS & A* (Graf Modulu - Bekleniyor)\n");
    printf("7. Skor Analizi: AVL & Siralama (Analiz Modulu - Bekleniyor)\n");
    printf("0. Cikis\n");
    printf("----------------------------------------------------\n");
    printf("Seciminiz: ");
}

static void previewMaze(const Maze* maze) {
    printf("\nHarita Boyutu: %dx%d | Baslangic: (%d,%d) | Hedef: (%d,%d)\n\n",
           maze->rows, maze->cols, maze->startRow, maze->startCol, maze->endRow, maze->endCol);

    for (int i = 0; i < maze->rows; i++) {
        for (int j = 0; j < maze->cols; j++) {
            if (maze->grid[i][j] == 1) printf("# ");
            else if (maze->grid[i][j] == 2) printf("S ");
            else if (maze->grid[i][j] == 3) printf("E ");
            else printf(". ");
        }
        printf("\n");
    }
}

int main() {
    Maze currentMaze;
    int mazeLoaded = 0;
    char playerName[50];
    char input[128];

    const char* defaultMapPath = "data/ornek_harita.csv";
    const char* scoreCsvPath = "data/skorlar.csv";

    printf("Oyuncu adinizi girin: ");
    if (fgets(playerName, sizeof(playerName), stdin)) {
        playerName[strcspn(playerName, "\r\n")] = 0;
    }
    if (strlen(playerName) == 0) {
        strcpy(playerName, "Oyuncu1");
    }

    while (1) {
        printMenu(playerName, mazeLoaded);

        if (!fgets(input, sizeof(input), stdin)) break;
        int choice = atoi(input);

        switch (choice) {
            case 1: {
                char path[128];
                printf("Dosya yolu girin (Varsayilan '%s' icin Enter'a basin): ", defaultMapPath);
                if (fgets(path, sizeof(path), stdin)) {
                    path[strcspn(path, "\r\n")] = 0;
                }
                if (strlen(path) == 0) {
                    strcpy(path, defaultMapPath);
                }

                if (loadMazeFromCSV(path, &currentMaze)) {
                    mazeLoaded = 1;
                    printf("--> Harita basariyla yuklendi! (%dx%d)\n", currentMaze.rows, currentMaze.cols);
                }
                break;
            }
            case 2:
                if (!mazeLoaded) {
                    printf("--> Once 1. secenekten bir harita yuklemelisiniz!\n");
                } else {
                    previewMaze(&currentMaze);
                }
                break;

            case 3:
                if (!mazeLoaded) {
                    printf("--> Once 1. secenekten bir harita yuklemelisiniz!\n");
                } else {
                    playManualMode(&currentMaze, playerName, scoreCsvPath);
                }
                break;

            case 4: {
                if (!mazeLoaded) {
                    printf("--> Kaydedilecek yuklu bir harita yok!\n");
                    break;
                }
                char outPath[128];
                printf("Kaydedilecek dosya adi (orn: data/yedek_harita.csv): ");
                if (fgets(outPath, sizeof(outPath), stdin)) {
                    outPath[strcspn(outPath, "\r\n")] = 0;
                }
                if (strlen(outPath) > 0 && saveMazeToCSV(outPath, &currentMaze)) {
                    printf("--> Harita '%s' konumuna kaydedildi.\n", outPath);
                }
                break;
            }
            case 5:
                printScoresFromCSV(scoreCsvPath);
                break;

            case 6:
                printf("--> [Bilgi] Graf ve yol bulma (BFS / A*) modulu eklendiginde burada calisacak.\n");
                break;

            case 7:
                printf("--> [Bilgi] AVL Agaci, QuickSort/MergeSort ve Binary Search modulu eklendiginde burada calisacak.\n");
                break;

            case 0:
                printf("Programdan cikiliyor. Iyi calismalar!\n");
                return 0;

            default:
                printf("--> Gecersiz secim! Lutfen 0-7 arasi bir sayi girin.\n");
                break;
        }
    }

    return 0;
}