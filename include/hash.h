#ifndef HASH_H
#define HASH_H
#include "product.h"

/* Opaque handle: the buckets and chains are hidden inside hash.c. */
typedef struct HashTable HashTable;

/* Numbers the benchmark and the menu need, without exposing the internals. */
typedef struct {
    int    capacity;       /* number of buckets                                   */
    int    items;          /* products currently stored                           */
    double loadFactor;     /* items / capacity                                    */
    long   probes;         /* key comparisons since the last hashResetProbes()    */
    int    longestChain;   /* longest bucket chain right now                      */
} HashStats;

HashTable *createHashTable(int capacity);
int  hashInsert(HashTable *table, const Product *product);          /* copies the product; 1 = ok, 0 = fail/duplicate */
int  hashLookup(HashTable *table, int productID, Product *result);  /* 1 = found (copied into result), 0 = not found   */
int  hashDelete(HashTable *table, int productID);                   /* 1 = deleted, 0 = not found                      */
void freeHashTable(HashTable *table);

void hashGetStats(const HashTable *table, HashStats *out);
void hashResetProbes(HashTable *table);                             /* sets the probe counter back to 0 */
void hashPrintStats(const HashTable *table);                        /* prints the HashStats for the menu */

#endif