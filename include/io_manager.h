#ifndef IO_MANAGER_H
#define IO_MANAGER_H

#include "maze_graph.h"

#define MAX_STACK 1000

// Oyuncunun manuel hamlelerini geri/ileri almak için Stack (Yığın) yapısı
typedef struct {
    Point items[MAX_STACK];
    int top;
} MoveStack;

// --- Stack (Undo / Redo) Operasyonları ---
void initStack(MoveStack* s);
int isStackEmpty(const MoveStack* s);
int isStackFull(const MoveStack* s);
int pushMove(MoveStack* s, Point p);
Point popMove(MoveStack* s);
Point peekMove(const MoveStack* s);
void clearStack(MoveStack* s);

// --- Dosya Giriş / Çıkış (CSV & JSON) Operasyonları ---
int loadMazeFromCSV(const char* filename, Maze* maze);
int saveMazeToCSV(const char* filename, const Maze* maze);
int saveScoreToCSV(const char* filename, const char* playerName, const char* algorithm, int steps, double timeMs);
int exportScoreToJSON(const char* filename, const char* playerName, const char* algorithm, int steps, double timeMs);
void printScoresFromCSV(const char* filename);

// --- Manuel Oyun Modu (WASD + Undo/Redo Döngüsü) ---
int playManualMode(Maze* maze, const char* playerName, const char* scoreFile);

#endif