/* Tests for product.c (the Product Management module).
 *
 * Run with:   make test
 * or:         gcc -Wall -Wextra -std=c11 -Iinclude tests/test_product.c src/product.c -o tests/test_product
 *
 * Each test function checks one feature. CHECK(...) prints a FAIL line when
 * a condition is false; the program returns 1 if anything failed.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "product.h"

static int g_checks = 0;
static int g_failed = 0;

#define CHECK(cond, msg)                                              \
    do {                                                              \
        g_checks++;                                                   \
        if (!(cond)) {                                                \
            g_failed++;                                               \
            printf("  FAIL (line %d): %s\n", __LINE__, msg);          \
        }                                                             \
    } while (0)

/* ------------------------------------------------------------------
 * Helpers
 * ------------------------------------------------------------------ */

static Product makeProduct(int id, const char *name, const char *category,
                           float price, int stock, float value)
{
    Product p;
    memset(&p, 0, sizeof p);
    p.productID = id;
    strncpy(p.name, name, sizeof p.name - 1);
    strncpy(p.category, category, sizeof p.category - 1);
    p.price = price;
    p.stock = stock;
    p.valueScore = value;
    return p;
}

static int sameFloat(float a, float b)
{
    return (a - b) < 0.001f && (b - a) < 0.001f;
}

static int sameProduct(const Product *a, const Product *b)
{
    return a->productID == b->productID
        && strcmp(a->name, b->name) == 0
        && strcmp(a->category, b->category) == 0
        && sameFloat(a->price, b->price)
        && a->stock == b->stock
        && sameFloat(a->valueScore, b->valueScore);
}

/* An inventory holding the handout's five example products. */
static Inventory *makeSampleInventory(void)
{
    Inventory *inv = inventoryCreate(0);
    Product rice    = makeProduct(1001, "Rice",     "Grains", 60.0f, 50, 10.0f);
    Product milk    = makeProduct(1002, "Milk",     "Dairy",  45.0f, 30,  8.0f);
    Product bread   = makeProduct(1003, "Bread",    "Bakery", 35.0f, 40,  7.0f);
    Product eggs    = makeProduct(1004, "Eggs",     "Dairy",  90.0f, 25,  9.0f);
    Product biscuit = makeProduct(1005, "Biscuits", "Snacks", 25.0f, 60,  4.0f);
    addProduct(inv, &rice);
    addProduct(inv, &milk);
    addProduct(inv, &bread);
    addProduct(inv, &eggs);
    addProduct(inv, &biscuit);
    return inv;
}

/* ------------------------------------------------------------------
 * Tests
 * ------------------------------------------------------------------ */

static void testCreate(void)
{
    printf("testCreate\n");

    Inventory *inv = inventoryCreate(4);
    CHECK(inv != NULL, "inventoryCreate returns a pointer");
    CHECK(inv->count == 0, "new inventory is empty");
    CHECK(inv->capacity == 4, "capacity matches the request");
    inventoryFree(inv);

    inv = inventoryCreate(0);
    CHECK(inv != NULL && inv->capacity > 0, "capacity 0 falls back to a default");
    inventoryFree(inv);

    inv = inventoryCreate(-5);
    CHECK(inv != NULL && inv->capacity > 0, "negative capacity falls back to a default");
    inventoryFree(inv);

    inventoryFree(NULL);   /* must not crash */
    CHECK(1, "inventoryFree(NULL) is safe");
}

static void testAdd(void)
{
    printf("testAdd\n");

    Inventory *inv = inventoryCreate(0);
    Product rice = makeProduct(1001, "Rice", "Grains", 60.0f, 50, 10.0f);

    CHECK(addProduct(inv, &rice) == 1, "adding a valid product succeeds");
    CHECK(inv->count == 1, "count goes up to 1");
    CHECK(sameProduct(&inv->items[0], &rice), "stored data matches what was added");

    Product dup = makeProduct(1001, "Other", "Other", 10.0f, 1, 1.0f);
    CHECK(addProduct(inv, &dup) == 0, "duplicate ID is rejected");
    CHECK(inv->count == 1, "count unchanged after a rejected duplicate");
    CHECK(strcmp(inv->items[0].name, "Rice") == 0, "original product not overwritten");

    Product badID    = makeProduct(0,    "X", "Y", 10.0f, 1, 1.0f);
    Product negID    = makeProduct(-3,   "X", "Y", 10.0f, 1, 1.0f);
    Product noName   = makeProduct(2001, "",  "Y", 10.0f, 1, 1.0f);
    Product zeroPr   = makeProduct(2002, "X", "Y",  0.0f, 1, 1.0f);
    Product negPr    = makeProduct(2003, "X", "Y", -5.0f, 1, 1.0f);
    Product negStock = makeProduct(2004, "X", "Y", 10.0f, -1, 1.0f);
    Product negVal   = makeProduct(2005, "X", "Y", 10.0f, 1, -1.0f);

    CHECK(addProduct(inv, &badID)    == 0, "ID 0 rejected");
    CHECK(addProduct(inv, &negID)    == 0, "negative ID rejected");
    CHECK(addProduct(inv, &noName)   == 0, "empty name rejected");
    CHECK(addProduct(inv, &zeroPr)   == 0, "price 0 rejected");
    CHECK(addProduct(inv, &negPr)    == 0, "negative price rejected");
    CHECK(addProduct(inv, &negStock) == 0, "negative stock rejected");
    CHECK(addProduct(inv, &negVal)   == 0, "negative value score rejected");
    CHECK(inv->count == 1, "no invalid product was stored");

    CHECK(addProduct(NULL, &rice) == 0, "NULL inventory rejected");
    CHECK(addProduct(inv, NULL) == 0,   "NULL product rejected");

    Product freeItem = makeProduct(2010, "Sample", "Promo", 5.0f, 0, 0.0f);
    CHECK(addProduct(inv, &freeItem) == 1, "stock 0 and value 0 are allowed");

    inventoryFree(inv);
}

static void testGrowth(void)
{
    printf("testGrowth\n");

    Inventory *inv = inventoryCreate(2);   /* tiny, so it must grow */
    int allAdded = 1;

    for (int i = 1; i <= 500; i++) {
        Product p = makeProduct(i, "Item", "Test", (float)i, i, (float)(i % 10));
        if (!addProduct(inv, &p)) allAdded = 0;
    }

    CHECK(allAdded, "500 products added to an inventory that started with capacity 2");
    CHECK(inv->count == 500, "count is 500");
    CHECK(inv->capacity >= 500, "capacity grew");

    int allFound = 1;
    for (int i = 1; i <= 500; i++) {
        int idx = findProductIndex(inv, i);
        if (idx < 0 || inv->items[idx].productID != i) allFound = 0;
    }
    CHECK(allFound, "every product is still correct after growing");

    inventoryFree(inv);
}

static void testFind(void)
{
    printf("testFind\n");

    Inventory *inv = makeSampleInventory();

    CHECK(findProductIndex(inv, 1001) == 0, "first product found at index 0");
    CHECK(findProductIndex(inv, 1003) == 2, "middle product found at index 2");
    CHECK(findProductIndex(inv, 1005) == 4, "last product found at index 4");
    CHECK(findProductIndex(inv, 9999) == -1, "missing ID returns -1");
    CHECK(findProductIndex(NULL, 1001) == -1, "NULL inventory returns -1");

    inventoryFree(inv);
}

static void testUpdate(void)
{
    printf("testUpdate\n");

    Inventory *inv = makeSampleInventory();
    Product newMilk = makeProduct(7777, "Fresh Milk", "Dairy", 50.0f, 20, 9.0f);

    CHECK(updateProduct(inv, 1002, &newMilk) == 1, "updating an existing product succeeds");

    int idx = findProductIndex(inv, 1002);
    CHECK(idx == 1, "product stays in the same position");
    CHECK(strcmp(inv->items[idx].name, "Fresh Milk") == 0, "name updated");
    CHECK(sameFloat(inv->items[idx].price, 50.0f), "price updated");
    CHECK(inv->items[idx].stock == 20, "stock updated");
    CHECK(sameFloat(inv->items[idx].valueScore, 9.0f), "value score updated");
    CHECK(inv->items[idx].productID == 1002, "ID is NOT changed by an update");
    CHECK(findProductIndex(inv, 7777) == -1, "the ID inside newData is ignored");

    CHECK(updateProduct(inv, 4242, &newMilk) == 0, "updating a missing ID fails");

    Product bad = makeProduct(1002, "Bad", "Bad", -1.0f, 1, 1.0f);
    CHECK(updateProduct(inv, 1002, &bad) == 0, "invalid new data is rejected");
    CHECK(strcmp(inv->items[idx].name, "Fresh Milk") == 0, "record unchanged after a rejected update");

    CHECK(inv->count == 5, "count unchanged by updates");
    inventoryFree(inv);
}

static void testDelete(void)
{
    printf("testDelete\n");

    Inventory *inv = makeSampleInventory();   /* IDs: 1001 1002 1003 1004 1005 */

    CHECK(deleteProduct(inv, 1003) == 1, "deleting a middle product succeeds");
    CHECK(inv->count == 4, "count goes down by 1");
    CHECK(findProductIndex(inv, 1003) == -1, "deleted product can no longer be found");
    CHECK(inv->items[0].productID == 1001 && inv->items[1].productID == 1002 &&
          inv->items[2].productID == 1004 && inv->items[3].productID == 1005,
          "remaining products keep their original order");

    CHECK(deleteProduct(inv, 1001) == 1, "deleting the first product succeeds");
    CHECK(inv->items[0].productID == 1002, "next product moves to the front");

    CHECK(deleteProduct(inv, 1005) == 1, "deleting the last product succeeds");
    CHECK(inv->count == 2, "two products remain");

    CHECK(deleteProduct(inv, 1003) == 0, "deleting the same ID twice fails the second time");
    CHECK(deleteProduct(inv, 9999) == 0, "deleting a missing ID fails");
    CHECK(deleteProduct(NULL, 1001) == 0, "NULL inventory rejected");

    CHECK(deleteProduct(inv, 1002) == 1 && deleteProduct(inv, 1004) == 1, "delete everything");
    CHECK(inv->count == 0, "inventory is empty again");

    Product p = makeProduct(1, "Again", "Test", 1.0f, 1, 1.0f);
    CHECK(addProduct(inv, &p) == 1, "can add after emptying");

    inventoryFree(inv);
}

static void testClone(void)
{
    printf("testClone\n");

    Inventory *inv = makeSampleInventory();
    Inventory *copy = inventoryClone(inv);

    CHECK(copy != NULL, "clone returns a pointer");
    CHECK(copy != inv, "clone is a different inventory");
    CHECK(copy->items != inv->items, "clone has its own array");
    CHECK(copy->count == inv->count, "clone has the same count");

    int same = 1;
    for (int i = 0; i < inv->count; i++) {
        if (!sameProduct(&inv->items[i], &copy->items[i])) same = 0;
    }
    CHECK(same, "clone has the same data");

    /* Changing the copy must not touch the original. */
    copy->items[0].price = 999.0f;
    deleteProduct(copy, 1002);
    CHECK(sameFloat(inv->items[0].price, 60.0f), "changing the clone does not change the original");
    CHECK(inv->count == 5, "deleting from the clone does not shorten the original");

    inventoryFree(copy);
    CHECK(inv->count == 5 && inv->items[0].productID == 1001, "original still fine after freeing the clone");

    Inventory *empty = inventoryCreate(0);
    Inventory *emptyCopy = inventoryClone(empty);
    CHECK(emptyCopy != NULL && emptyCopy->count == 0, "cloning an empty inventory works");
    CHECK(inventoryClone(NULL) == NULL, "cloning NULL returns NULL");

    inventoryFree(emptyCopy);
    inventoryFree(empty);
    inventoryFree(inv);
}

static void testFiles(void)
{
    printf("testFiles\n");

    const char *path = "test_product_tmp.txt";
    Inventory *inv = makeSampleInventory();

    CHECK(saveProductsToFile(inv, path) == 1, "saving succeeds");

    Inventory *loaded = inventoryCreate(0);
    CHECK(loadProductsFromFile(loaded, path) == 5, "loading returns the number of products");
    CHECK(loaded->count == 5, "loaded inventory has 5 products");

    int same = 1;
    for (int i = 0; i < inv->count && i < loaded->count; i++) {
        if (!sameProduct(&inv->items[i], &loaded->items[i])) same = 0;
    }
    CHECK(same, "products survive a save and load round trip");

    /* A name with spaces must survive too. */
    Inventory *spaces = inventoryCreate(0);
    Product sp = makeProduct(42, "Brown Rice 5kg", "Grains and Cereals", 250.5f, 7, 9.5f);
    addProduct(spaces, &sp);
    saveProductsToFile(spaces, path);
    Inventory *spaces2 = inventoryCreate(0);
    loadProductsFromFile(spaces2, path);
    CHECK(spaces2->count == 1 && sameProduct(&spaces2->items[0], &sp), "names with spaces round trip");
    inventoryFree(spaces);
    inventoryFree(spaces2);

    /* Loading a messy file: comments, blank lines, bad lines, duplicates. */
    FILE *fp = fopen(path, "w");
    if (fp != NULL) {
        fprintf(fp, "# a comment line\n");
        fprintf(fp, "\n");
        fprintf(fp, "1|Rice|Grains|60.00|50|10\n");
        fprintf(fp, "this line is garbage\n");
        fprintf(fp, "2|Milk|Dairy|45.00|30\n");          /* missing a field */
        fprintf(fp, "3|Bread|Bakery|-5.00|40|7\n");      /* invalid price   */
        fprintf(fp, "1|Rice again|Grains|60.00|50|10\n"); /* duplicate ID  */
        fprintf(fp, "4|Eggs|Dairy|90.00|25|9\n");
        fclose(fp);
    }
    Inventory *messy = inventoryCreate(0);
    int n = loadProductsFromFile(messy, path);
    CHECK(n == 2, "only the 2 valid, unique lines are loaded");
    CHECK(messy->count == 2, "inventory holds exactly those 2");
    CHECK(findProductIndex(messy, 1) != -1 && findProductIndex(messy, 4) != -1, "the right products were kept");
    inventoryFree(messy);

    Inventory *none = inventoryCreate(0);
    CHECK(loadProductsFromFile(none, "this_file_does_not_exist.txt") == -1, "missing file returns -1");
    CHECK(loadProductsFromFile(NULL, path) == -1, "NULL inventory returns -1");
    CHECK(saveProductsToFile(NULL, path) == 0, "saving a NULL inventory fails");
    inventoryFree(none);

    inventoryFree(loaded);
    inventoryFree(inv);
    remove(path);   /* clean up the temporary file */
}

static void testDisplaySafety(void)
{
    printf("testDisplaySafety\n");

    /* These print a line or nothing; the point is that they do not crash. */
    displayProducts(NULL);
    displayProduct(NULL);
    CHECK(1, "displaying NULL is safe");
}

/* ------------------------------------------------------------------ */

int main(void)
{
    printf("=== product.c tests ===\n");

    testCreate();
    testAdd();
    testGrowth();
    testFind();
    testUpdate();
    testDelete();
    testClone();
    testFiles();
    testDisplaySafety();

    printf("\n%d check(s), %d failed\n", g_checks, g_failed);
    if (g_failed == 0) {
        printf("ALL TESTS PASSED\n");
        return 0;
    }
    printf("SOME TESTS FAILED\n");
    return 1;
}