#ifndef PRODUCT_H
#define PRODUCT_H

typedef struct {
    int   productID;      
    char  name[60];       
    char  category[30];   
    float price;          
    int   stock;          
    float valueScore;     
} Product;

typedef struct {
    Product *items;
    int      count;
    int      capacity;
} Inventory;

Inventory *inventoryCreate(int initialCapacity);   
void       inventoryFree(Inventory *inv);
Inventory *inventoryClone(const Inventory *inv);   

int  addProduct(Inventory *inv, const Product *product);
int  updateProduct(Inventory *inv, int productID, const Product *newData);
int  deleteProduct(Inventory *inv, int productID);
int  findProductIndex(const Inventory *inv, int productID);


void displayProduct(const Product *product);
void displayProducts(const Inventory *inv);

int  loadProductsFromFile(Inventory *inv, const char *path); 
int  saveProductsToFile(const Inventory *inv, const char *path);

void productManagementMenu(Inventory *inv);

#endif 