#include <ctype.h>
#include <string.h>
#include "search.h"

int linearSearch(const Product *products, int size, int productID, int *comparisons)
{
    int count = 0;
    int result = -1;

    if (products != NULL) {
        for (int i = 0; i < size; i++) {
            count++;
            if (products[i].productID == productID) {
                result = i;
                break;
            }
        }
    }

    if (comparisons != NULL) *comparisons = count;
    return result;
}

int binarySearch(const Product *products, int size, int productID, int *comparisons)
{
    int count = 0;
    int result = -1;

    if (products != NULL) {
        int low = 0;
        int high = size - 1;

        while (low <= high) {
            int mid = low + (high - low) / 2;   
            count++;                           

            if (products[mid].productID == productID) {
                result = mid;
                break;
            } else if (products[mid].productID < productID) {
                low = mid + 1;                  
            } else {
                high = mid - 1;                 
            }
        }
    }

    if (comparisons != NULL) *comparisons = count;
    return result;
}

int searchProduct(const Product *products, int size, int productID, int isSorted)
{
    if (isSorted) return binarySearch(products, size, productID, NULL);
    return linearSearch(products, size, productID, NULL);
}

static int equalsIgnoreCase(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++;
        b++;
    }
    return *a == *b;   
}

int linearSearchByName(const Product *products, int size, const char *name, int *comparisons)
{
    int count = 0;
    int result = -1;

    if (products != NULL && name != NULL) {
        for (int i = 0; i < size; i++) {
            count++;
            if (equalsIgnoreCase(products[i].name, name)) {
                result = i;
                break;
            }
        }
    }

    if (comparisons != NULL) *comparisons = count;
    return result;
}