#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/io_manager.h"
#include "../include/maze_graph.h"
#include "../include/algo_engine.h"
#include "../include/gui_renderer.h"

static void printMenu(const char *playerName, int mazeLoaded)
{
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
    printf("6. Graf & Yol Bulma Motoru (Kruskal / BFS / A*)\n");
    printf("7. Skor Analizi: AVL, Trie, Siralama & Karmasiklik (Kisi A)\n");
    printf("8. 2D Gorsel Arayuzu Baslat (Raylib)\n");
    printf("0. Cikis\n");
    printf("----------------------------------------------------\n");
    printf("Seciminiz: ");
}

static void handleGraphModuleMenu(Maze *currentMaze, int *mazeLoaded, const char *playerName, const char *scoreCsvPath)
{
    char input[128];

    while (1)
    {
        printf("\n----------------------------------------------------\n");
        printf("      GRAF & YOL BULMA MOTORU (Kisi 1 Modulu)       \n");
        printf("----------------------------------------------------\n");
        printf("1. Rastgele Labirent Uret (Kruskal + Union-Find)\n");
        printf("2. Dinamik Engel Ekle / Kaldir veya Zemin Maliyeti Ata\n");
        printf("3. Haritayi Maliyetleriyle Goruntule\n");
        printf("4. BFS ile Coz (En Az Adim - Queue)\n");
        printf("5. A* ile Coz (En Dusuk Maliyet - Min-Heap)\n");
        printf("6. BFS vs A* Karsilastirmali Analiz\n");
        printf("7. Performans Hiz Testleri (20x20, 50x50, 100x100)\n");
        printf("0. Ana Menuye Don\n");
        printf("----------------------------------------------------\n");
        printf("Seciminiz: ");

        if (!fgets(input, sizeof(input), stdin))
            break;
        int subChoice = atoi(input);

        if (subChoice == 0)
            break;

        switch (subChoice)
        {
        case 1:
        {
            int r, c, weighted;
            printf("Satir sayisi (5-%d, orn 15 veya 20): ", MAX_SIZE);
            if (!fgets(input, sizeof(input), stdin))
                break;
            r = atoi(input);

            printf("Sutun sayisi (5-%d, orn 15 veya 20): ", MAX_SIZE);
            if (!fgets(input, sizeof(input), stdin))
                break;
            c = atoi(input);

            printf("Maliyetli zeminler (~) eklensin mi? (1: Evet, 0: Hayir): ");
            if (!fgets(input, sizeof(input), stdin))
                break;
            weighted = atoi(input);

            generateMazeKruskal(currentMaze, r, c, weighted);
            *mazeLoaded = 1;
            printf("--> %dx%d boyutunda Kruskal labirenti uretildi!\n", currentMaze->rows, currentMaze->cols);
            if (currentMaze->rows <= 40 && currentMaze->cols <= 40)
            {
                printMaze(currentMaze, weighted);
            }
            break;
        }
        case 2:
        {
            if (!(*mazeLoaded))
            {
                printf("--> Once harita yukleyin veya uretin!\n");
                break;
            }
            int op, r, c;
            printf("Islem secin (1: Engel Ekle, 2: Engel Kaldir, 3: Zemin Maliyeti Degistir): ");
            if (!fgets(input, sizeof(input), stdin))
                break;
            op = atoi(input);

            printf("Koordinat girin (satir sutun, orn: 3 4): ");
            if (!fgets(input, sizeof(input), stdin))
                break;
            if (sscanf(input, "%d %d", &r, &c) != 2)
            {
                printf("--> Gecersiz koordinat formati!\n");
                break;
            }

            if (op == 1)
            {
                int res = addDynamicObstacle(currentMaze, r, c);
                if (res == 1)
                    printf("--> (%d,%d) noktasina duvar eklendi.\n", r, c);
                else if (res == -1)
                    printf("--> Baslangic veya hedef noktasina engel konulamaz!\n");
                else
                    printf("--> Harita sinirlari disinda koordinat!\n");
            }
            else if (op == 2)
            {
                int res = removeDynamicObstacle(currentMaze, r, c);
                if (res == 1)
                    printf("--> (%d,%d) noktasindaki engel kaldirildi.\n", r, c);
                else
                    printf("--> Gecersiz islem veya sinir disi koordinat!\n");
            }
            else if (op == 3)
            {
                int cost;
                printf("Yeni zemin maliyeti (1-20): ");
                if (!fgets(input, sizeof(input), stdin))
                    break;
                cost = atoi(input);
                int res = setCellTerrainCost(currentMaze, r, c, cost);
                if (res == 1)
                    printf("--> (%d,%d) maliyeti %d olarak guncellendi.\n", r, c, cost);
                else
                    printf("--> Duvar uzerine maliyet atanamaz veya gecersiz deger!\n");
            }
            break;
        }
        case 3:
            if (!(*mazeLoaded))
            {
                printf("--> Once harita yukleyin veya uretin!\n");
            }
            else
            {
                printMaze(currentMaze, 1);
            }
            break;

        case 4:
        {
            if (!(*mazeLoaded))
            {
                printf("--> Once harita yukleyin veya uretin!\n");
                break;
            }
            clearSolutionPath(currentMaze);
            PathResult res = solveMazeBFS(currentMaze);
            if (res.found)
            {
                applyPathToMaze(currentMaze, &res);
                if (currentMaze->rows <= 40 && currentMaze->cols <= 40)
                {
                    printMaze(currentMaze, 0);
                }
                printf("\n[BFS Sonucu] Adim: %d | Toplam Maliyet: %d | Kesfedilen Dugum: %d | Sure: %.3f ms\n",
                       res.steps, res.totalCost, res.visitedCount, res.elapsedMs);
                saveScoreToCSV(scoreCsvPath, playerName, "BFS", res.steps, res.elapsedMs);
                exportScoreToJSON("data/skorlar.json", playerName, "BFS", res.steps, res.elapsedMs);
            }
            else
            {
                printf("\n[BFS Sonucu] Hedefe ulasan bir yol bulunamadi!\n");
            }
            break;
        }
        case 5:
        {
            if (!(*mazeLoaded))
            {
                printf("--> Once harita yukleyin veya uretin!\n");
                break;
            }
            clearSolutionPath(currentMaze);
            PathResult res = solveMazeAStar(currentMaze);
            if (res.found)
            {
                applyPathToMaze(currentMaze, &res);
                if (currentMaze->rows <= 40 && currentMaze->cols <= 40)
                {
                    printMaze(currentMaze, 1);
                }
                printf("\n[A* Sonucu] Adim: %d | Toplam Maliyet: %d | Kesfedilen Dugum: %d | Sure: %.3f ms\n",
                       res.steps, res.totalCost, res.visitedCount, res.elapsedMs);
                saveScoreToCSV(scoreCsvPath, playerName, "A*", res.steps, res.elapsedMs);
                exportScoreToJSON("data/skorlar.json", playerName, "A*", res.steps, res.elapsedMs);
            }
            else
            {
                printf("\n[A* Sonucu] Hedefe ulasan bir yol bulunamadi!\n");
            }
            break;
        }
        case 6:
        {
            if (!(*mazeLoaded))
            {
                printf("--> Once harita yukleyin veya uretin!\n");
                break;
            }
            clearSolutionPath(currentMaze);
            PathResult bfs = solveMazeBFS(currentMaze);
            PathResult astar = solveMazeAStar(currentMaze);

            printf("\n==============================================================\n");
            printf("                BFS vs A* KARSILASTIRMA RAPORU                \n");
            printf("==============================================================\n");
            printf("%-12s | %-8s | %-10s | %-14s | %-10s\n", "Algoritma", "Adim", "Maliyet", "Kesfedilen", "Sure (ms)");
            printf("--------------------------------------------------------------\n");
            if (bfs.found)
            {
                printf("%-12s | %-8d | %-10d | %-14d | %-10.3f\n",
                       "BFS (Queue)", bfs.steps, bfs.totalCost, bfs.visitedCount, bfs.elapsedMs);
            }
            else
            {
                printf("%-12s | Yol bulunamadi\n", "BFS (Queue)");
            }
            if (astar.found)
            {
                printf("%-12s | %-8d | %-10d | %-14d | %-10.3f\n",
                       "A* (Heap)", astar.steps, astar.totalCost, astar.visitedCount, astar.elapsedMs);
            }
            else
            {
                printf("%-12s | Yol bulunamadi\n", "A* (Heap)");
            }
            printf("==============================================================\n");
            break;
        }
        case 7:
            runPerformanceBenchmark();
            break;

        default:
            printf("--> Gecersiz secim!\n");
            break;
        }
    }
}

void runConsoleMenu(void)
{
    Maze currentMaze;
    int mazeLoaded = 0;
    char playerName[50];
    char input[128];

    const char *defaultMapPath = "data/ornek_harita.csv";
    const char *scoreCsvPath = "data/skorlar.csv";

    printf("Oyuncu adinizi girin: ");
    if (fgets(playerName, sizeof(playerName), stdin))
    {
        playerName[strcspn(playerName, "\r\n")] = 0;
    }
    if (strlen(playerName) == 0)
    {
        strcpy(playerName, "Oyuncu1");
    }

    while (1)
    {
        printMenu(playerName, mazeLoaded);

        if (!fgets(input, sizeof(input), stdin))
            break;
        int choice = atoi(input);

        switch (choice)
        {
        case 1:
        {
            char path[128];
            printf("Dosya yolu girin (Varsayilan '%s' icin Enter'a basin): ", defaultMapPath);
            if (fgets(path, sizeof(path), stdin))
            {
                path[strcspn(path, "\r\n")] = 0;
            }
            if (strlen(path) == 0)
            {
                strcpy(path, defaultMapPath);
            }

            if (loadMazeFromCSV(path, &currentMaze))
            {
                mazeLoaded = 1;
                printf("--> Harita basariyla yuklendi! (%dx%d)\n", currentMaze.rows, currentMaze.cols);
            }
            break;
        }
        case 2:
            if (!mazeLoaded)
            {
                printf("--> Once 1. secenekten veya 6. menuden bir harita yukleyin/uretin!\n");
            }
            else
            {
                clearSolutionPath(&currentMaze);
                printMaze(&currentMaze, 1);
            }
            break;

        case 3:
            if (!mazeLoaded)
            {
                printf("--> Once 1. secenekten veya 6. menuden bir harita yukleyin/uretin!\n");
            }
            else
            {
                clearSolutionPath(&currentMaze);
                playManualMode(&currentMaze, playerName, scoreCsvPath);
            }
            break;

        case 4:
        {
            if (!mazeLoaded)
            {
                printf("--> Kaydedilecek yuklu bir harita yok!\n");
                break;
            }
            char outPath[128];
            printf("Kaydedilecek dosya adi (orn: data/yedek_harita.csv): ");
            if (fgets(outPath, sizeof(outPath), stdin))
            {
                outPath[strcspn(outPath, "\r\n")] = 0;
            }
            if (strlen(outPath) > 0 && saveMazeToCSV(outPath, &currentMaze))
            {
                printf("--> Harita '%s' konumuna kaydedildi.\n", outPath);
            }
            break;
        }
        case 5:
            printScoresFromCSV(scoreCsvPath);
            break;

        case 6:
            handleGraphModuleMenu(&currentMaze, &mazeLoaded, playerName, scoreCsvPath);
            break;

        case 7:
            handleAlgoModuleMenu(scoreCsvPath);
            break;

        case 8:
            printf("--> 2D gorsel oyun penceresi aciliyor...\n");
            runMazeGUI();
            break;

        case 0:
            printf("Programdan cikiliyor. Iyi calismalar!\n");
            return;

        default:
            printf("--> Gecersiz secim! Lutfen 0-8 arasi bir sayi girin.\n");
            break;
        }
    }
}

int main(void)
{
    srand((unsigned int)time(NULL));
    runMazeGUI();
    return 0;
}
