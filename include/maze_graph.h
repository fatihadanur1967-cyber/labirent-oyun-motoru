#ifndef MAZE_GRAPH_H
#define MAZE_GRAPH_H

#define MAX_SIZE 100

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

#endif