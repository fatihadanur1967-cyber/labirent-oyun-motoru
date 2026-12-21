#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <limits.h>
#include "../include/maze_graph.h"

// ==========================================
// 1. UNION-FIND (DISJOINT SET) OPERASYONLARI
// ==========================================

static void initDSU(DisjointSet* dsu, int n) {
    for (int i = 0; i < n; i++) {
        dsu->parent[i] = i;
        dsu->rank[i] = 0;
    }
}

static int findDSU(DisjointSet* dsu, int x) {
    if (dsu->parent[x] != x) {
        dsu->parent[x] = findDSU(dsu, dsu->parent[x]); // Path compression
    }
    return dsu->parent[x];
}

static int unionDSU(DisjointSet* dsu, int x, int y) {
    int rootX = findDSU(dsu, x);
    int rootY = findDSU(dsu, y);
    if (rootX == rootY) return 0;

    if (dsu->rank[rootX] < dsu->rank[rootY]) {
        dsu->parent[rootX] = rootY;
    } else if (dsu->rank[rootX] > dsu->rank[rootY]) {
        dsu->parent[rootY] = rootX;
    } else {
        dsu->parent[rootY] = rootX;
        dsu->rank[rootX]++;
    }
    return 1;
}

// ==========================================
// 2. QUEUE (KUYRUK - BFS İÇİN) OPERASYONLARI
// ==========================================

static void initQueue(PointQueue* q) {
    q->front = 0;
    q->rear = -1;
    q->size = 0;
}

static int isQueueEmpty(const PointQueue* q) {
    return q->size == 0;
}

static int enqueue(PointQueue* q, Point p) {
    if (q->size >= MAX_SIZE * MAX_SIZE) return 0;
    q->rear = (q->rear + 1) % (MAX_SIZE * MAX_SIZE);
    q->data[q->rear] = p;
    q->size++;
    return 1;
}

static Point dequeue(PointQueue* q) {
    Point invalid = {-1, -1};
    if (isQueueEmpty(q)) return invalid;
    Point item = q->data[q->front];
    q->front = (q->front + 1) % (MAX_SIZE * MAX_SIZE);
    q->size--;
    return item;
}

// ==========================================
// 3. MIN-HEAP (ÖNCELİK KUYRUĞU - A* İÇİN)
// ==========================================

static void initMinHeap(MinHeap* h) {
    h->size = 0;
}

static int isMinHeapEmpty(const MinHeap* h) {
    return h->size == 0;
}

static void swapHeapNodes(HeapNode* a, HeapNode* b) {
    HeapNode temp = *a;
    *a = *b;
    *b = temp;
}

static int pushMinHeap(MinHeap* h, HeapNode node) {
    if (h->size >= MAX_SIZE * MAX_SIZE) return 0;
    int idx = h->size++;
    h->data[idx] = node;

    while (idx > 0) {
        int parent = (idx - 1) / 2;
        if (h->data[idx].fCost < h->data[parent].fCost ||
           (h->data[idx].fCost == h->data[parent].fCost && h->data[idx].gCost > h->data[parent].gCost)) {
            swapHeapNodes(&h->data[idx], &h->data[parent]);
            idx = parent;
        } else {
            break;
        }
    }
    return 1;
}

static HeapNode popMinHeap(MinHeap* h) {
    HeapNode invalid = {-1, -1, INT_MAX, INT_MAX};
    if (isMinHeapEmpty(h)) return invalid;

    HeapNode root = h->data[0];
    h->data[0] = h->data[--(h->size)];

    int idx = 0;
    while (1) {
        int left = 2 * idx + 1;
        int right = 2 * idx + 2;
        int smallest = idx;

        if (left < h->size && h->data[left].fCost < h->data[smallest].fCost) {
            smallest = left;
        }
        if (right < h->size && h->data[right].fCost < h->data[smallest].fCost) {
            smallest = right;
        }
        if (smallest != idx) {
            swapHeapNodes(&h->data[idx], &h->data[smallest]);
            idx = smallest;
        } else {
            break;
        }
    }
    return root;
}

// ==========================================
// 4. RASTGELE LABİRENT ÜRETİMİ (KRUSKAL)
// ==========================================

typedef struct {
    int r1, c1; // 1. oda koordinatı
    int r2, c2; // 2. oda koordinatı
    int wr, wc; // Aradaki duvar koordinatı
} MazeEdge;

void assignRandomTerrainCosts(Maze* maze, int mudPercent, int maxMudCost) {
    if (maxMudCost < 2) maxMudCost = 5;
    for (int i = 0; i < maze->rows; i++) {
        for (int j = 0; j < maze->cols; j++) {
            if (maze->grid[i][j] == 1) {
                maze->costs[i][j] = 9999;
            } else if (maze->grid[i][j] == 2 || maze->grid[i][j] == 3) {
                maze->costs[i][j] = 1;
            } else {
                if ((rand() % 100) < mudPercent) {
                    maze->costs[i][j] = 2 + (rand() % (maxMudCost - 1));
                } else {
                    maze->costs[i][j] = 1;
                }
            }
        }
    }
}

void generateMazeKruskal(Maze* maze, int rows, int cols, int weightedTerrain) {
    if (rows < 5) rows = 5;
    if (cols < 5) cols = 5;
    if (rows > MAX_SIZE) rows = MAX_SIZE;
    if (cols > MAX_SIZE) cols = MAX_SIZE;

    maze->rows = rows;
    maze->cols = cols;

    // Tüm haritayı başlangıçta duvar (1) yap
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            maze->grid[i][j] = 1;
            maze->costs[i][j] = 9999;
        }
    }

    // Çift indeksli hücreler (0, 2, 4, ...) düğüm (oda) kabul edilir
    int roomRows = (rows + 1) / 2;
    int roomCols = (cols + 1) / 2;
    int totalRooms = roomRows * roomCols;

    DisjointSet* dsu = (DisjointSet*)malloc(sizeof(DisjointSet));
    MazeEdge* edges = (MazeEdge*)malloc(sizeof(MazeEdge) * totalRooms * 2);
    if (!dsu || !edges) {
        free(dsu);
        free(edges);
        return;
    }

    initDSU(dsu, totalRooms);

    int edgeCount = 0;
    for (int rr = 0; rr < roomRows; rr++) {
        for (int cc = 0; cc < roomCols; cc++) {
            int r = rr * 2;
            int c = cc * 2;
            maze->grid[r][c] = 0;
            maze->costs[r][c] = 1;

            // Sağ komşu oda ile kenar
            if (cc + 1 < roomCols) {
                edges[edgeCount++] = (MazeEdge){r, c, r, c + 2, r, c + 1};
            }
            // Alt komşu oda ile kenar
            if (rr + 1 < roomRows) {
                edges[edgeCount++] = (MazeEdge){r, c, r + 2, c, r + 1, c};
            }
        }
    }

    // Kenarları Fisher-Yates ile rastgele karıştır
    for (int i = edgeCount - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        MazeEdge tmp = edges[i];
        edges[i] = edges[j];
        edges[j] = tmp;
    }

    // Kruskal Algoritması: Döngü oluşturmayan duvarları yık
    for (int i = 0; i < edgeCount; i++) {
        int id1 = (edges[i].r1 / 2) * roomCols + (edges[i].c1 / 2);
        int id2 = (edges[i].r2 / 2) * roomCols + (edges[i].c2 / 2);

        if (unionDSU(dsu, id1, id2)) {
            maze->grid[edges[i].wr][edges[i].wc] = 0;
            maze->costs[edges[i].wr][edges[i].wc] = 1;
        }
    }

    // Başlangıç ve Hedef koordinatlarını yerleştir
    maze->startRow = 0;
    maze->startCol = 0;
    maze->endRow = rows - 1;
    maze->endCol = cols - 1;

    // Boyut çift sayı ise (örn. 20x20, 100x100) sağ-alt köşenin erişilebilirliğini garantile
    if ((rows - 1) % 2 == 1 && (cols - 1) % 2 == 1) {
        maze->grid[rows - 2][cols - 1] = 0;
        maze->costs[rows - 2][cols - 1] = 1;
    }

    maze->grid[maze->startRow][maze->startCol] = 2;
    maze->costs[maze->startRow][maze->startCol] = 1;
    maze->grid[maze->endRow][maze->endCol] = 3;
    maze->costs[maze->endRow][maze->endCol] = 1;

    if (weightedTerrain) {
        assignRandomTerrainCosts(maze, 30, 7); // %30 ihtimalle 2..7 arası zorlu zemin
    }

    free(dsu);
    free(edges);
}

// ==========================================
// 5. DİNAMİK ENGEL & KONSOL GÖRSELLEŞTİRME
// ==========================================

void clearSolutionPath(Maze* maze) {
    for (int i = 0; i < maze->rows; i++) {
        for (int j = 0; j < maze->cols; j++) {
            if (maze->grid[i][j] == 4) {
                maze->grid[i][j] = 0;
            }
        }
    }
}

void applyPathToMaze(Maze* maze, const PathResult* result) {
    clearSolutionPath(maze);
    if (!result || !result->found) return;

    for (int i = 0; i < result->pathLength; i++) {
        int r = result->path[i].row;
        int c = result->path[i].col;
        if (maze->grid[r][c] == 0) {
            maze->grid[r][c] = 4;
        }
    }
}

int addDynamicObstacle(Maze* maze, int row, int col) {
    if (row < 0 || row >= maze->rows || col < 0 || col >= maze->cols) {
        return 0; // Sınır dışı
    }
    if (maze->grid[row][col] == 2 || maze->grid[row][col] == 3) {
        return -1; // Başlangıç veya hedef kapatılamaz
    }
    clearSolutionPath(maze);
    maze->grid[row][col] = 1;
    maze->costs[row][col] = 9999;
    return 1;
}

int removeDynamicObstacle(Maze* maze, int row, int col) {
    if (row < 0 || row >= maze->rows || col < 0 || col >= maze->cols) {
        return 0; // Sınır dışı
    }
    if (maze->grid[row][col] == 2 || maze->grid[row][col] == 3) {
        return -1;
    }
    clearSolutionPath(maze);
    maze->grid[row][col] = 0;
    maze->costs[row][col] = 1;
    return 1;
}

int setCellTerrainCost(Maze* maze, int row, int col, int cost) {
    if (row < 0 || row >= maze->rows || col < 0 || col >= maze->cols) {
        return 0;
    }
    if (maze->grid[row][col] == 1 || cost < 1) {
        return -1;
    }
    maze->costs[row][col] = cost;
    return 1;
}

void printMaze(const Maze* maze, int showCosts) {
    printf("\nHarita (%dx%d) | Baslangic: (%d,%d) -> Hedef: (%d,%d)\n",
           maze->rows, maze->cols, maze->startRow, maze->startCol, maze->endRow, maze->endCol);
    printf("Semboller: [S] Baslangic  [E] Hedef  [#] Duvar  [*] Rota  [~] Zorlu Zemin  [.] Yol\n\n");

    // Küçük haritalarda sütun numaralarını yazdır
    if (maze->cols <= 40) {
        printf("    ");
        for (int j = 0; j < maze->cols; j++) {
            printf("%2d", j % 100);
        }
        printf("\n");
    }

    for (int i = 0; i < maze->rows; i++) {
        if (maze->cols <= 40) {
            printf("%2d: ", i);
        }
        for (int j = 0; j < maze->cols; j++) {
            int cell = maze->grid[i][j];
            if (cell == 2) {
                printf(" S");
            } else if (cell == 3) {
                printf(" E");
            } else if (cell == 1) {
                printf(" #");
            } else if (cell == 4) {
                printf(" *");
            } else if (showCosts && maze->costs[i][j] > 1) {
                if (maze->costs[i][j] <= 9) {
                    printf(" %d", maze->costs[i][j]);
                } else {
                    printf(" ~");
                }
            } else if (maze->costs[i][j] > 1) {
                printf(" ~");
            } else {
                printf(" .");
            }
        }
        printf("\n");
    }
}

// ==========================================
// 6. YOL BULMA ALGORİTMALARI (BFS & A*)
// ==========================================

static void reconstructPath(const Maze* maze, Point parent[MAX_SIZE][MAX_SIZE], PathResult* res) {
    Point temp[MAX_SIZE * MAX_SIZE];
    int count = 0;
    int currR = maze->endRow;
    int currC = maze->endCol;

    while (currR != -1 && currC != -1) {
        temp[count++] = (Point){currR, currC};
        if (currR == maze->startRow && currC == maze->startCol) break;
        Point p = parent[currR][currC];
        currR = p.row;
        currC = p.col;
    }

    res->found = 1;
    res->pathLength = count;
    res->steps = count - 1;
    res->totalCost = 0;

    for (int i = 0; i < count; i++) {
        res->path[i] = temp[count - 1 - i];
        if (i > 0) {
            int stepCost = maze->costs[res->path[i].row][res->path[i].col];
            res->totalCost += (stepCost > 0 ? stepCost : 1);
        }
    }
}

PathResult solveMazeBFS(const Maze* maze) {
    PathResult res;
    memset(&res, 0, sizeof(PathResult));

    int (*visited)[MAX_SIZE] = calloc(MAX_SIZE, sizeof(*visited));
    Point (*parent)[MAX_SIZE] = malloc(sizeof(Point[MAX_SIZE][MAX_SIZE]));
    PointQueue* q = (PointQueue*)malloc(sizeof(PointQueue));

    if (!visited || !parent || !q) {
        free(visited);
        free(parent);
        free(q);
        return res;
    }

    for (int i = 0; i < maze->rows; i++) {
        for (int j = 0; j < maze->cols; j++) {
            parent[i][j] = (Point){-1, -1};
        }
    }

    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    clock_t tStart = clock();

    initQueue(q);
    Point start = {maze->startRow, maze->startCol};
    enqueue(q, start);
    visited[start.row][start.col] = 1;

    while (!isQueueEmpty(q)) {
        Point curr = dequeue(q);
        res.visitedCount++;

        if (curr.row == maze->endRow && curr.col == maze->endCol) {
            reconstructPath(maze, parent, &res);
            break;
        }

        for (int d = 0; d < 4; d++) {
            int nr = curr.row + dr[d];
            int nc = curr.col + dc[d];

            if (nr >= 0 && nr < maze->rows && nc >= 0 && nc < maze->cols &&
                !visited[nr][nc] && maze->grid[nr][nc] != 1) {
                visited[nr][nc] = 1;
                parent[nr][nc] = curr;
                enqueue(q, (Point){nr, nc});
            }
        }
    }

    clock_t tEnd = clock();
    res.elapsedMs = ((double)(tEnd - tStart) / CLOCKS_PER_SEC) * 1000.0;

    free(visited);
    free(parent);
    free(q);
    return res;
}

static int manhattanHeuristic(int r1, int c1, int r2, int c2) {
    return abs(r1 - r2) + abs(c1 - c2);
}

PathResult solveMazeAStar(const Maze* maze) {
    PathResult res;
    memset(&res, 0, sizeof(PathResult));

    int (*gScore)[MAX_SIZE] = malloc(sizeof(int[MAX_SIZE][MAX_SIZE]));
    int (*closed)[MAX_SIZE] = calloc(MAX_SIZE, sizeof(*closed));
    Point (*parent)[MAX_SIZE] = malloc(sizeof(Point[MAX_SIZE][MAX_SIZE]));
    MinHeap* openSet = (MinHeap*)malloc(sizeof(MinHeap));

    if (!gScore || !closed || !parent || !openSet) {
        free(gScore);
        free(closed);
        free(parent);
        free(openSet);
        return res;
    }

    for (int i = 0; i < maze->rows; i++) {
        for (int j = 0; j < maze->cols; j++) {
            gScore[i][j] = INT_MAX;
            parent[i][j] = (Point){-1, -1};
        }
    }

    const int dr[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    clock_t tStart = clock();

    initMinHeap(openSet);
    int sr = maze->startRow, sc = maze->startCol;
    gScore[sr][sc] = 0;
    int hStart = manhattanHeuristic(sr, sc, maze->endRow, maze->endCol);
    pushMinHeap(openSet, (HeapNode){sr, sc, 0, hStart});

    while (!isMinHeapEmpty(openSet)) {
        HeapNode curr = popMinHeap(openSet);

        if (closed[curr.row][curr.col]) continue;
        closed[curr.row][curr.col] = 1;
        res.visitedCount++;

        if (curr.row == maze->endRow && curr.col == maze->endCol) {
            reconstructPath(maze, parent, &res);
            break;
        }

        for (int d = 0; d < 4; d++) {
            int nr = curr.row + dr[d];
            int nc = curr.col + dc[d];

            if (nr < 0 || nr >= maze->rows || nc < 0 || nc >= maze->cols) continue;
            if (maze->grid[nr][nc] == 1 || closed[nr][nc]) continue;

            int stepCost = (maze->costs[nr][nc] > 0) ? maze->costs[nr][nc] : 1;
            int tentativeG = gScore[curr.row][curr.col] + stepCost;

            if (tentativeG < gScore[nr][nc]) {
                gScore[nr][nc] = tentativeG;
                parent[nr][nc] = (Point){curr.row, curr.col};
                int f = tentativeG + manhattanHeuristic(nr, nc, maze->endRow, maze->endCol);
                pushMinHeap(openSet, (HeapNode){nr, nc, tentativeG, f});
            }
        }
    }

    clock_t tEnd = clock();
    res.elapsedMs = ((double)(tEnd - tStart) / CLOCKS_PER_SEC) * 1000.0;

    free(gScore);
    free(closed);
    free(parent);
    free(openSet);
    return res;
}

// ==========================================
// 7. ALGORİTMA HIZ TESTLERİ (BENCHMARK)
// ==========================================

void runPerformanceBenchmark(void) {
    const int sizes[] = {20, 50, 100};
    const int numSizes = 3;
    const int trials = 10; // Ölçüm hassasiyeti için her boyutta 10 farklı harita ortalaması

    Maze* benchMaze = (Maze*)malloc(sizeof(Maze));
    if (!benchMaze) return;

    printf("\n======================================================================================\n");
    printf("        PERFORMANS BENCHMARK TESTI (Her boyut icin %d rastgele harita ortalamasi)      \n", trials);
    printf("======================================================================================\n");
    printf("%-10s | %-12s | %-10s | %-9s | %-9s | %-10s | %-9s | %-9s\n",
           "Boyut", "Kruskal(ms)", "BFS (ms)", "BFS Adim", "BFS Mal.", "A* (ms)", "A* Adim", "A* Mal.");
    printf("--------------------------------------------------------------------------------------\n");

    for (int s = 0; s < numSizes; s++) {
        int dim = sizes[s];
        double totalGenMs = 0.0;
        double totalBfsMs = 0.0, totalAstarMs = 0.0;
        double totalBfsSteps = 0.0, totalAstarSteps = 0.0;
        double totalBfsCost = 0.0, totalAstarCost = 0.0;

        for (int t = 0; t < trials; t++) {
            clock_t gStart = clock();
            generateMazeKruskal(benchMaze, dim, dim, 1);
            clock_t gEnd = clock();
            totalGenMs += ((double)(gEnd - gStart) / CLOCKS_PER_SEC) * 1000.0;

            PathResult bfsRes = solveMazeBFS(benchMaze);
            PathResult astarRes = solveMazeAStar(benchMaze);

            totalBfsMs += bfsRes.elapsedMs;
            totalBfsSteps += bfsRes.steps;
            totalBfsCost += bfsRes.totalCost;

            totalAstarMs += astarRes.elapsedMs;
            totalAstarSteps += astarRes.steps;
            totalAstarCost += astarRes.totalCost;
        }

        char sizeLabel[16];
        snprintf(sizeLabel, sizeof(sizeLabel), "%dx%d", dim, dim);

        printf("%-10s | %-12.3f | %-10.3f | %-9.1f | %-9.1f | %-10.3f | %-9.1f | %-9.1f\n",
               sizeLabel,
               totalGenMs / trials,
               totalBfsMs / trials,
               totalBfsSteps / trials,
               totalBfsCost / trials,
               totalAstarMs / trials,
               totalAstarSteps / trials,
               totalAstarCost / trials);
    }

    printf("======================================================================================\n");
    printf("* Not: Maliyetli zeminlerde BFS en az adimi secerken, A* en dusuk toplam maliyeti bulur.\n");

    free(benchMaze);
}