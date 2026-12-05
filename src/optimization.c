/* optimization.c: budget optimization for SmartBasket (0/1 Knapsack model).
 *
 * Each product can be chosen at most once. The goal is the highest total
 * valueScore without spending more than the budget.
 *
 *   Greedy             : sort by value/price, take what fits. Fast (O(n log n)),
 *                        but NOT guaranteed to be the best answer.
 *   Meet-in-the-Middle : divide-and-conquer. Split the products into two halves,
 *                        list every combination of each half, then join the best
 *                        pairs. Finds the optimal answer. About O(2^(n/2) * n).
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "optimization.h"

#define EPS 0.0001          /* tolerance for decimal (floating point) rounding */
#define MITM_MAX_ITEMS 40   /* same limit as MAX_DC_ITEMS in engine.h: 2^20 combinations per half */

/* ==================================================================
 * GREEDY
 * ================================================================== */

typedef struct {
    int    index;    /* position in the products array */
    double ratio;    /* valueScore / price             */
} RatioItem;

static int compareRatioDescending(const void *a, const void *b)
{
    const RatioItem *x = a;
    const RatioItem *y = b;
    if (x->ratio > y->ratio) return -1;
    if (x->ratio < y->ratio) return 1;
    return x->index - y->index;          /* tie: earlier product first */
}

/* flags (optional, "size" bytes): flags[i] = 1 when product i is selected. */
static OptResult greedyChoose(const Product *products, int size, float budget, char *flags)
{
    OptResult result = {0, 0.0f, 0.0f};

    if (flags != NULL && size > 0) memset(flags, 0, (size_t)size);
    if (products == NULL || size <= 0 || budget <= 0.0f) return result;

    RatioItem *items = malloc((size_t)size * sizeof(RatioItem));
    if (items == NULL) return result;

    int count = 0;
    for (int i = 0; i < size; i++) {
        if (products[i].price > 0.0f) {  /* a price of 0 or less cannot be ranked */
            items[count].index = i;
            items[count].ratio = (double)products[i].valueScore / products[i].price;
            count++;
        }
    }

    qsort(items, (size_t)count, sizeof(RatioItem), compareRatioDescending);

    double cost = 0.0, value = 0.0;
    int chosen = 0;
    for (int k = 0; k < count; k++) {
        const Product *p = &products[items[k].index];
        if (cost + p->price <= (double)budget + EPS) {   /* does it still fit? */
            cost += p->price;
            value += p->valueScore;
            chosen++;
            if (flags != NULL) flags[items[k].index] = 1;
        }
    }

    free(items);
    result.selectedCount = chosen;
    result.totalCost = (float)cost;
    result.totalValue = (float)value;
    return result;
}

OptResult greedySelect(const Product *products, int size, float budget)
{
    return greedyChoose(products, size, budget, NULL);
}

/* ==================================================================
 * DIVIDE-AND-CONQUER: MEET-IN-THE-MIDDLE
 * ================================================================== */

typedef struct {
    double price;
    double value;
    int    original;   /* index in the products array */
} Candidate;

typedef struct {
    double   cost;
    double   value;
    uint32_t mask;     /* bit i set = candidate i of this half is in the combination */
} Subset;

/* Lists all 2^count combinations of the candidates. Combination number
 * "m" contains candidate i exactly when bit i of m is 1. Each combination
 * is built from an earlier one by adding one candidate: O(1) per combination. */
static Subset *buildSubsets(const Candidate *c, int count, size_t *outSize)
{
    size_t total = (size_t)1 << count;
    Subset *s = malloc(total * sizeof(Subset));
    if (s == NULL) return NULL;

    s[0].cost = 0.0;
    s[0].value = 0.0;
    s[0].mask = 0;

    for (int i = 0; i < count; i++) {
        size_t half = (size_t)1 << i;
        for (size_t k = 0; k < half; k++) {
            s[half + k].cost  = s[k].cost + c[i].price;
            s[half + k].value = s[k].value + c[i].value;
            s[half + k].mask  = s[k].mask | ((uint32_t)1 << i);
        }
    }

    *outSize = total;
    return s;
}

static int compareSubsetCost(const void *a, const void *b)
{
    double x = ((const Subset *)a)->cost;
    double y = ((const Subset *)b)->cost;
    return (x > y) - (x < y);
}

static OptResult mitmChoose(const Product *products, int size, float budget, char *flags)
{
    OptResult result = {0, 0.0f, 0.0f};

    if (flags != NULL && size > 0) memset(flags, 0, (size_t)size);
    if (products == NULL || size <= 0 || budget <= 0.0f) return result;

    /* Candidates: usable products only (price above 0), at most MITM_MAX_ITEMS. */
    Candidate cand[MITM_MAX_ITEMS];
    int n = 0;
    for (int i = 0; i < size && n < MITM_MAX_ITEMS; i++) {
        if (products[i].price > 0.0f) {
            cand[n].price = products[i].price;
            cand[n].value = products[i].valueScore;
            cand[n].original = i;
            n++;
        }
    }
    if (n == 0) return result;

    /* 1. DIVIDE: two halves. */
    int leftCount = n / 2;
    int rightCount = n - leftCount;

    /* 2. List every combination of each half (cost, value). */
    size_t leftSize = 0, rightSize = 0;
    Subset *left = buildSubsets(cand, leftCount, &leftSize);
    Subset *right = buildSubsets(cand + leftCount, rightCount, &rightSize);
    int *bestUpTo = NULL;

    if (left != NULL && right != NULL) {
        bestUpTo = malloc(rightSize * sizeof(int));
    }
    if (left == NULL || right == NULL || bestUpTo == NULL) {
        free(left);
        free(right);
        free(bestUpTo);
        return result;                       /* out of memory */
    }

    /* 3. Sort the right half by cost; bestUpTo[i] = index of the most valuable
     *    combination among right[0..i] (all of them cost no more than right[i]). */
    qsort(right, rightSize, sizeof(Subset), compareSubsetCost);
    for (size_t i = 0; i < rightSize; i++) {
        if (i == 0 || right[i].value > right[bestUpTo[i - 1]].value + EPS) bestUpTo[i] = (int)i;
        else                                                               bestUpTo[i] = bestUpTo[i - 1];
    }

    /* 4. COMBINE: for each left combination, binary-search the right side for the
     *    most expensive combination that still fits in the remaining budget. */
    double bestValue = -1.0, bestCost = 0.0;
    uint32_t bestLeftMask = 0, bestRightMask = 0;

    for (size_t i = 0; i < leftSize; i++) {
        if (left[i].cost > (double)budget + EPS) continue;

        double remaining = (double)budget - left[i].cost + EPS;

        long lo = 0, hi = (long)rightSize - 1, pos = -1;
        while (lo <= hi) {
            long mid = lo + (hi - lo) / 2;
            if (right[mid].cost <= remaining) { pos = mid; lo = mid + 1; }
            else                              { hi = mid - 1; }
        }
        if (pos < 0) continue;

        const Subset *partner = &right[bestUpTo[pos]];
        double value = left[i].value + partner->value;
        double cost = left[i].cost + partner->cost;

        int better = value > bestValue + EPS;
        int sameValueCheaper = (value >= bestValue - EPS) && (value <= bestValue + EPS) && cost < bestCost;
        if (better || sameValueCheaper) {
            bestValue = value;
            bestCost = cost;
            bestLeftMask = left[i].mask;
            bestRightMask = partner->mask;
        }
    }

    /* 5. Report the best combination. */
    if (bestValue >= 0.0) {
        int chosen = 0;
        for (int i = 0; i < leftCount; i++) {
            if (bestLeftMask & ((uint32_t)1 << i)) {
                chosen++;
                if (flags != NULL) flags[cand[i].original] = 1;
            }
        }
        for (int i = 0; i < rightCount; i++) {
            if (bestRightMask & ((uint32_t)1 << i)) {
                chosen++;
                if (flags != NULL) flags[cand[leftCount + i].original] = 1;
            }
        }
        result.selectedCount = chosen;
        result.totalCost = (float)bestCost;
        result.totalValue = (float)bestValue;
    }

    free(left);
    free(right);
    free(bestUpTo);
    return result;
}

OptResult meetInTheMiddleSelect(const Product *products, int size, float budget)
{
    return mitmChoose(products, size, budget, NULL);
}

/* ==================================================================
 * Printing (used by the menu)
 * ================================================================== */

static void printSelection(const char *title, const Product *products, int size,
                           float budget, OptResult r, const char *flags)
{
    printf("\n%s\n", title);
    printf("Budget: %.2f\n", budget);

    if (r.selectedCount == 0) {
        printf("No product can be selected within this budget.\n");
    } else {
        printf("%-6s %-24s %9s %7s\n", "ID", "Name", "Price", "Value");
        printf("------------------------------------------------\n");
        for (int i = 0; i < size; i++) {
            if (flags[i]) {
                printf("%-6d %-24s %9.2f %7.1f\n", products[i].productID, products[i].name,
                       products[i].price, products[i].valueScore);
            }
        }
        printf("------------------------------------------------\n");
    }

    printf("Items selected   : %d\n", r.selectedCount);
    printf("Total cost       : %.2f\n", r.totalCost);
    printf("Total value score: %.1f\n", r.totalValue);
    printf("Remaining budget : %.2f\n", budget - r.totalCost);
}

void greedyOptimization(const Product *products, int size, float budget)
{
    if (products == NULL || size <= 0) { printf("No products to optimize.\n"); return; }
    if (budget <= 0.0f)                { printf("The budget must be greater than zero.\n"); return; }

    char *flags = calloc((size_t)size, 1);
    if (flags == NULL) { printf("Out of memory.\n"); return; }

    OptResult r = greedyChoose(products, size, budget, flags);
    printSelection("GREEDY RESULT (highest value-to-price ratio first)", products, size, budget, r, flags);
    free(flags);
}

void divideAndConquerOptimization(const Product *products, int size, float budget)
{
    if (products == NULL || size <= 0) { printf("No products to optimize.\n"); return; }
    if (budget <= 0.0f)                { printf("The budget must be greater than zero.\n"); return; }

    if (size > MITM_MAX_ITEMS) {
        printf("Note: Meet-in-the-Middle uses only the first %d of %d products.\n", MITM_MAX_ITEMS, size);
        size = MITM_MAX_ITEMS;
    }

    char *flags = calloc((size_t)size, 1);
    if (flags == NULL) { printf("Out of memory.\n"); return; }

    OptResult r = mitmChoose(products, size, budget, flags);
    printSelection("DIVIDE-AND-CONQUER RESULT (Meet-in-the-Middle, optimal for 0/1)", products, size, budget, r, flags);
    free(flags);
}