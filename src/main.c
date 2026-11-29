#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "engine.h"

/* ==================================================================
 * Input helpers
 * ================================================================== */

static int readLine(const char *prompt, char *buf, size_t size)
{
    printf("%s", prompt);
    if (fgets(buf, (int)size, stdin) == NULL) { buf[0] = '\0'; return 0; }
    buf[strcspn(buf, "\n")] = '\0';
    return 1;
}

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

/* Ask until the answer is between min and max. If input ends (EOF),
 * return max, which is always the "Back/Exit" option in our menus. */
static int readChoice(const char *prompt, int min, int max)
{
    int v;
    for (;;) {
        if (!readInt(prompt, &v)) return max;
        if (v >= min && v <= max) return v;
        printf("  Please enter a number from %d to %d.\n", min, max);
    }
}

static double elapsedMs(clock_t start, clock_t end)
{
    return (double)(end - start) * 1000.0 / CLOCKS_PER_SEC;
}

static void printProductHeader(void)
{
    printf("%-6s %-24s %-14s %9s %6s %7s\n",
           "ID", "Name", "Category", "Price", "Stock", "Value");
    printf("------------------------------------------------------------------\n");
}

static int readNewProduct(Product *p)
{
    memset(p, 0, sizeof *p);
    if (!readInt("  Product ID: ", &p->productID))                    return 0;
    if (!readLine("  Name      : ", p->name, sizeof p->name))         return 0;
    if (!readLine("  Category  : ", p->category, sizeof p->category)) return 0;
    if (!readFloat("  Price     : ", &p->price))                      return 0;
    if (!readInt("  Stock     : ", &p->stock))                        return 0;
    if (!readFloat("  ValueScore: ", &p->valueScore))                 return 0;
    return 1;
}

/* ==================================================================
 * Startup data
 * ================================================================== */

/* Load data/products.txt. If it is missing or empty, use the five
 * example products from the project handout so the demo still works. */
static void loadInitialData(Inventory *inv)
{
    int loaded = loadProductsFromFile(inv, PRODUCTS_FILE);
    if (loaded > 0) {
        printf("Loaded %d product(s) from %s\n", loaded, PRODUCTS_FILE);
        return;
    }

    printf("Could not load %s. Using the sample products instead.\n", PRODUCTS_FILE);
    const Product sample[] = {
        {1001, "Rice",     "Grains", 60.0f, 50, 10.0f},
        {1002, "Milk",     "Dairy",  45.0f, 30,  8.0f},
        {1003, "Bread",    "Bakery", 35.0f, 40,  7.0f},
        {1004, "Eggs",     "Dairy",  90.0f, 25,  9.0f},
        {1005, "Biscuits", "Snacks", 25.0f, 60,  4.0f}
    };
    for (size_t i = 0; i < sizeof sample / sizeof sample[0]; i++) addProduct(inv, &sample[i]);
}

/* ==================================================================
 * 02 SEARCH PRODUCTS
 * ================================================================== */

static int isSortedByID(const Inventory *inv)
{
    for (int i = 1; i < inv->count; i++) {
        if (inv->items[i - 1].productID > inv->items[i].productID) return 0;
    }
    return 1;
}

static void showSearchResult(const Inventory *inv, int index, int comparisons)
{
    if (index < 0) {
        printf("Product not found.");
    } else {
        printf("Product found at index %d:\n", index);
        printProductHeader();
        displayProduct(&inv->items[index]);
    }
    if (comparisons >= 0) printf("\nComparisons made: %d\n", comparisons);
}

static void searchMenu(Inventory *inv)
{
    int choice;
    do {
        printf("\n=== SEARCH PRODUCTS ===\n");
        printf("Inventory sorted by ID: %s\n", isSortedByID(inv) ? "yes" : "no");
        printf("1. Search by ID (automatic: Binary if sorted, else Linear)\n");
        printf("2. Linear Search by ID\n");
        printf("3. Binary Search by ID (inventory must be sorted by ID)\n");
        printf("4. Search by name (Linear Search)\n");
        printf("5. Sort inventory by ID (so Binary Search can be used)\n");
        printf("6. Back to main menu\n");
        choice = readChoice("Select an option: ", 1, 6);

        int id, idx, comparisons = 0;

        if (choice == 1) {
            if (!readInt("  Product ID to find: ", &id)) return;
            int sorted = isSortedByID(inv);
            idx = searchProduct(inv->items, inv->count, id, sorted);
            printf("Algorithm used: %s\n", sorted ? "Binary Search" : "Linear Search");
            showSearchResult(inv, idx, -1);

        } else if (choice == 2) {
            if (!readInt("  Product ID to find: ", &id)) return;
            idx = linearSearch(inv->items, inv->count, id, &comparisons);
            showSearchResult(inv, idx, comparisons);

        } else if (choice == 3) {
            if (!isSortedByID(inv)) {
                printf("Binary Search needs data sorted by ID. Use option 5 first.\n");
                continue;
            }
            if (!readInt("  Product ID to find: ", &id)) return;
            idx = binarySearch(inv->items, inv->count, id, &comparisons);
            showSearchResult(inv, idx, comparisons);

        } else if (choice == 4) {
            char name[60];
            if (!readLine("  Product name to find: ", name, sizeof name)) return;
            idx = linearSearchByName(inv->items, inv->count, name, &comparisons);
            showSearchResult(inv, idx, comparisons);

        } else if (choice == 5) {
            /* Sorting by ID is the one sort we apply to the real inventory,
             * because Binary Search needs it. Other sorts use copies. */
            mergeSort(inv->items, inv->count, SORT_BY_ID, NULL);
            printf("Inventory is now sorted by product ID.\n");
        }
    } while (choice != 6);
}

/* ==================================================================
 * 03 SORT PRODUCTS
 * ================================================================== */

typedef void (*SortFn)(Product *, int, SortCriteria, SortStats *);

typedef struct {
    const char *name;
    SortFn      run;
} SortAlgo;

static const SortAlgo SORT_ALGOS[4] = {
    {"Insertion Sort", insertionSort},
    {"Merge Sort",     mergeSort},
    {"Heap Sort",      heapSort},
    {"Quick Sort",     quickSort}
};

static const char *CRITERIA_NAMES[5] = {
    "Product ID", "Product name", "Price", "Value score", "Available stock"
};

static SortCriteria chooseCriteria(void)
{
    printf("Sort by:\n");
    for (int i = 0; i < 5; i++) printf("  %d. %s\n", i + 1, CRITERIA_NAMES[i]);
    return (SortCriteria)(readChoice("Select criteria: ", 1, 5) - 1);
}

/* Sort a COPY with one algorithm and return its statistics. */
static Inventory *sortCopy(const Inventory *inv, const SortAlgo *algo,
                           SortCriteria criteria, SortStats *stats, double *ms)
{
    Inventory *copy = inventoryClone(inv);
    if (copy == NULL) return NULL;

    stats->comparisons = 0;
    stats->swaps = 0;

    clock_t start = clock();
    algo->run(copy->items, copy->count, criteria, stats);
    clock_t end = clock();

    *ms = elapsedMs(start, end);
    return copy;
}

static void sortMenu(Inventory *inv)
{
    int choice;
    do {
        printf("\n=== SORT PRODUCTS ===\n");
        printf("1. Insertion Sort\n2. Merge Sort\n3. Heap Sort\n4. Quick Sort\n");
        printf("5. Compare all four algorithms\n");
        printf("6. Back to main menu\n");
        choice = readChoice("Select an option: ", 1, 6);
        if (choice == 6) break;

        if (inv->count == 0) { printf("No products to sort.\n"); continue; }

        SortCriteria criteria = chooseCriteria();
        SortStats stats;
        double ms;

        if (choice >= 1 && choice <= 4) {
            const SortAlgo *algo = &SORT_ALGOS[choice - 1];
            Inventory *copy = sortCopy(inv, algo, criteria, &stats, &ms);
            if (copy == NULL) { printf("Out of memory.\n"); continue; }

            printf("\n%s by %s:\n", algo->name, CRITERIA_NAMES[criteria]);
            displayProducts(copy);
            printf("\nComparisons: %ld | Swaps/Moves: %ld | Time: %.4f ms\n",
                   stats.comparisons, stats.swaps, ms);
            printf("(Your original inventory order was not changed.)\n");
            inventoryFree(copy);

        } else { /* choice == 5: same data, four algorithms */
            printf("\nComparison on %d product(s), sorted by %s:\n",
                   inv->count, CRITERIA_NAMES[criteria]);
            printf("%-16s %14s %14s %12s\n", "Algorithm", "Comparisons", "Swaps/Moves", "Time (ms)");
            printf("------------------------------------------------------------\n");
            for (int i = 0; i < 4; i++) {
                Inventory *copy = sortCopy(inv, &SORT_ALGOS[i], criteria, &stats, &ms);
                if (copy == NULL) { printf("Out of memory.\n"); break; }
                printf("%-16s %14ld %14ld %12.4f\n",
                       SORT_ALGOS[i].name, stats.comparisons, stats.swaps, ms);
                inventoryFree(copy);
            }
        }
    } while (choice != 6);
}

/* ==================================================================
 * 04 HASH MANAGEMENT
 * The hash table is rebuilt from the inventory when this menu opens,
 * so it always matches the product list.
 * ================================================================== */

static HashTable *buildHashTable(const Inventory *inv, int capacity)
{
    if (capacity < 1) capacity = inv->count * 2;
    if (capacity < 11) capacity = 11;

    HashTable *table = createHashTable(capacity);
    if (table == NULL) return NULL;

    for (int i = 0; i < inv->count; i++) hashInsert(table, &inv->items[i]);
    return table;
}

static void hashMenu(Inventory *inv)
{
    int capacity = 0;
    HashTable *table = buildHashTable(inv, 0);
    if (table == NULL) { printf("Could not create the hash table.\n"); return; }
    capacity = inv->count * 2 < 11 ? 11 : inv->count * 2;

    int choice;
    do {
        printf("\n=== HASH MANAGEMENT ===\n");
        printf("Capacity: %d | Products: %d | Load factor: %.2f\n",
               capacity, inv->count, (double)inv->count / capacity);
        printf("1. Insert product\n");
        printf("2. Find product by ID (lookup)\n");
        printf("3. Delete product by ID\n");
        printf("4. Display hash statistics\n");
        printf("5. Rebuild with a different capacity (test load factors)\n");
        printf("6. Back to main menu\n");
        choice = readChoice("Select an option: ", 1, 6);

        if (choice == 1) {
            Product p;
            if (!readNewProduct(&p)) break;
            if (addProduct(inv, &p) && hashInsert(table, &p)) {
                printf("Product inserted.\n");
            } else {
                printf("Could not insert (duplicate ID or invalid values).\n");
            }

        } else if (choice == 2) {
            int id;
            Product found;
            if (!readInt("  Product ID: ", &id)) break;
            if (hashLookup(table, id, &found)) {
                printProductHeader();
                displayProduct(&found);
            } else {
                printf("Product not found in the hash table.\n");
            }

        } else if (choice == 3) {
            int id;
            if (!readInt("  Product ID: ", &id)) break;
            if (hashDelete(table, id)) {
                deleteProduct(inv, id);
                printf("Product deleted.\n");
            } else {
                printf("Product not found.\n");
            }

        } else if (choice == 4) {
            hashPrintStats(table);

        } else if (choice == 5) {
            int newCap;
            if (!readInt("  New capacity (number of buckets): ", &newCap)) break;
            if (newCap < 1) { printf("Capacity must be at least 1.\n"); continue; }
            HashTable *newTable = buildHashTable(inv, newCap);
            if (newTable == NULL) { printf("Could not rebuild.\n"); continue; }
            freeHashTable(table);
            table = newTable;
            capacity = newCap;
            printf("Rebuilt. Load factor is now %.2f\n", (double)inv->count / capacity);
        }
    } while (choice != 6);

    freeHashTable(table);
}

/* ==================================================================
 * 05 SHOPPING CART
 * ================================================================== */

typedef struct {
    int productID;
    int quantity;
} CartItem;

typedef struct {
    CartItem items[MAX_CART_ITEMS];
    int count;
} Cart;

static int findInCart(const Cart *cart, int productID)
{
    for (int i = 0; i < cart->count; i++) {
        if (cart->items[i].productID == productID) return i;
    }
    return -1;
}

/* Totals use the live price in the inventory. Items whose product was
 * deleted are skipped. */
static void cartTotals(const Cart *cart, const Inventory *inv, float *cost, float *value)
{
    *cost = 0.0f;
    *value = 0.0f;
    for (int i = 0; i < cart->count; i++) {
        int idx = findProductIndex(inv, cart->items[i].productID);
        if (idx < 0) continue;
        *cost  += inv->items[idx].price      * cart->items[i].quantity;
        *value += inv->items[idx].valueScore * cart->items[i].quantity;
    }
}

static void cartView(const Cart *cart, const Inventory *inv)
{
    if (cart->count == 0) { printf("Your shopping cart is empty.\n"); return; }

    printf("%-6s %-24s %9s %5s %10s\n", "ID", "Name", "Price", "Qty", "Subtotal");
    printf("----------------------------------------------------------\n");
    for (int i = 0; i < cart->count; i++) {
        int idx = findProductIndex(inv, cart->items[i].productID);
        if (idx < 0) {
            printf("%-6d (no longer available)\n", cart->items[i].productID);
            continue;
        }
        const Product *p = &inv->items[idx];
        printf("%-6d %-24s %9.2f %5d %10.2f\n", p->productID, p->name, p->price,
               cart->items[i].quantity, p->price * cart->items[i].quantity);
    }
    float cost, value;
    cartTotals(cart, inv, &cost, &value);
    printf("----------------------------------------------------------\n");
    printf("Total cost: %.2f | Total value score: %.1f\n", cost, value);
}

static void cartAdd(Cart *cart, const Inventory *inv)
{
    int id, qty;
    if (!readInt("  Product ID to add: ", &id)) return;

    int idx = findProductIndex(inv, id);
    if (idx < 0) { printf("Product not found.\n"); return; }

    if (!readInt("  Quantity: ", &qty)) return;
    if (qty < 1) { printf("Quantity must be at least 1.\n"); return; }

    int line = findInCart(cart, id);
    int already = (line >= 0) ? cart->items[line].quantity : 0;
    if (already + qty > inv->items[idx].stock) {
        printf("Not enough stock (available: %d, already in cart: %d).\n",
               inv->items[idx].stock, already);
        return;
    }

    if (line >= 0) {
        cart->items[line].quantity += qty;
    } else {
        if (cart->count >= MAX_CART_ITEMS) { printf("Cart is full.\n"); return; }
        cart->items[cart->count].productID = id;
        cart->items[cart->count].quantity = qty;
        cart->count++;
    }
    printf("Added %d x %s to the cart.\n", qty, inv->items[idx].name);
}

static void cartRemove(Cart *cart)
{
    int id, qty;
    if (!readInt("  Product ID to remove: ", &id)) return;

    int line = findInCart(cart, id);
    if (line < 0) { printf("That product is not in the cart.\n"); return; }

    if (!readInt("  Quantity to remove (0 = remove all): ", &qty)) return;
    if (qty <= 0 || qty >= cart->items[line].quantity) {
        for (int i = line; i < cart->count - 1; i++) cart->items[i] = cart->items[i + 1];
        cart->count--;
        printf("Product removed from the cart.\n");
    } else {
        cart->items[line].quantity -= qty;
        printf("Quantity reduced to %d.\n", cart->items[line].quantity);
    }
}

static void cartMenu(Cart *cart, const Inventory *inv)
{
    int choice;
    do {
        printf("\n=== SHOPPING CART ===\n");
        printf("1. Add product\n");
        printf("2. Remove product\n");
        printf("3. View cart and total\n");
        printf("4. Check total against a budget\n");
        printf("5. Clear cart\n");
        printf("6. Back to main menu\n");
        choice = readChoice("Select an option: ", 1, 6);

        if (choice == 1) {
            cartAdd(cart, inv);
        } else if (choice == 2) {
            cartRemove(cart);
        } else if (choice == 3) {
            cartView(cart, inv);
        } else if (choice == 4) {
            float budget, cost, value;
            if (!readFloat("  Budget: ", &budget)) return;
            cartTotals(cart, inv, &cost, &value);
            printf("Cart total: %.2f\n", cost);
            if (cost <= budget) printf("Within budget. Remaining: %.2f\n", budget - cost);
            else                printf("OVER budget by %.2f\n", cost - budget);
        } else if (choice == 5) {
            cart->count = 0;
            printf("Cart cleared.\n");
        }
    } while (choice != 6);
}

/* ==================================================================
 * 06 BUDGET OPTIMIZER
 * ================================================================== */

static void timedGreedy(const Product *items, int n, float budget)
{
    printf("\n--- GREEDY (value-to-price ratio) ---\n");
    clock_t start = clock();
    greedyOptimization(items, n, budget);
    clock_t end = clock();
    printf("Greedy execution time: %.4f ms\n", elapsedMs(start, end));
}

static void timedDivideAndConquer(const Product *items, int n, float budget)
{
    printf("\n--- DIVIDE-AND-CONQUER (Meet-in-the-Middle) ---\n");
    clock_t start = clock();
    divideAndConquerOptimization(items, n, budget);
    clock_t end = clock();
    printf("Divide-and-Conquer execution time: %.4f ms\n", elapsedMs(start, end));
}

static void optimizerMenu(const Inventory *inv)
{
    if (inv->count == 0) { printf("No products available to optimize.\n"); return; }

    int choice;
    do {
        printf("\n=== BUDGET OPTIMIZER ===\n");
        printf("1. Greedy\n");
        printf("2. Divide-and-Conquer (Meet-in-the-Middle)\n");
        printf("3. Run both and compare\n");
        printf("4. Back to main menu\n");
        choice = readChoice("Select an option: ", 1, 4);
        if (choice == 4) break;

        float budget;
        if (!readFloat("Enter your budget: ", &budget)) return;
        if (budget <= 0.0f) { printf("Budget must be greater than zero.\n"); continue; }

        /* Meet-in-the-Middle is exponential in n/2, so it only receives
         * the first MAX_DC_ITEMS products. When comparing, Greedy gets the
         * SAME candidates so the experiment is fair. */
        int n = inv->count;
        int limited = (n > MAX_DC_ITEMS) ? MAX_DC_ITEMS : n;

        if (choice == 1) {
            timedGreedy(inv->items, n, budget);
        } else {
            if (limited < n) {
                printf("Note: Divide-and-Conquer uses only the first %d of %d products.\n",
                       limited, n);
            }
            if (choice == 2) {
                timedDivideAndConquer(inv->items, limited, budget);
            } else {
                printf("Candidates: %d products | Budget: %.2f\n", limited, budget);
                timedGreedy(inv->items, limited, budget);
                timedDivideAndConquer(inv->items, limited, budget);
                printf("\nGreedy is a heuristic (not always optimal). Meet-in-the-Middle\n"
                       "finds the best total value for the 0/1 model.\n");
            }
        }
    } while (choice != 4);
}

/* ==================================================================
 * 07 ALGORITHM BENCHMARK
 * ================================================================== */

static void benchmarkMenu(void)
{
    static const int sizes[5] = {100, 500, 1000, 5000, 10000};
    int choice;
    do {
        printf("\n=== ALGORITHM BENCHMARK ===\n");
        printf("1. Small       (100 products)\n");
        printf("2. Medium      (500 products)\n");
        printf("3. Large       (1,000 products)\n");
        printf("4. Extra Large (5,000 products)\n");
        printf("5. Stress Test (10,000 products)\n");
        printf("6. Run all sizes\n");
        printf("7. Back to main menu\n");
        choice = readChoice("Select an option: ", 1, 7);

        if (choice >= 1 && choice <= 5) {
            runBenchmarks(sizes[choice - 1]);
        } else if (choice == 6) {
            for (int i = 0; i < 5; i++) runBenchmarks(sizes[i]);
        }
    } while (choice != 7);
}

/* ==================================================================
 * MAIN MENU
 * ================================================================== */

static void printMainMenu(void)
{
    printf("\n==================================================\n");
    printf("                   SMARTBASKET\n");
    printf("      PRODUCT COMPARISON & BUDGET OPTIMIZATION\n");
    printf("==================================================\n");
    printf(" MAIN MENU\n");
    printf(" 01  Product Management   Add, edit, delete, view\n");
    printf(" 02  Search Products      Linear and Binary Search\n");
    printf(" 03  Sort Products        Four sorting algorithms\n");
    printf(" 04  Hash Management      Insert, lookup, delete\n");
    printf(" 05  Shopping Cart        Create and manage lists\n");
    printf(" 06  Budget Optimizer     Greedy and Divide-and-Conquer\n");
    printf(" 07  Algorithm Benchmark  Performance comparison\n");
    printf(" 08  Exit                 Close application\n");
    printf("--------------------------------------------------\n");
}

int main(void)
{
    Inventory *inv = inventoryCreate(32);
    if (inv == NULL) {
        fprintf(stderr, "Fatal: could not allocate the inventory.\n");
        return 1;
    }
    loadInitialData(inv);

    Cart cart;
    cart.count = 0;

    int choice;
    do {
        printMainMenu();
        choice = readChoice("Select an option: ", 1, 8);

        switch (choice) {
            case 1: productManagementMenu(inv);  break;
            case 2: searchMenu(inv);             break;
            case 3: sortMenu(inv);               break;
            case 4: hashMenu(inv);               break;
            case 5: cartMenu(&cart, inv);        break;
            case 6: optimizerMenu(inv);          break;
            case 7: benchmarkMenu();             break;
            default: break;
        }
    } while (choice != 8);

    char answer[16];
    readLine("Save product changes to file? (y/n): ", answer, sizeof answer);
    if (answer[0] == 'y' || answer[0] == 'Y') {
        printf(saveProductsToFile(inv, PRODUCTS_FILE) ? "Saved to %s\n"
                                                      : "Could not save to %s\n",
               PRODUCTS_FILE);
    }

    inventoryFree(inv);
    printf("Goodbye!\n");
    return 0;
}