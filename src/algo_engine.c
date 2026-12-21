#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "../include/algo_engine.h"

// ==========================================
// 1. SKOR VERILERINI CSV'DEN OKUMA
// ==========================================

int loadScoresFromCSV(const char* filename, ScoreRecord* arr, int maxCount) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        return 0;
    }

    char line[512];
    int lineNum = 0;
    int count = 0;

    while (fgets(line, sizeof(line), file) && count < maxCount) {
        line[strcspn(line, "\r\n")] = 0;
        if (strlen(line) == 0) continue;

        // Baslik satirini atla
        if (lineNum == 0 && strncmp(line, "Oyuncu,", 7) == 0) {
            lineNum++;
            continue;
        }
        lineNum++;

        char* pName = strtok(line, ",");
        char* pAlgo = strtok(NULL, ",");
        char* pSteps = strtok(NULL, ",");
        char* pTime = strtok(NULL, ",");

        if (pName && pAlgo && pSteps && pTime) {
            ScoreRecord rec;
            memset(&rec, 0, sizeof(ScoreRecord));
            rec.id = count + 1;
            snprintf(rec.playerName, NAME_LEN, "%s", pName);
            snprintf(rec.algorithm, ALGO_LEN, "%s", pAlgo);
            rec.steps = atoi(pSteps);
            rec.timeMs = atof(pTime);
            arr[count++] = rec;
        }
    }

    fclose(file);
    return count;
}

void printScoreArray(const ScoreRecord* arr, int count, const char* title) {
    printf("\n------------------------------------------------------------\n");
    printf(" %s (Kayit Sayisi: %d)\n", title, count);
    printf("------------------------------------------------------------\n");
    if (count <= 0) {
        printf("Gosterilecek kayit bulunamadi.\n");
        return;
    }
    printf("%-4s | %-15s | %-10s | %-8s | %-10s\n", "ID", "Oyuncu", "Algoritma", "Adim", "Sure(ms)");
    printf("------------------------------------------------------------\n");
    for (int i = 0; i < count; i++) {
        printf("%-4d | %-15s | %-10s | %-8d | %-10.3f\n",
               arr[i].id, arr[i].playerName, arr[i].algorithm, arr[i].steps, arr[i].timeMs);
    }
    printf("------------------------------------------------------------\n");
}

// ==========================================
// 2. AVL TREE (DENGELI ARAMA AGACI)
// ==========================================

static int avlHeight(const AVLNode* n) {
    return n ? n->height : 0;
}

static int maxInt(int a, int b) {
    return (a > b) ? a : b;
}

static int getBalance(const AVLNode* n) {
    return n ? (avlHeight(n->left) - avlHeight(n->right)) : 0;
}

static AVLNode* createAVLNode(ScoreRecord rec) {
    AVLNode* node = (AVLNode*)malloc(sizeof(AVLNode));
    if (!node) return NULL;
    node->data = rec;
    node->height = 1;
    node->left = NULL;
    node->right = NULL;
    return node;
}

static AVLNode* rotateRight(AVLNode* y) {
    AVLNode* x = y->left;
    AVLNode* t2 = x->right;

    x->right = y;
    y->left = t2;

    y->height = maxInt(avlHeight(y->left), avlHeight(y->right)) + 1;
    x->height = maxInt(avlHeight(x->left), avlHeight(x->right)) + 1;
    return x;
}

static AVLNode* rotateLeft(AVLNode* x) {
    AVLNode* y = x->right;
    AVLNode* t2 = y->left;

    y->left = x;
    x->right = t2;

    x->height = maxInt(avlHeight(x->left), avlHeight(x->right)) + 1;
    y->height = maxInt(avlHeight(y->left), avlHeight(y->right)) + 1;
    return y;
}

// Anahtar: steps (esitse id ile ayirarak ayni adim sayisina sahip kayitlari kaybetmez)
static int compareAVLKey(const ScoreRecord* a, const ScoreRecord* b) {
    if (a->steps != b->steps) {
        return (a->steps < b->steps) ? -1 : 1;
    }
    if (a->id != b->id) {
        return (a->id < b->id) ? -1 : 1;
    }
    return 0;
}

AVLNode* insertAVL(AVLNode* root, ScoreRecord rec) {
    if (!root) {
        return createAVLNode(rec);
    }

    int cmp = compareAVLKey(&rec, &root->data);
    if (cmp < 0) {
        root->left = insertAVL(root->left, rec);
    } else if (cmp > 0) {
        root->right = insertAVL(root->right, rec);
    } else {
        root->data = rec;
        return root;
    }

    root->height = 1 + maxInt(avlHeight(root->left), avlHeight(root->right));
    int balance = getBalance(root);

    // LL
    if (balance > 1 && compareAVLKey(&rec, &root->left->data) < 0) {
        return rotateRight(root);
    }
    // RR
    if (balance < -1 && compareAVLKey(&rec, &root->right->data) > 0) {
        return rotateLeft(root);
    }
    // LR
    if (balance > 1 && compareAVLKey(&rec, &root->left->data) > 0) {
        root->left = rotateLeft(root->left);
        return rotateRight(root);
    }
    // RL
    if (balance < -1 && compareAVLKey(&rec, &root->right->data) < 0) {
        root->right = rotateRight(root->right);
        return rotateLeft(root);
    }

    return root;
}

AVLNode* searchAVLBySteps(AVLNode* root, int steps) {
    AVLNode* curr = root;
    while (curr) {
        if (steps == curr->data.steps) {
            return curr;
        } else if (steps < curr->data.steps) {
            curr = curr->left;
        } else {
            curr = curr->right;
        }
    }
    return NULL;
}

static AVLNode* minValueNode(AVLNode* node) {
    AVLNode* curr = node;
    while (curr && curr->left) {
        curr = curr->left;
    }
    return curr;
}

AVLNode* deleteAVLById(AVLNode* root, int id) {
    if (!root) return NULL;

    // ID'ye gore silme icin her iki alt agaci kontrol et
    if (root->data.id == id) {
        if (!root->left || !root->right) {
            AVLNode* temp = root->left ? root->left : root->right;
            free(root);
            return temp;
        }
        AVLNode* successor = minValueNode(root->right);
        root->data = successor->data;
        root->right = deleteAVLById(root->right, successor->data.id);
    } else {
        root->left = deleteAVLById(root->left, id);
        root->right = deleteAVLById(root->right, id);
    }

    if (!root) return NULL;

    root->height = 1 + maxInt(avlHeight(root->left), avlHeight(root->right));
    int balance = getBalance(root);

    if (balance > 1 && getBalance(root->left) >= 0) {
        return rotateRight(root);
    }
    if (balance > 1 && getBalance(root->left) < 0) {
        root->left = rotateLeft(root->left);
        return rotateRight(root);
    }
    if (balance < -1 && getBalance(root->right) <= 0) {
        return rotateLeft(root);
    }
    if (balance < -1 && getBalance(root->right) > 0) {
        root->right = rotateRight(root->right);
        return rotateLeft(root);
    }

    return root;
}

// (steps, id) anahtariyla silme: tek yol izlenir -> O(log n)
AVLNode* deleteAVLByKey(AVLNode* root, int steps, int id) {
    if (!root) return NULL;

    ScoreRecord key;
    memset(&key, 0, sizeof(ScoreRecord));
    key.steps = steps;
    key.id = id;

    int cmp = compareAVLKey(&key, &root->data);
    if (cmp < 0) {
        root->left = deleteAVLByKey(root->left, steps, id);
    } else if (cmp > 0) {
        root->right = deleteAVLByKey(root->right, steps, id);
    } else {
        if (!root->left || !root->right) {
            AVLNode* temp = root->left ? root->left : root->right;
            free(root);
            return temp;
        }
        AVLNode* successor = minValueNode(root->right);
        root->data = successor->data;
        root->right = deleteAVLByKey(root->right, successor->data.steps, successor->data.id);
    }

    root->height = 1 + maxInt(avlHeight(root->left), avlHeight(root->right));
    int balance = getBalance(root);

    if (balance > 1 && getBalance(root->left) >= 0) {
        return rotateRight(root);
    }
    if (balance > 1 && getBalance(root->left) < 0) {
        root->left = rotateLeft(root->left);
        return rotateRight(root);
    }
    if (balance < -1 && getBalance(root->right) <= 0) {
        return rotateLeft(root);
    }
    if (balance < -1 && getBalance(root->right) > 0) {
        root->right = rotateRight(root->right);
        return rotateLeft(root);
    }
    return root;
}

void printAVLInOrder(const AVLNode* root) {
    if (!root) return;
    printAVLInOrder(root->left);
    printf("  [Adim: %4d | ID: %3d | Oyuncu: %-14s | Alg: %-8s | Sure: %.3f ms]\n",
           root->data.steps, root->data.id, root->data.playerName, root->data.algorithm, root->data.timeMs);
    printAVLInOrder(root->right);
}

void freeAVLTree(AVLNode* root) {
    if (!root) return;
    freeAVLTree(root->left);
    freeAVLTree(root->right);
    free(root);
}

// ==========================================
// 3. TRIE (PREFIX ARAMA YAPISI)
// ==========================================

TrieNode* createTrieNode(void) {
    TrieNode* node = (TrieNode*)calloc(1, sizeof(TrieNode));
    return node;
}

void insertTrie(TrieNode* root, const char* key) {
    if (!root || !key) return;
    TrieNode* curr = root;
    for (int i = 0; key[i] != '\0'; i++) {
        unsigned char ch = (unsigned char)tolower((unsigned char)key[i]);
        if (ch >= ALPHABET_SIZE) continue;
        if (!curr->children[ch]) {
            curr->children[ch] = createTrieNode();
            if (!curr->children[ch]) return;
        }
        curr = curr->children[ch];
        curr->matchCount++;
    }
    curr->isEndOfWord = 1;
}

int searchTriePrefix(const TrieNode* root, const char* prefix) {
    if (!root || !prefix || prefix[0] == '\0') return 0;
    const TrieNode* curr = root;
    for (int i = 0; prefix[i] != '\0'; i++) {
        unsigned char ch = (unsigned char)tolower((unsigned char)prefix[i]);
        if (ch >= ALPHABET_SIZE || !curr->children[ch]) {
            return 0;
        }
        curr = curr->children[ch];
    }
    return curr->matchCount;
}

void freeTrie(TrieNode* root) {
    if (!root) return;
    for (int i = 0; i < ALPHABET_SIZE; i++) {
        if (root->children[i]) {
            freeTrie(root->children[i]);
        }
    }
    free(root);
}

// ==========================================
// 4. MERGE SORT, QUICK SORT & BINARY SEARCH
// ==========================================

static int compareScore(const ScoreRecord* a, const ScoreRecord* b, int sortByTime) {
    if (sortByTime) {
        if (a->timeMs < b->timeMs) return -1;
        if (a->timeMs > b->timeMs) return 1;
        return (a->steps < b->steps) ? -1 : (a->steps > b->steps);
    }
    if (a->steps != b->steps) {
        return (a->steps < b->steps) ? -1 : 1;
    }
    if (a->timeMs < b->timeMs) return -1;
    if (a->timeMs > b->timeMs) return 1;
    return 0;
}

static void mergeArrays(ScoreRecord* arr, int left, int mid, int right, int sortByTime) {
    int n1 = mid - left + 1;
    int n2 = right - mid;

    ScoreRecord* L = (ScoreRecord*)malloc(sizeof(ScoreRecord) * (size_t)n1);
    ScoreRecord* R = (ScoreRecord*)malloc(sizeof(ScoreRecord) * (size_t)n2);
    if (!L || !R) {
        free(L);
        free(R);
        return;
    }

    for (int i = 0; i < n1; i++) L[i] = arr[left + i];
    for (int j = 0; j < n2; j++) R[j] = arr[mid + 1 + j];

    int i = 0, j = 0, k = left;
    while (i < n1 && j < n2) {
        if (compareScore(&L[i], &R[j], sortByTime) <= 0) {
            arr[k++] = L[i++];
        } else {
            arr[k++] = R[j++];
        }
    }
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];

    free(L);
    free(R);
}

void mergeSortScores(ScoreRecord* arr, int left, int right, int sortByTime) {
    if (!arr || left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortScores(arr, left, mid, sortByTime);
    mergeSortScores(arr, mid + 1, right, sortByTime);
    mergeArrays(arr, left, mid, right, sortByTime);
}

static int partitionScores(ScoreRecord* arr, int low, int high, int sortByTime) {
    ScoreRecord pivot = arr[high];
    int i = low - 1;
    for (int j = low; j < high; j++) {
        if (compareScore(&arr[j], &pivot, sortByTime) <= 0) {
            i++;
            ScoreRecord tmp = arr[i];
            arr[i] = arr[j];
            arr[j] = tmp;
        }
    }
    ScoreRecord tmp = arr[i + 1];
    arr[i + 1] = arr[high];
    arr[high] = tmp;
    return i + 1;
}

void quickSortScores(ScoreRecord* arr, int low, int high, int sortByTime) {
    if (!arr || low >= high) return;
    int pi = partitionScores(arr, low, high, sortByTime);
    quickSortScores(arr, low, pi - 1, sortByTime);
    quickSortScores(arr, pi + 1, high, sortByTime);
}

// Adim sayisina gore artan siralanmis dizide ikili arama
int binarySearchBySteps(const ScoreRecord* sortedAscBySteps, int count, int targetSteps) {
    int low = 0;
    int high = count - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (sortedAscBySteps[mid].steps == targetSteps) {
            return mid;
        } else if (sortedAscBySteps[mid].steps < targetSteps) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return -1;
}

// ==========================================
// 5. KARMAŞIKLIK ANALİZİ TABLOSU & MENÜ
// ==========================================

// Notasyon: n = eleman sayisi, L = anahtar/prefix uzunlugu, A = alfabe boyutu (128),
// V = dugum (hucre), E = kenar sayisi, d = bulunan yolun uzunlugu, k = anahtar sayisi,
// alpha(n) = ters Ackermann (pratikte <= 4).
static const ComplexityRow COMPLEXITY_TABLE[] = {
    // --- Stack (MoveStack: Undo / Redo, dizi tabanli) ---
    {"Stack (MoveStack)",   "push",                    "O(1)",       "O(1)",        "O(1)",        "O(1)"},
    {"Stack (MoveStack)",   "pop",                     "O(1)",       "O(1)",        "O(1)",        "O(1)"},
    {"Stack (MoveStack)",   "peek / isEmpty",          "O(1)",       "O(1)",        "O(1)",        "O(1)"},
    // --- Queue (PointQueue: BFS, dairesel dizi) ---
    {"Queue (PointQueue)",  "enqueue",                 "O(1)",       "O(1)",        "O(1)",        "O(1)"},
    {"Queue (PointQueue)",  "dequeue",                 "O(1)",       "O(1)",        "O(1)",        "O(1)"},
    // --- Min-Heap (A* oncelik kuyrugu) ---
    {"Min-Heap (MinHeap)",  "insert (push)",           "O(1)",       "O(1)",        "O(log n)",    "O(1)"},
    {"Min-Heap (MinHeap)",  "extract-min (pop)",       "O(log n)",   "O(log n)",    "O(log n)",    "O(1)"},
    // --- Union-Find (Kruskal) ---
    {"Union-Find (DSU)",    "find (path compression)", "O(1)",       "O(alpha(n))", "O(log n)",    "O(log n) rec."},
    {"Union-Find (DSU)",    "union (by rank)",         "O(1)",       "O(alpha(n))", "O(log n)",    "O(1)"},
    // --- AVL Agaci (adim sayisina gore) ---
    {"AVL Agaci",           "insert",                  "O(log n)",   "O(log n)",    "O(log n)",    "O(log n) rec."},
    {"AVL Agaci",           "search (adim sayisi)",    "O(1)",       "O(log n)",    "O(log n)",    "O(1)"},
    {"AVL Agaci",           "delete (steps+id anahtari)", "O(log n)", "O(log n)",   "O(log n)",    "O(log n) rec."},
    {"AVL Agaci",           "delete (yalniz ID ile)",  "O(1)",       "O(n)",        "O(n)",        "O(log n) rec."},
    // --- Trie (oyuncu adi prefix arama) ---
    {"Trie",                "insert",                  "O(L)",       "O(L)",        "O(L)",        "O(L*A)"},
    {"Trie",                "prefix search",           "O(1)",       "O(L)",        "O(L)",        "O(1)"},
    // --- Siralama & Arama ---
    {"Merge Sort",          "sort",                    "O(n log n)", "O(n log n)",  "O(n log n)",  "O(n)"},
    {"Quick Sort",          "sort (pivot = son eleman)", "O(n log n)", "O(n log n)", "O(n^2)",     "O(log n)"},
    {"Binary Search",       "search (siralanmis dizi)", "O(1)",      "O(log n)",    "O(log n)",    "O(1)"},
    // --- Graf algoritmalari ---
    {"Kruskal (labirent)",  "uretim (shuffle + DSU)",  "O(E a(V))",  "O(E a(V))",   "O(E a(V))",   "O(V + E)"},
    {"BFS (Queue)",         "yol bulma",               "O(V + E)",   "O(V + E)",    "O(V + E)",    "O(V)"},
    {"A* (Min-Heap)",       "yol bulma",               "O(d log d)", "O(E log V)",  "O(E log V)",  "O(V)"},
    {"BFS / A* (anahtarli)", "durum = (satir,sutun,maske)", "O(d)",  "O(2^k (V+E))", "O(2^k (V+E) log V)", "O(2^k V)"},
    {"Dinamik engel",       "ekle / kaldir (rota temizler)", "O(V)", "O(V)",        "O(V)",        "O(1)"}
};

int getComplexityRowCount(void) {
    return (int)(sizeof(COMPLEXITY_TABLE) / sizeof(COMPLEXITY_TABLE[0]));
}

const ComplexityRow* getComplexityRow(int index) {
    if (index < 0 || index >= getComplexityRowCount()) return NULL;
    return &COMPLEXITY_TABLE[index];
}

int exportComplexityTableToCSV(const char* filename) {
    FILE* file = fopen(filename, "w");
    if (!file) return 0;
    fprintf(file, "Yapi,Operasyon,EnIyi,Ortalama,EnKotu,Uzay\n");
    for (int i = 0; i < getComplexityRowCount(); i++) {
        const ComplexityRow* r = &COMPLEXITY_TABLE[i];
        fprintf(file, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\n",
                r->structure, r->operation, r->best, r->average, r->worst, r->space);
    }
    fclose(file);
    return 1;
}

void printComplexityTable(void) {
    const char* line = "=====================================================================================================================";
    printf("\n%s\n", line);
    printf("                         ZAMAN VE UZAY KARMASIKLIGI ANALIZ TABLOSU (HER ANA OPERASYON ICIN)\n");
    printf("%s\n", line);
    printf("%-22s | %-27s | %-10s | %-12s | %-19s | %-12s\n",
           "Yapi / Algoritma", "Operasyon", "En Iyi", "Ortalama", "En Kotu", "Uzay");
    printf("---------------------------------------------------------------------------------------------------------------------\n");
    for (int i = 0; i < getComplexityRowCount(); i++) {
        const ComplexityRow* r = &COMPLEXITY_TABLE[i];
        printf("%-22s | %-27s | %-10s | %-12s | %-19s | %-12s\n",
               r->structure, r->operation, r->best, r->average, r->worst, r->space);
    }
    printf("%s\n", line);
    printf("* n = eleman sayisi, L = anahtar uzunlugu, A = alfabe (128), V = dugum, E = kenar, d = yol uzunlugu, k = anahtar sayisi\n");
}

void handleAlgoModuleMenu(const char* scoreCsvPath) {
    char input[128];

    while (1) {
        printf("\n----------------------------------------------------\n");
        printf("     AVL, TRIE, SIRALAMA & ARAMA MODULU (Kisi A)      \n");
        printf("----------------------------------------------------\n");
        printf("1. Skorlari Merge Sort ile Sirala (Adim / Sure)\n");
        printf("2. Skorlari Quick Sort ile Sirala (Adim / Sure)\n");
        printf("3. Siralanmis Skorlarda Binary Search (Adim Sayisi)\n");
        printf("4. AVL Agaci Olustur, Sirali Yazdir ve Adim Ara\n");
        printf("5. Trie ile Oyuncu Adi On-Ek (Prefix) Araması\n");
        printf("6. Zaman ve Uzay Karmasikligi Tablosunu Goster\n");
        printf("7. Karmasiklik Tablosunu CSV'ye Aktar (data/karmasiklik_analizi.csv)\n");
        printf("0. Ana Menuye Don\n");
        printf("----------------------------------------------------\n");
        printf("Seciminiz: ");

        if (!fgets(input, sizeof(input), stdin)) break;
        int choice = atoi(input);
        if (choice == 0) break;

        ScoreRecord scores[MAX_SCORES];
        int count = loadScoresFromCSV(scoreCsvPath, scores, MAX_SCORES);

        switch (choice) {
            case 1: {
                if (count == 0) {
                    printf("--> Skor kaydi bulunamadi (%s).\n", scoreCsvPath);
                    break;
                }
                int mode = 0;
                printf("Kriter secin (0: Adim Sayisi, 1: Sure_ms): ");
                if (fgets(input, sizeof(input), stdin)) mode = atoi(input) ? 1 : 0;

                mergeSortScores(scores, 0, count - 1, mode);
                printScoreArray(scores, count, mode ? "Merge Sort (Sureye Gore)" : "Merge Sort (Adima Gore)");
                break;
            }
            case 2: {
                if (count == 0) {
                    printf("--> Skor kaydi bulunamadi (%s).\n", scoreCsvPath);
                    break;
                }
                int mode = 0;
                printf("Kriter secin (0: Adim Sayisi, 1: Sure_ms): ");
                if (fgets(input, sizeof(input), stdin)) mode = atoi(input) ? 1 : 0;

                quickSortScores(scores, 0, count - 1, mode);
                printScoreArray(scores, count, mode ? "Quick Sort (Sureye Gore)" : "Quick Sort (Adima Gore)");
                break;
            }
            case 3: {
                if (count == 0) {
                    printf("--> Skor kaydi bulunamadi (%s).\n", scoreCsvPath);
                    break;
                }
                int target = 0;
                printf("Aranacak adim sayisi: ");
                if (!fgets(input, sizeof(input), stdin)) break;
                target = atoi(input);

                mergeSortScores(scores, 0, count - 1, 0);
                int idx = binarySearchBySteps(scores, count, target);
                if (idx != -1) {
                    printf("--> Bulundu! Oyuncu: %s | Alg: %s | Adim: %d | Sure: %.3f ms\n",
                           scores[idx].playerName, scores[idx].algorithm, scores[idx].steps, scores[idx].timeMs);
                } else {
                    printf("--> %d adim sayisina sahip skor kaydi bulunamadi.\n", target);
                }
                break;
            }
            case 4: {
                if (count == 0) {
                    printf("--> Skor kaydi bulunamadi (%s).\n", scoreCsvPath);
                    break;
                }
                AVLNode* root = NULL;
                for (int i = 0; i < count; i++) {
                    root = insertAVL(root, scores[i]);
                }
                printf("\n--- AVL In-Order (Adim Sayisina Gore Dengeli Sirali) ---\n");
                printAVLInOrder(root);

                int target = 0;
                printf("\nAVL uzerinde aranacak adim sayisi (atlamak icin -1): ");
                if (fgets(input, sizeof(input), stdin)) {
                    target = atoi(input);
                    if (target >= 0) {
                        AVLNode* found = searchAVLBySteps(root, target);
                        if (found) {
                            printf("--> AVL Buldu: %s (%s) - %d adim, %.3f ms\n",
                                   found->data.playerName, found->data.algorithm, found->data.steps, found->data.timeMs);
                        } else {
                            printf("--> AVL agacinda %d adimlik kayit yok.\n", target);
                        }
                    }
                }
                freeAVLTree(root);
                break;
            }
            case 5: {
                if (count == 0) {
                    printf("--> Skor kaydi bulunamadi (%s).\n", scoreCsvPath);
                    break;
                }
                TrieNode* trie = createTrieNode();
                for (int i = 0; i < count; i++) {
                    insertTrie(trie, scores[i].playerName);
                }
                char prefix[NAME_LEN];
                printf("Aranacak oyuncu adi on-eki (prefix): ");
                if (fgets(prefix, sizeof(prefix), stdin)) {
                    prefix[strcspn(prefix, "\r\n")] = 0;
                    int matches = searchTriePrefix(trie, prefix);
                    printf("--> '%s' on-eki ile eslesen kayit sayisi: %d\n", prefix, matches);
                }
                freeTrie(trie);
                break;
            }
            case 6:
                printComplexityTable();
                break;
            case 7:
                if (exportComplexityTableToCSV("data/karmasiklik_analizi.csv")) {
                    printf("--> Tablo 'data/karmasiklik_analizi.csv' dosyasina yazildi.\n");
                } else {
                    printf("--> Dosya yazilamadi!\n");
                }
                break;

            default:
                printf("--> Gecersiz secim!\n");
                break;
        }
    }
}