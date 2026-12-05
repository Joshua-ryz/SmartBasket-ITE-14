/* sort.c: Insertion Sort, Merge Sort, Heap Sort and Quick Sort for SmartBasket.
 *
 * All four sort the array IN PLACE, in ascending order, by the chosen
 * criteria (ID, name, price, value score or stock).
 *
 * Ties: when two products are equal in the chosen field, the smaller
 * productID goes first. Because IDs are unique, every algorithm produces
 * exactly the same final order, which makes the algorithms easy to compare.
 *
 * Counters (stats may be NULL):
 *   comparisons : how many times two products were compared
 *   swaps       : how many data movements happened
 *                 - Insertion Sort: each element shifted or placed
 *                 - Merge Sort    : each element copied (to and from the temp array)
 *                 - Heap/Quick    : each swap of two different elements
 */
#include <stdlib.h>
#include <string.h>
#include "sort.h"

/* ==================================================================
 * Shared helpers
 * ================================================================== */

static void resetStats(SortStats *stats)
{
    if (stats != NULL) {
        stats->comparisons = 0;
        stats->swaps = 0;
    }
}

/* Returns <0 if a goes before b, 0 if equal, >0 if a goes after b. */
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

    if (result == 0) {   /* tie-break by ID */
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

/* ==================================================================
 * 1. Insertion Sort
 *    Take each product and slide it left into its place among the
 *    already-sorted products before it.
 *    Best O(n) (already sorted), average O(n^2), worst O(n^2).
 *    Extra memory O(1). Good for small or nearly-sorted data.
 * ================================================================== */
void insertionSort(Product *products, int size, SortCriteria criteria, SortStats *stats)
{
    resetStats(stats);
    if (products == NULL || size < 2) return;

    for (int i = 1; i < size; i++) {
        Product key = products[i];
        int j = i - 1;

        while (j >= 0 && compareProducts(&products[j], &key, criteria, stats) > 0) {
            products[j + 1] = products[j];       /* shift right */
            if (stats != NULL) stats->swaps++;
            j--;
        }

        if (j + 1 != i) {                        /* only if it actually moved */
            products[j + 1] = key;
            if (stats != NULL) stats->swaps++;
        }
    }
}

/* ==================================================================
 * 2. Merge Sort
 *    Split the array in half, sort each half, then merge the two
 *    sorted halves. Always O(n log n). Needs O(n) extra memory.
 *    Stable. Good for large inventories.
 * ================================================================== */
static void mergeRange(Product *a, Product *tmp, int low, int high,
                       SortCriteria criteria, SortStats *stats)
{
    /* sorts the half-open range [low, high) */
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
    if (tmp == NULL) {                           /* no memory: fall back, still correct */
        insertionSort(products, size, criteria, stats);
        return;
    }

    mergeRange(products, tmp, 0, size, criteria, stats);
    free(tmp);
}

/* ==================================================================
 * 3. Heap Sort
 *    Build a max-heap (the biggest product at the top), then keep
 *    swapping the top with the last unsorted product and repairing
 *    the heap. Always O(n log n). Extra memory O(1). Not stable.
 * ================================================================== */
static void siftDown(Product *a, int start, int end, SortCriteria criteria, SortStats *stats)
{
    /* repairs the heap below index "start"; the heap has "end" elements */
    int root = start;

    for (;;) {
        int child = 2 * root + 1;
        if (child >= end) break;

        if (child + 1 < end && compareProducts(&a[child], &a[child + 1], criteria, stats) < 0) {
            child++;                             /* pick the larger child */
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

/* ==================================================================
 * 4. Quick Sort
 *    Pick a pivot, move smaller products to its left and larger to its
 *    right, then sort each side. Average O(n log n); worst O(n^2) when
 *    the pivots are chosen badly. Extra memory O(log n). Not stable.
 *
 *    Two safeguards: the pivot is the median of the first, middle and
 *    last products (sorted data is no longer a worst case), and the
 *    function recurses into the SMALLER side and loops on the larger
 *    side, so the stack depth stays O(log n).
 * ================================================================== */
static void quickRange(Product *a, int low, int high, SortCriteria criteria, SortStats *stats)
{
    while (low < high) {
        int mid = low + (high - low) / 2;

        /* median of three: afterwards a[low] <= a[mid] <= a[high] */
        if (compareProducts(&a[mid], &a[low], criteria, stats) < 0)  swapProducts(&a[low], &a[mid], stats);
        if (compareProducts(&a[high], &a[low], criteria, stats) < 0) swapProducts(&a[low], &a[high], stats);
        if (compareProducts(&a[high], &a[mid], criteria, stats) < 0) swapProducts(&a[mid], &a[high], stats);

        swapProducts(&a[mid], &a[high], stats);  /* pivot goes to the end */
        Product pivot = a[high];

        int i = low;                             /* a[low..i-1] are smaller than the pivot */
        for (int j = low; j < high; j++) {
            if (compareProducts(&a[j], &pivot, criteria, stats) < 0) {
                swapProducts(&a[i], &a[j], stats);
                i++;
            }
        }
        swapProducts(&a[i], &a[high], stats);    /* pivot to its final place */

        if (i - low < high - i) {                /* recurse on the smaller side */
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