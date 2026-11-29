#ifndef PRODUCT_H
#define PRODUCT_H
#include <stdio.h>
#include <string.h>

#define MAX_PRODUCTS 100

typedef struct {
    int productID;
    char name[60];
    char category[30];
    float price;
    int stock;
    float valueScore;
} Product;

// 1. Add a new product
void addProduct(Product products[], int *count) {

    if (*count >= MAX_PRODUCTS) {
        printf("\nProduct list is full!\n");
        return;
    }

    Product newProduct;

    printf("\n========== ADD PRODUCT ==========\n");

    printf("Enter Product ID: ");
    scanf("%d", &newProduct.productID); 

    // Check for duplicate ID
    if (findProductByID(products, *count, newProduct.productID) != -1) {
        printf("Product ID already exists!\n");
        return;
    }

    getchar(); // Clear input buffer

    printf("Enter Product Name: ");
    fgets(newProduct.name, sizeof(newProduct.name), stdin);
    newProduct.name[strcspn(newProduct.name, "\n")] = '\0';

    printf("Enter Category: ");
    fgets(newProduct.category, sizeof(newProduct.category), stdin);
    newProduct.category[strcspn(newProduct.category, "\n")] = '\0';

    printf("Enter Price: ");
    scanf("%f", &newProduct.price);

    printf("Enter Stock Quantity: ");
    scanf("%d", &newProduct.stock);

    printf("Enter Value Score: ");
    scanf("%f", &newProduct.valueScore);

    if (newProduct.price < 0 || newProduct.stock < 0 ||
        newProduct.valueScore < 0) {
        printf("Invalid product information!\n");
        return;
    }

    products[*count] = newProduct;
    (*count)++;

    printf("\nProduct added successfully!\n");
}


// 2. Display all products
void displayProducts(Product products[], int count) {

    if (count == 0) {
        printf("\nNo products available!\n");
        return;
    }

    printf("\n==================== PRODUCT LIST ====================\n");

    printf("%-8s %-20s %-15s %-10s %-8s %-10s\n",
           "ID", "Name", "Category", "Price", "Stock", "Score");

    printf("-------------------------------------------------------\n");

    for (int i = 0; i < count; i++) {

        printf("%-8d %-20s %-15s %-10.2f %-8d %-10.2f\n",
               products[i].productID,
               products[i].name,
               products[i].category,
               products[i].price,
               products[i].stock,
               products[i].valueScore);
    }

    printf("=======================================================\n");
}


// 3. Find a product using its ID
int findProductByID(Product products[], int count, int productID) {

    for (int i = 0; i < count; i++) {

        if (products[i].productID == productID) {
            return i;
        }
    }

    return -1;
}


// 4. Update product information
void updateProduct(Product products[], int count, int productID) {

    int index = findProductByID(products, count, productID);

    if (index == -1) {
        printf("\nProduct not found!\n");
        return;
    }

    printf("\n========== UPDATE PRODUCT ==========\n");

    printf("Product found: %s\n", products[index].name);

    getchar(); // Clear input buffer

    printf("Enter New Product Name: ");
    fgets(products[index].name, sizeof(products[index].name), stdin);
    products[index].name[strcspn(products[index].name, "\n")] = '\0';

    printf("Enter New Category: ");
    fgets(products[index].category, sizeof(products[index].category), stdin);
    products[index].category[strcspn(products[index].category, "\n")] = '\0';

    printf("Enter New Price: ");
    scanf("%f", &products[index].price);

    printf("Enter New Stock: ");
    scanf("%d", &products[index].stock);

    printf("Enter New Value Score: ");
    scanf("%f", &products[index].valueScore);

    if (products[index].price < 0 ||
        products[index].stock < 0 ||
        products[index].valueScore < 0) {

        printf("Invalid values! Please update the product again.\n");
        return;
    }

    printf("\nProduct updated successfully!\n");
}


// 5. Delete a product
void deleteProduct(Product products[], int *count, int productID) {

    int index = findProductByID(products, *count, productID);

    if (index == -1) {
        printf("\nProduct not found!\n");
        return;
    }

    // Shift remaining products to the left
    for (int i = index; i < *count - 1; i++) {
        products[i] = products[i + 1];
    }

    (*count)--;

    printf("\nProduct deleted successfully!\n");
}

#endif