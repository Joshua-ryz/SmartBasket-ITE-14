#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "product.h"
#include "search.h"

static Product make(int id, const char *name, float price) {
    Product p;
    memset(&p, 0, sizeof(p));
    p.productID = id;
    strcpy(p.name, name);
    strcpy(p.category, "Test");
    p.price = price;
    p.stock = 10;
    p.valueScore = 5;
    return p;
}

int main(void) {
    Product items[5] = {
        make(1001, "Rice", 60), make(1002, "Milk", 45),
        make(1003, "Bread", 35), make(1004, "Eggs", 90),
        make(1005, "Biscuits", 25)
    };
    int c;
    assert(linearSearch(items, 5, 1003, &c) == 2 && c >= 1);
    assert(linearSearch(items, 5, 1001, &c) == 0 && c == 1);
    assert(linearSearch(items, 5, 1005, &c) == 4);
    assert(linearSearch(items, 5, 9999, &c) == -1 && c == 5);

    assert(binarySearch(items, 5, 1003, &c) == 2);
    assert(binarySearch(items, 5, 1001, &c) == 0);
    assert(binarySearch(items, 5, 1005, &c) == 4);
    assert(binarySearch(items, 5, 9999, &c) == -1);

    assert(binarySearch(items, 1, 1001, &c) == 0);

    assert(searchProduct(items, 5, 1004, 1) == 3);  
    assert(searchProduct(items, 5, 1004, 0) == 3);  

    printf("All search tests passed.\n");
    return 0;
}