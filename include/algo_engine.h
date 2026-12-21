#ifndef ALGO_ENGINE_H
#define ALGO_ENGINE_H

#include "maze_graph.h"

#define MAX_SCORES 1024
#define NAME_LEN 64
#define ALGO_LEN 32
#define ALPHABET_SIZE 128

typedef struct {
    int id;
    char playerName[NAME_LEN];
    char algorithm[ALGO_LEN];
    int steps;
    double timeMs;
} ScoreRecord;

// --- AVL Agaci (Adim Sayisina Gore Dengeli Arama Agaci) ---
typedef struct AVLNode {
    ScoreRecord data;
    int height;
    struct AVLNode* left;
    struct AVLNode* right;
} AVLNode;

// --- Trie (Oyuncu Adi Prefix Arama Icin) ---
typedef struct TrieNode {
    struct TrieNode* children[ALPHABET_SIZE];
    int isEndOfWord;
    int matchCount;
} TrieNode;

// --- Skor Yukleme & Yardimcilar ---
int loadScoresFromCSV(const char* filename, ScoreRecord* arr, int maxCount);
void printScoreArray(const ScoreRecord* arr, int count, const char* title);

// --- AVL Operasyonlari ---
AVLNode* insertAVL(AVLNode* root, ScoreRecord rec);
AVLNode* searchAVLBySteps(AVLNode* root, int steps);
AVLNode* deleteAVLById(AVLNode* root, int id);                    // Yalniz ID bilinirken: O(n)
AVLNode* deleteAVLByKey(AVLNode* root, int steps, int id);       // (steps, id) anahtariyla: O(log n)
void printAVLInOrder(const AVLNode* root);
void freeAVLTree(AVLNode* root);

// --- Trie Operasyonlari ---
TrieNode* createTrieNode(void);
void insertTrie(TrieNode* root, const char* key);
int searchTriePrefix(const TrieNode* root, const char* prefix);
void freeTrie(TrieNode* root);

// --- Siralama (Merge Sort & Quick Sort) ve Binary Search ---
void mergeSortScores(ScoreRecord* arr, int left, int right, int sortByTime);
void quickSortScores(ScoreRecord* arr, int low, int high, int sortByTime);
int binarySearchBySteps(const ScoreRecord* sortedAscBySteps, int count, int targetSteps);

// --- Karmasiklik Analizi Tablosu & Menu ---
// Her ana operasyon icin zaman (en iyi / ortalama / en kotu) ve uzay karmasikligi
typedef struct {
    const char* structure;  // Veri yapisi / algoritma
    const char* operation;  // Operasyon (insert, search, delete, push, pop, enqueue, dequeue...)
    const char* best;
    const char* average;
    const char* worst;
    const char* space;      // Operasyonun ek bellek ihtiyaci
} ComplexityRow;

int getComplexityRowCount(void);
const ComplexityRow* getComplexityRow(int index);
int exportComplexityTableToCSV(const char* filename);
void printComplexityTable(void);
void handleAlgoModuleMenu(const char* scoreCsvPath);

#endif