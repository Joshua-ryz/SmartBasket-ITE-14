#ifndef HASH_H
#define HASH_H
#include "product.h"

/* Opaque handle: the buckets and chains are hidden inside hash.c. */
typedef struct HashTable HashTable;

HashTable *createHashTable(int capacity);
int  hashInsert(HashTable *table, const Product *product);          /* copies the product; 1 = ok, 0 = fail/duplicate */
int  hashLookup(HashTable *table, int productID, Product *result);  /* 1 = found (copied into result), 0 = not found   */
int  hashDelete(HashTable *table, int productID);                   /* 1 = deleted, 0 = not found                      */
void freeHashTable(HashTable *table);
void hashPrintStats(const HashTable *table);                        /* capacity, items, load factor, probes, etc.      */

#endif