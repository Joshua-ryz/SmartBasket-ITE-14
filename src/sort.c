#include <stdlib.h>
#include <string.h>
#include "sort.h"

static void resetStats(SortStats *stats)
{
    if (stats != NULL) {
        stats->comparisons = 0;
        stats->swaps = 0;
    }
}

static int compareProducts(const Product *a, const Product *b,
                           SortCriteria criteria, SortStats *stats)
{
    int result;

    if (stats != NULL) stats->comparisons++;

    switch (criteria) {
        case SORT_BY_NAME:
            result = strcmp(a->name, b->name);
            break;
        case SORT_BY_PRICE:
            result = (a->price > b->price) - (a->price < b->price);
            break;
        case SORT_BY_VALUE:
            result = (a->valueScore > b->valueScore) - (a->valueScore < b->valueScore);
            break;
        case SORT_BY_STOCK:
            result = (a->stock > b->stock) - (a->stock < b->stock);
            break;
        case SORT_BY_ID:
        default:
            result = (a->productID > b->productID) - (a->productID < b->productID);
            break;
    }

    if (result == 0) {   
        result = (a->productID > b->productID) - (a->productID < b->productID);
    }
    return result;
}

static void swapProducts(Product *a, Product *b, SortStats *stats)
{
    if (a == b) return;
    Product temp = *a;
    *a = *b;
    *b = temp;
    if (stats != NULL) stats->swaps++;
}

void insertionSort(Product *products, int size, SortCriteria criteria, SortStats *stats)
{
    resetStats(stats);
    if (products == NULL || size < 2) return;

    for (int i = 1; i < size; i++) {
        Product key = products[i];
        int j = i - 1;

        while (j >= 0 && compareProducts(&products[j], &key, criteria, stats) > 0) {
            products[j + 1] = products[j];       
            if (stats != NULL) stats->swaps++;
            j--;
        }

        if (j + 1 != i) {                        
            products[j + 1] = key;
            if (stats != NULL) stats->swaps++;
        }
    }
}

static void mergeRange(Product *a, Product *tmp, int low, int high,
                       SortCriteria criteria, SortStats *stats)
{
    if (high - low < 2) return;

    int mid = low + (high - low) / 2;
    mergeRange(a, tmp, low, mid, criteria, stats);
    mergeRange(a, tmp, mid, high, criteria, stats);

    int i = low, j = mid, k = low;
    while (i < mid && j < high) {
        if (compareProducts(&a[j], &a[i], criteria, stats) < 0) tmp[k++] = a[j++];
        else                                                    tmp[k++] = a[i++];
        if (stats != NULL) stats->swaps++;
    }
    while (i < mid)  { tmp[k++] = a[i++]; if (stats != NULL) stats->swaps++; }
    while (j < high) { tmp[k++] = a[j++]; if (stats != NULL) stats->swaps++; }

    for (k = low; k < high; k++) {
        a[k] = tmp[k];
        if (stats != NULL) stats->swaps++;
    }
}

void mergeSort(Product *products, int size, SortCriteria criteria, SortStats *stats)
{
    resetStats(stats);
    if (products == NULL || size < 2) return;

    Product *tmp = malloc((size_t)size * sizeof(Product));
    if (tmp == NULL) {                           
        insertionSort(products, size, criteria, stats);
        return;
    }

    mergeRange(products, tmp, 0, size, criteria, stats);
    free(tmp);
}

static void siftDown(Product *a, int start, int end, SortCriteria criteria, SortStats *stats)
{

    int root = start;

    for (;;) {
        int child = 2 * root + 1;
        if (child >= end) break;

        if (child + 1 < end && compareProducts(&a[child], &a[child + 1], criteria, stats) < 0) {
            child++;                             
        }

        if (compareProducts(&a[root], &a[child], criteria, stats) < 0) {
            swapProducts(&a[root], &a[child], stats);
            root = child;
        } else {
            break;
        }
    }
}

void heapSort(Product *products, int size, SortCriteria criteria, SortStats *stats)
{
    resetStats(stats);
    if (products == NULL || size < 2) return;

    for (int start = size / 2 - 1; start >= 0; start--) {
        siftDown(products, start, size, criteria, stats);
    }

    for (int end = size - 1; end > 0; end--) {
        swapProducts(&products[0], &products[end], stats);
        siftDown(products, 0, end, criteria, stats);
    }
}

static void quickRange(Product *a, int low, int high, SortCriteria criteria, SortStats *stats)
{
    while (low < high) {
        int mid = low + (high - low) / 2;

        if (compareProducts(&a[mid], &a[low], criteria, stats) < 0)  swapProducts(&a[low], &a[mid], stats);
        if (compareProducts(&a[high], &a[low], criteria, stats) < 0) swapProducts(&a[low], &a[high], stats);
        if (compareProducts(&a[high], &a[mid], criteria, stats) < 0) swapProducts(&a[mid], &a[high], stats);

        swapProducts(&a[mid], &a[high], stats);  
        Product pivot = a[high];

        int i = low;                             
        for (int j = low; j < high; j++) {
            if (compareProducts(&a[j], &pivot, criteria, stats) < 0) {
                swapProducts(&a[i], &a[j], stats);
                i++;
            }
        }
        swapProducts(&a[i], &a[high], stats);    

        if (i - low < high - i) {                
            quickRange(a, low, i - 1, criteria, stats);
            low = i + 1;
        } else {
            quickRange(a, i + 1, high, criteria, stats);
            high = i - 1;
        }
    }
}

void quickSort(Product *products, int size, SortCriteria criteria, SortStats *stats)
{
    resetStats(stats);
    if (products == NULL || size < 2) return;
    quickRange(products, 0, size - 1, criteria, stats);
}