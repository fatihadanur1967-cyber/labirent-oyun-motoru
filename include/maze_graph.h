#ifndef MAZE_GRAPH_H
#define MAZE_GRAPH_H

#define MAX_SIZE 105

// 0: Yol, 1: Duvar, 2: Başlangıç, 3: Hedef, 4: Çözüm Rotası
typedef struct {
    int rows;
    int cols;
    int grid[MAX_SIZE][MAX_SIZE];
    int costs[MAX_SIZE][MAX_SIZE];
    int startRow, startCol;
    int endRow, endCol;
} Maze;

typedef struct {
    int row;
    int col;
} Point;

// --- Union-Find (Kruskal Labirent Üretimi İçin) ---
typedef struct {
    int parent[MAX_SIZE * MAX_SIZE];
    int rank[MAX_SIZE * MAX_SIZE];
} DisjointSet;

// --- Queue (BFS İçin) ---
typedef struct {
    Point data[MAX_SIZE * MAX_SIZE];
    int front;
    int rear;
    int size;
} PointQueue;

// --- Min-Heap (A* Öncelik Kuyruğu İçin) ---
typedef struct {
    int row;
    int col;
    int gCost;
    int fCost;
} HeapNode;

typedef struct {
    HeapNode data[MAX_SIZE * MAX_SIZE];
    int size;
} MinHeap;

// --- Yol Bulma Sonuç Yapısı ---
typedef struct {
    int found;                         // 1: Yol bulundu, 0: Yol yok
    int steps;                         // Toplam adım sayısı
    int totalCost;                     // Toplam zemin maliyeti
    int visitedCount;                  // Keşfedilen düğüm sayısı
    double elapsedMs;                  // Çalışma süresi (ms)
    Point path[MAX_SIZE * MAX_SIZE];   // Başlangıçtan hedefe koordinat dizisi
    int pathLength;
} PathResult;

// --- Labirent Üretimi (Kruskal + Union-Find) ---
void generateMazeKruskal(Maze* maze, int rows, int cols, int weightedTerrain);
void assignRandomTerrainCosts(Maze* maze, int mudPercent, int maxMudCost);

// --- Dinamik Engel & Görselleştirme ---
int addDynamicObstacle(Maze* maze, int row, int col);
int removeDynamicObstacle(Maze* maze, int row, int col);
int setCellTerrainCost(Maze* maze, int row, int col, int cost);
void clearSolutionPath(Maze* maze);
void applyPathToMaze(Maze* maze, const PathResult* result);
void printMaze(const Maze* maze, int showCosts);

// --- Yol Bulma Algoritmaları (BFS & A*) ---
PathResult solveMazeBFS(const Maze* maze);
PathResult solveMazeAStar(const Maze* maze);

// --- Performans Hız Testleri (20x20, 50x50, 100x100) ---
void runPerformanceBenchmark(void);

#endif
