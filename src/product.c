#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "product.h"

#define DEFAULT_CAPACITY 16

/* ==================================================================
 * Internal helpers (static = visible only inside this file)
 * ================================================================== */

/* A product is valid if every field makes sense. */
static int validateProduct(const Product *p)
{
    if (p == NULL)            return 0;
    if (p->productID <= 0)    return 0;
    if (p->name[0] == '\0')   return 0;
    if (p->price <= 0.0f)     return 0;
    if (p->stock < 0)         return 0;
    if (p->valueScore < 0.0f) return 0;
    return 1;
}

/* Double the array size when it is full. */
static int ensureCapacity(Inventory *inv)
{
    if (inv->count < inv->capacity) return 1;

    int newCap = inv->capacity * 2;
    Product *tmp = realloc(inv->items, (size_t)newCap * sizeof(Product));
    if (tmp == NULL) return 0;       /* old array is still valid */

    inv->items = tmp;
    inv->capacity = newCap;
    return 1;
}

/* Read one line safely. Returns 0 on end-of-input. */
static int readLine(const char *prompt, char *buf, size_t size)
{
    printf("%s", prompt);
    if (fgets(buf, (int)size, stdin) == NULL) {
        buf[0] = '\0';
        return 0;
    }
    buf[strcspn(buf, "\n")] = '\0';
    return 1;
}

/* Keep asking until the user types a whole number. */
static int readInt(const char *prompt, int *out)
{
    char buf[64], *end;
    for (;;) {
        if (!readLine(prompt, buf, sizeof buf)) return 0;
        long v = strtol(buf, &end, 10);
        if (end != buf && *end == '\0') { *out = (int)v; return 1; }
        printf("  Invalid number, try again.\n");
    }
}

/* Keep asking until the user types a number (decimals allowed). */
static int readFloat(const char *prompt, float *out)
{
    char buf[64], *end;
    for (;;) {
        if (!readLine(prompt, buf, sizeof buf)) return 0;
        float v = strtof(buf, &end);
        if (end != buf && *end == '\0') { *out = v; return 1; }
        printf("  Invalid number, try again.\n");
    }
}

/* Ask for every field except the ID (the caller sets the ID). */
static int promptProductDetails(Product *p)
{
    if (!readLine("  Name      : ", p->name, sizeof p->name))         return 0;
    if (!readLine("  Category  : ", p->category, sizeof p->category)) return 0;
    if (!readFloat("  Price     : ", &p->price))                      return 0;
    if (!readInt("  Stock     : ", &p->stock))                        return 0;
    if (!readFloat("  ValueScore: ", &p->valueScore))                 return 0;
    return 1;
}

/* ==================================================================
 * Create / destroy / clone
 * ================================================================== */

Inventory *inventoryCreate(int initialCapacity)
{
    if (initialCapacity <= 0) initialCapacity = DEFAULT_CAPACITY;

    Inventory *inv = malloc(sizeof(Inventory));
    if (inv == NULL) return NULL;

    inv->items = malloc((size_t)initialCapacity * sizeof(Product));
    if (inv->items == NULL) { free(inv); return NULL; }

    inv->count = 0;
    inv->capacity = initialCapacity;
    return inv;
}

void inventoryFree(Inventory *inv)
{
    if (inv == NULL) return;
    free(inv->items);
    free(inv);
}

/* A separate copy, so sorting the copy never changes the original. */
Inventory *inventoryClone(const Inventory *inv)
{
    if (inv == NULL) return NULL;

    Inventory *copy = inventoryCreate(inv->count > 0 ? inv->count : DEFAULT_CAPACITY);
    if (copy == NULL) return NULL;

    memcpy(copy->items, inv->items, (size_t)inv->count * sizeof(Product));
    copy->count = inv->count;
    return copy;
}

/* ==================================================================
 * Core operations
 * ================================================================== */

int findProductIndex(const Inventory *inv, int productID)
{
    if (inv == NULL) return -1;
    for (int i = 0; i < inv->count; i++) {
        if (inv->items[i].productID == productID) return i;
    }
    return -1;
}

int addProduct(Inventory *inv, const Product *product)
{
    if (inv == NULL || !validateProduct(product))   return 0;
    if (findProductIndex(inv, product->productID) != -1) return 0; /* duplicate ID */
    if (!ensureCapacity(inv))                       return 0;

    inv->items[inv->count++] = *product;
    return 1;
}

int updateProduct(Inventory *inv, int productID, const Product *newData)
{
    if (inv == NULL || !validateProduct(newData)) return 0;

    int idx = findProductIndex(inv, productID);
    if (idx == -1) return 0;

    inv->items[idx] = *newData;
    inv->items[idx].productID = productID;   /* the ID never changes */
    return 1;
}

int deleteProduct(Inventory *inv, int productID)
{
    if (inv == NULL) return 0;

    int idx = findProductIndex(inv, productID);
    if (idx == -1) return 0;

    /* Shift everything after idx one step left. This keeps the
     * remaining products in their original order (important if the
     * array was sorted by ID for Binary Search). */
    for (int i = idx; i < inv->count - 1; i++) {
        inv->items[i] = inv->items[i + 1];
    }
    inv->count--;
    return 1;
}

/* ==================================================================
 * Display
 * ================================================================== */

void displayProduct(const Product *p)
{
    if (p == NULL) return;
    printf("%-6d %-24s %-14s %9.2f %6d %7.1f\n",
           p->productID, p->name, p->category, p->price, p->stock, p->valueScore);
}

void displayProducts(const Inventory *inv)
{
    if (inv == NULL || inv->count == 0) {
        printf("No products in the inventory.\n");
        return;
    }

    printf("%-6s %-24s %-14s %9s %6s %7s\n",
           "ID", "Name", "Category", "Price", "Stock", "Value");
    printf("------------------------------------------------------------------\n");
    for (int i = 0; i < inv->count; i++) displayProduct(&inv->items[i]);
    printf("Total products: %d\n", inv->count);
}

/* ==================================================================
 * File handling
 * Line format:  ID|name|category|price|stock|valueScore
 * Blank lines and lines starting with '#' are ignored.
 * ================================================================== */

int loadProductsFromFile(Inventory *inv, const char *path)
{
    if (inv == NULL || path == NULL) return -1;

    FILE *fp = fopen(path, "r");
    if (fp == NULL) return -1;

    char line[256];
    int loaded = 0;

    while (fgets(line, sizeof line, fp) != NULL) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;

        Product p;
        memset(&p, 0, sizeof p);

        int fields = sscanf(line, "%d|%59[^|]|%29[^|]|%f|%d|%f",
                            &p.productID, p.name, p.category,
                            &p.price, &p.stock, &p.valueScore);
        if (fields == 6 && addProduct(inv, &p)) loaded++;
        /* bad or duplicate lines are skipped */
    }

    fclose(fp);
    return loaded;
}

int saveProductsToFile(const Inventory *inv, const char *path)
{
    if (inv == NULL || path == NULL) return 0;

    FILE *fp = fopen(path, "w");
    if (fp == NULL) return 0;

    fprintf(fp, "# ID|name|category|price|stock|valueScore\n");
    for (int i = 0; i < inv->count; i++) {
        const Product *p = &inv->items[i];
        fprintf(fp, "%d|%s|%s|%.2f|%d|%.1f\n",
                p->productID, p->name, p->category, p->price, p->stock, p->valueScore);
    }

    fclose(fp);
    return 1;
}

/* ==================================================================
 * Interactive Product Management menu
 * ================================================================== */

void productManagementMenu(Inventory *inv)
{
    if (inv == NULL) return;

    int choice = 0;
    do {
        printf("\n=== PRODUCT MANAGEMENT ===\n");
        printf("1. Add product\n");
        printf("2. Update product\n");
        printf("3. Delete product\n");
        printf("4. Display all products\n");
        printf("5. Back to main menu\n");
        if (!readInt("Select an option: ", &choice)) return;

        if (choice == 1) {
            Product p;
            memset(&p, 0, sizeof p);
            if (!readInt("  Product ID: ", &p.productID)) return;
            if (findProductIndex(inv, p.productID) != -1) {
                printf("A product with that ID already exists.\n");
                continue;
            }
            if (!promptProductDetails(&p)) return;
            printf(addProduct(inv, &p) ? "Product added.\n"
                                       : "Could not add product (check your values).\n");

        } else if (choice == 2) {
            int id;
            if (!readInt("  ID of product to update: ", &id)) return;
            int idx = findProductIndex(inv, id);
            if (idx == -1) { printf("Product not found.\n"); continue; }

            printf("Current record:\n");
            displayProduct(&inv->items[idx]);
            printf("Enter the new details:\n");

            Product p;
            memset(&p, 0, sizeof p);
            p.productID = id;
            if (!promptProductDetails(&p)) return;
            printf(updateProduct(inv, id, &p) ? "Product updated.\n"
                                              : "Could not update product (check your values).\n");

        } else if (choice == 3) {
            int id;
            if (!readInt("  ID of product to delete: ", &id)) return;
            printf(deleteProduct(inv, id) ? "Product deleted.\n"
                                          : "Product not found.\n");

        } else if (choice == 4) {
            displayProducts(inv);

        } else if (choice != 5) {
            printf("Invalid option.\n");
        }
    } while (choice != 5);
}