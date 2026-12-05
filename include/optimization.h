#ifndef OPTIMIZATION_H
#define OPTIMIZATION_H
#include "product.h"

/* The answer of one optimization run (0/1 Knapsack model). */
typedef struct {
    int   selectedCount;
    float totalCost;
    float totalValue;
} OptResult;

/* The calculation only: no printing. The benchmark uses these. */
OptResult greedySelect(const Product *products, int size, float budget);
OptResult meetInTheMiddleSelect(const Product *products, int size, float budget);

/* The same algorithms, but they PRINT the selected products, total cost,
 * total value score and remaining budget. They should call the two
 * functions above, then print. The menu uses these. */
void greedyOptimization(const Product *products, int size, float budget);
void divideAndConquerOptimization(const Product *products, int size, float budget);

#endif  