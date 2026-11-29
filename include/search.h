#ifndef SEARCH_H
#define SEARCH_H
#include "product.h"

/* All search functions return the INDEX of the match, or -1 if not found.
 * "comparisons" may be NULL; if not, the function stores its comparison count. */
int linearSearch(const Product *products, int size, int productID, int *comparisons);
int binarySearch(const Product *products, int size, int productID, int *comparisons); /* needs data sorted by ID */
int searchProduct(const Product *products, int size, int productID, int isSorted);     /* picks Binary if isSorted, else Linear */
int linearSearchByName(const Product *products, int size, const char *name, int *comparisons);

#endif