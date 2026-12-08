#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "hash.h"

typedef struct HashNode {
    Product          product;   
    struct HashNode *next;      
} HashNode;

struct HashTable {
    HashNode **buckets;         
    int        capacity;        
    int        count;           
    long       probes;          
};

static int bucketIndex(const HashTable *table, int productID)
{
    uint32_t h = (uint32_t)productID * 2654435761u;
    h ^= h >> 16;
    return (int)(h % (uint32_t)table->capacity);
}

HashTable *createHashTable(int capacity)
{
    if (capacity < 1) return NULL;

    HashTable *table = malloc(sizeof(HashTable));
    if (table == NULL) return NULL;

    table->buckets = calloc((size_t)capacity, sizeof(HashNode *));   
    if (table->buckets == NULL) {
        free(table);
        return NULL;
    }

    table->capacity = capacity;
    table->count = 0;
    table->probes = 0;
    return table;
}
int hashInsert(HashTable *table, const Product *product)
{
    if (table == NULL || product == NULL) return 0;

    int index = bucketIndex(table, product->productID);

    for (HashNode *node = table->buckets[index]; node != NULL; node = node->next) {
        table->probes++;
        if (node->product.productID == product->productID) return 0;
    }

    HashNode *node = malloc(sizeof(HashNode));
    if (node == NULL) return 0;

    node->product = *product;
    node->next = table->buckets[index];   
    table->buckets[index] = node;
    table->count++;
    return 1;
}

int hashLookup(HashTable *table, int productID, Product *result)
{
    if (table == NULL) return 0;

    int index = bucketIndex(table, productID);

    for (HashNode *node = table->buckets[index]; node != NULL; node = node->next) {
        table->probes++;
        if (node->product.productID == productID) {
            if (result != NULL) *result = node->product;
            return 1;
        }
    }
    return 0;
}

int hashDelete(HashTable *table, int productID)
{
    if (table == NULL) return 0;

    int index = bucketIndex(table, productID);

    HashNode **link = &table->buckets[index];
    while (*link != NULL) {
        table->probes++;
        if ((*link)->product.productID == productID) {
            HashNode *doomed = *link;
            *link = doomed->next;             
            free(doomed);
            table->count--;
            return 1;
        }
        link = &(*link)->next;
    }
    return 0;
}

void freeHashTable(HashTable *table)
{
    if (table == NULL) return;

    for (int i = 0; i < table->capacity; i++) {
        HashNode *node = table->buckets[i];
        while (node != NULL) {
            HashNode *next = node->next;
            free(node);
            node = next;
        }
    }
    free(table->buckets);
    free(table);
}

void hashGetStats(const HashTable *table, HashStats *out)
{
    if (out == NULL) return;

    out->capacity = 0;
    out->items = 0;
    out->loadFactor = 0.0;
    out->probes = 0;
    out->longestChain = 0;
    if (table == NULL) return;

    out->capacity = table->capacity;
    out->items = table->count;
    out->loadFactor = (double)table->count / table->capacity;
    out->probes = table->probes;

    for (int i = 0; i < table->capacity; i++) {
        int length = 0;
        for (const HashNode *node = table->buckets[i]; node != NULL; node = node->next) length++;
        if (length > out->longestChain) out->longestChain = length;
    }
}

void hashResetProbes(HashTable *table)
{
    if (table != NULL) table->probes = 0;
}

void hashPrintStats(const HashTable *table)
{
    if (table == NULL) { printf("No hash table.\n"); return; }

    int emptyBuckets = 0;
    int collisions = 0;   
    for (int i = 0; i < table->capacity; i++) {
        int length = 0;
        for (const HashNode *node = table->buckets[i]; node != NULL; node = node->next) length++;
        if (length == 0) emptyBuckets++;
        else collisions += length - 1;
    }

    HashStats st;
    hashGetStats(table, &st);

    printf("\nHash table statistics (Separate Chaining)\n");
    printf("  Buckets (capacity) : %d\n", st.capacity);
    printf("  Products stored    : %d\n", st.items);
    printf("  Load factor        : %.2f\n", st.loadFactor);
    printf("  Empty buckets      : %d\n", emptyBuckets);
    printf("  Collisions         : %d (products sharing a bucket)\n", collisions);
    printf("  Longest chain      : %d\n", st.longestChain);
    printf("  Probes since reset : %ld (key comparisons)\n", st.probes);
}