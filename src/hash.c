/* hash.c: hash table with Separate Chaining for SmartBasket.
 *
 * The table is an array of "buckets". Each bucket holds a linked list
 * (a chain) of the products whose IDs hash to that bucket. When two IDs
 * land in the same bucket (a collision), the new product is simply added
 * to that bucket's chain.
 *
 * The structure is defined HERE, not in hash.h, so other modules can only
 * use the functions (information hiding).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "hash.h"

typedef struct HashNode {
    Product          product;   /* the table keeps its own copy        */
    struct HashNode *next;      /* next product in the same bucket     */
} HashNode;

struct HashTable {
    HashNode **buckets;         /* array of chain heads                */
    int        capacity;        /* number of buckets                   */
    int        count;           /* number of products stored           */
    long       probes;          /* key comparisons since last reset    */
};

/* Hash function: turns a product ID into a bucket number.
 *
 * A plain "ID % capacity" would put consecutive IDs (1001, 1002, ...)
 * in consecutive buckets, so a collision could almost never happen and
 * the load-factor experiment would show nothing. So the ID is first
 * scrambled (Knuth's multiplicative hash), then reduced with % capacity. */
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

    table->buckets = calloc((size_t)capacity, sizeof(HashNode *));   /* all NULL = empty */
    if (table->buckets == NULL) {
        free(table);
        return NULL;
    }

    table->capacity = capacity;
    table->count = 0;
    table->probes = 0;
    return table;
}

/* Adds a copy of the product. Returns 1 on success, 0 if the ID already
 * exists or something is invalid. Average cost O(1 + load factor). */
int hashInsert(HashTable *table, const Product *product)
{
    if (table == NULL || product == NULL) return 0;

    int index = bucketIndex(table, product->productID);

    /* IDs must be unique: walk the chain looking for the same ID. */
    for (HashNode *node = table->buckets[index]; node != NULL; node = node->next) {
        table->probes++;
        if (node->product.productID == product->productID) return 0;
    }

    HashNode *node = malloc(sizeof(HashNode));
    if (node == NULL) return 0;

    node->product = *product;
    node->next = table->buckets[index];   /* new node becomes the head of the chain */
    table->buckets[index] = node;
    table->count++;
    return 1;
}

/* Finds a product by ID. Returns 1 and copies it into "result" (if result
 * is not NULL), or returns 0 if it is not in the table. */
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

/* Removes a product by ID. Returns 1 if it was removed, 0 if not found. */
int hashDelete(HashTable *table, int productID)
{
    if (table == NULL) return 0;

    int index = bucketIndex(table, productID);

    /* "link" points at the pointer that points to the current node, so
     * removing the head and removing a middle node use the same code. */
    HashNode **link = &table->buckets[index];
    while (*link != NULL) {
        table->probes++;
        if ((*link)->product.productID == productID) {
            HashNode *doomed = *link;
            *link = doomed->next;             /* skip over the node */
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
    int collisions = 0;   /* products that share a bucket with an earlier product */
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