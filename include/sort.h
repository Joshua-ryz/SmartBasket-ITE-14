#ifndef SORT_H
#define SORT_H
#include "product.h"

typedef enum {
    SORT_BY_ID = 0,
    SORT_BY_NAME,
    SORT_BY_PRICE,
    SORT_BY_VALUE,
    SORT_BY_STOCK
} SortCriteria;

typedef struct {
    long comparisons;
    long swaps;        /* swaps or data movements */
} SortStats;

/* Every sort works IN PLACE (ascending). "stats" may be NULL. */
void insertionSort(Product *products, int size, SortCriteria criteria, SortStats *stats);
void mergeSort(Product *products, int size, SortCriteria criteria, SortStats *stats);
void heapSort(Product *products, int size, SortCriteria criteria, SortStats *stats);
void quickSort(Product *products, int size, SortCriteria criteria, SortStats *stats);

#endif