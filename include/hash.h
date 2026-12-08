#ifndef HASH_H
#define HASH_H
#include "product.h"

typedef struct HashTable HashTable;

typedef struct {
    int    capacity;       
    int    items;          
    double loadFactor;    
    long   probes;         
    int    longestChain;  
} HashStats;

HashTable *createHashTable(int capacity);
int  hashInsert(HashTable *table, const Product *product);         
int  hashLookup(HashTable *table, int productID, Product *result);  
int  hashDelete(HashTable *table, int productID);                   
void freeHashTable(HashTable *table);

void hashGetStats(const HashTable *table, HashStats *out);
void hashResetProbes(HashTable *table);                            
void hashPrintStats(const HashTable *table);                        

#endif