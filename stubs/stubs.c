/* TEMPORARY PLACEHOLDERS so the program compiles and runs before teammates finish.
 *
 * Build with:
 *   gcc -Wall -Wextra -std=c11 -Iinclude src/main.c src/product.c src/benchmark.c stubs/stubs.c -o SmartBasket
 * (or:  make stubs)
 *
 * These are NOT real implementations: the sorts do not count comparisons, the hash
 * table is a plain array, and Divide-and-Conquer just repeats Greedy.
 * Once the real search.c / sort.c / hash.c / optimization.c exist, stop using this file.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"

/* ---------------- search ---------------- */
int linearSearch(const Product *p, int n, int id, int *c)
{
    int cnt = 0;
    for (int i = 0; i < n; i++) { cnt++; if (p[i].productID == id) { if (c) *c = cnt; return i; } }
    if (c) *c = cnt;
    return -1;
}
int binarySearch(const Product *p, int n, int id, int *c)
{
    int lo = 0, hi = n - 1, cnt = 0;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2; cnt++;
        if (p[mid].productID == id) { if (c) *c = cnt; return mid; }
        if (p[mid].productID < id) lo = mid + 1; else hi = mid - 1;
    }
    if (c) *c = cnt;
    return -1;
}
int searchProduct(const Product *p, int n, int id, int sorted)
{
    return sorted ? binarySearch(p, n, id, NULL) : linearSearch(p, n, id, NULL);
}
int linearSearchByName(const Product *p, int n, const char *name, int *c)
{
    int cnt = 0;
    for (int i = 0; i < n; i++) { cnt++; if (strcmp(p[i].name, name) == 0) { if (c) *c = cnt; return i; } }
    if (c) *c = cnt;
    return -1;
}

/* ---------------- sort (qsort wrappers) ---------------- */
static SortCriteria g_crit;
static int cmp(const void *a, const void *b)
{
    const Product *x = a, *y = b;
    switch (g_crit) {
        case SORT_BY_ID:    return (x->productID > y->productID) - (x->productID < y->productID);
        case SORT_BY_NAME:  return strcmp(x->name, y->name);
        case SORT_BY_PRICE: return (x->price > y->price) - (x->price < y->price);
        case SORT_BY_VALUE: return (x->valueScore > y->valueScore) - (x->valueScore < y->valueScore);
        default:            return (x->stock > y->stock) - (x->stock < y->stock);
    }
}
#define STUB_SORT(fn) void fn(Product *p, int n, SortCriteria c, SortStats *s) \
    { g_crit = c; qsort(p, (size_t)n, sizeof(Product), cmp); if (s) { s->comparisons = 0; s->swaps = 0; } }
STUB_SORT(insertionSort)
STUB_SORT(mergeSort)
STUB_SORT(heapSort)
STUB_SORT(quickSort)

/* ---------------- hash (plain array) ---------------- */
struct HashTable { Product *items; int count, cap, buckets; long probes; };
HashTable *createHashTable(int capacity)
{
    HashTable *t = malloc(sizeof *t);
    t->cap = 16; t->count = 0; t->buckets = capacity; t->probes = 0;
    t->items = malloc((size_t)t->cap * sizeof(Product));
    return t;
}
int hashInsert(HashTable *t, const Product *p)
{
    for (int i = 0; i < t->count; i++) { t->probes++; if (t->items[i].productID == p->productID) return 0; }
    if (t->count == t->cap) { t->cap *= 2; t->items = realloc(t->items, (size_t)t->cap * sizeof(Product)); }
    t->items[t->count++] = *p;
    return 1;
}
int hashLookup(HashTable *t, int id, Product *r)
{
    for (int i = 0; i < t->count; i++) { t->probes++; if (t->items[i].productID == id) { *r = t->items[i]; return 1; } }
    return 0;
}
int hashDelete(HashTable *t, int id)
{
    for (int i = 0; i < t->count; i++) { t->probes++; if (t->items[i].productID == id) { t->items[i] = t->items[--t->count]; return 1; } }
    return 0;
}
void freeHashTable(HashTable *t) { if (t) { free(t->items); free(t); } }
void hashGetStats(const HashTable *t, HashStats *o)
{
    o->capacity = t->buckets; o->items = t->count; o->loadFactor = (double)t->count / t->buckets;
    o->probes = t->probes; o->longestChain = 0;
}
void hashResetProbes(HashTable *t) { t->probes = 0; }
void hashPrintStats(const HashTable *t) { printf("[stub] %d item(s), %d bucket(s)\n", t->count, t->buckets); }

/* ---------------- optimization (both use Greedy) ---------------- */
static int ratioOrder(const void *a, const void *b)
{
    const Product *x = *(const Product *const *)a, *y = *(const Product *const *)b;
    float rx = x->valueScore / x->price, ry = y->valueScore / y->price;
    return (rx < ry) - (rx > ry);   /* highest ratio first */
}
OptResult greedySelect(const Product *p, int n, float budget)
{
    OptResult r = {0, 0.0f, 0.0f};
    const Product **order = malloc((size_t)n * sizeof *order);
    for (int i = 0; i < n; i++) order[i] = &p[i];
    qsort(order, (size_t)n, sizeof *order, ratioOrder);
    for (int i = 0; i < n; i++) {
        if (r.totalCost + order[i]->price <= budget) {
            r.totalCost += order[i]->price; r.totalValue += order[i]->valueScore; r.selectedCount++;
        }
    }
    free(order);
    return r;
}
OptResult meetInTheMiddleSelect(const Product *p, int n, float budget) { return greedySelect(p, n, budget); }

static void printResult(const char *title, OptResult r, float budget)
{
    printf("[stub] %s: %d item(s), cost %.2f, value %.1f, remaining %.2f\n",
           title, r.selectedCount, r.totalCost, r.totalValue, budget - r.totalCost);
}
void greedyOptimization(const Product *p, int n, float b) { printResult("greedy", greedySelect(p, n, b), b); }
void divideAndConquerOptimization(const Product *p, int n, float b)
{ printResult("divide-and-conquer (really greedy)", meetInTheMiddleSelect(p, n, b), b); }