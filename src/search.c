/* search.c: Linear Search and Binary Search for SmartBasket.
 *
 * Every search function returns the INDEX of the matching product, or -1.
 * "comparisons" may be NULL. If it is not, it receives the number of
 * product keys that were compared during the search.
 */
#include <ctype.h>
#include <string.h>
#include "search.h"

/* ------------------------------------------------------------------
 * Linear Search by ID: check the products one by one.
 * Works on unsorted data.  Time: best O(1), average/worst O(n).
 * ------------------------------------------------------------------ */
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

/* ------------------------------------------------------------------
 * Binary Search by ID: repeatedly look at the middle product and throw
 * away the half that cannot contain the ID.
 *
 * It ONLY works if the products are sorted by productID. On unsorted
 * data the "throw away half" step can discard the product we want.
 * Time: best O(1), average/worst O(log n).
 * ------------------------------------------------------------------ */
int binarySearch(const Product *products, int size, int productID, int *comparisons)
{
    int count = 0;
    int result = -1;

    if (products != NULL) {
        int low = 0;
        int high = size - 1;

        while (low <= high) {
            int mid = low + (high - low) / 2;   /* avoids overflow of (low+high) */
            count++;                            /* one key comparison per step   */

            if (products[mid].productID == productID) {
                result = mid;
                break;
            } else if (products[mid].productID < productID) {
                low = mid + 1;                  /* target is in the right half   */
            } else {
                high = mid - 1;                 /* target is in the left half    */
            }
        }
    }

    if (comparisons != NULL) *comparisons = count;
    return result;
}

/* ------------------------------------------------------------------
 * Decision logic from the handout:
 *   IF records are sorted by product ID: use Binary Search
 *   ELSE: use Linear Search
 * ------------------------------------------------------------------ */
int searchProduct(const Product *products, int size, int productID, int isSorted)
{
    if (isSorted) return binarySearch(products, size, productID, NULL);
    return linearSearch(products, size, productID, NULL);
}

/* Equal text, ignoring upper/lower case ("rice" matches "Rice"). */
static int equalsIgnoreCase(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++;
        b++;
    }
    return *a == *b;   /* both must end at the same time */
}

/* ------------------------------------------------------------------
 * Linear Search by name: names are not sorted and not unique, so
 * Linear Search is the right tool. Returns the FIRST match.
 * ------------------------------------------------------------------ */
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