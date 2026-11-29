#ifndef PRODUCT_H
#define PRODUCT_H

/* ------------------------------------------------------------------
 * Shared Product structure (everyone in the group uses this exact one)
 * ------------------------------------------------------------------ */
typedef struct {
    int   productID;      /* Unique product identifier            */
    char  name[60];       /* Product name                         */
    char  category[30];   /* Product classification               */
    float price;          /* Product selling price                */
    int   stock;          /* Available inventory                  */
    float valueScore;     /* Purchasing preference/usefulness     */
} Product;

/* ------------------------------------------------------------------
 * Inventory: a growable array of Products.
 * Other modules read inv->items (the array) and inv->count (the size),
 * which matches their (const Product *products, int size) functions.
 * ------------------------------------------------------------------ */
typedef struct {
    Product *items;
    int      count;
    int      capacity;
} Inventory;

/* Create / destroy */
Inventory *inventoryCreate(int initialCapacity);   /* <= 0 uses a default */
void       inventoryFree(Inventory *inv);
Inventory *inventoryClone(const Inventory *inv);   /* independent copy    */

/* Core operations (return 1 on success, 0 on failure unless stated) */
int  addProduct(Inventory *inv, const Product *product);
int  updateProduct(Inventory *inv, int productID, const Product *newData);
int  deleteProduct(Inventory *inv, int productID);
int  findProductIndex(const Inventory *inv, int productID); /* -1 if none */

/* Display */
void displayProduct(const Product *product);
void displayProducts(const Inventory *inv);

/* File handling: one product per line -> ID|name|category|price|stock|value */
int  loadProductsFromFile(Inventory *inv, const char *path); /* count loaded, -1 on error */
int  saveProductsToFile(const Inventory *inv, const char *path);

/* Interactive menu used by main.c for "01 Product Management" */
void productManagementMenu(Inventory *inv);

#endif /* PRODUCT_H */