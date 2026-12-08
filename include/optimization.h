#ifndef OPTIMIZATION_H
#define OPTIMIZATION_H
#include "product.h"

typedef struct {
    int   selectedCount;
    float totalCost;
    float totalValue;
} OptResult;

OptResult meetInTheMiddleSelect(const Product *products, int size, float budget);

void greedyOptimization(const Product *products, int size, float budget);
void divideAndConquerOptimization(const Product *products, int size, float budget);

#endif  