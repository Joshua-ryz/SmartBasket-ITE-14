#ifndef SEARCH_H
#define SEARCH_H
#include "product.h"

int linearSearch(const Product *products, int size, int productID, int *comparisons);
int binarySearch(const Product *products, int size, int productID, int *comparisons); 
int searchProduct(const Product *products, int size, int productID, int isSorted);     
int linearSearchByName(const Product *products, int size, const char *name, int *comparisons);

#endif