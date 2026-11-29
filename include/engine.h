#ifndef ENGINE_H
#define ENGINE_H

/* Central public interface: include this one header to get every module. */
#include "product.h"
#include "search.h"
#include "sort.h"
#include "hash.h"
#include "optimization.h"
#include "benchmark.h"

#define PRODUCTS_FILE   "data/products.txt"
#define MAX_DC_ITEMS    40    /* Meet-in-the-Middle work grows as 2^(n/2) */
#define MAX_CART_ITEMS  100

#endif