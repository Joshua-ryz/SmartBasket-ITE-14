#ifndef OPTIMIZATION_H
#define OPTIMIZATION_H
#include "product.h"

/* Both functions print their own results: selected products, total cost,
 * total value score and remaining budget. 0/1 Knapsack model. */
void greedyOptimization(const Product *products, int size, float budget);
void divideAndConquerOptimization(const Product *products, int size, float budget); /* Meet-in-the-Middle */

#endif