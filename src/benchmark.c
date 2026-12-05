/* benchmark.c: measures and compares the algorithms of SmartBasket.
 *
 * runBenchmarks(n) builds a reproducible dataset of n products (same seed
 * every time) and measures:
 *   1. Searching      Linear vs Binary          (comparisons, time)
 *   2. Sorting        4 algorithms, 3 input orders (comparisons, swaps, time, correctness)
 *   3. Hashing        4 load factors            (probes, time)
 *   4. Optimization   Greedy vs Meet-in-the-Middle (cost, value, time)
 *   5. Memory         estimated sizes
 *
 * Time is measured with clock(). Because clock() is coarse (about 1 ms on
 * Windows), fast operations are repeated many times and the average is shown.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include "engine.h"

#define SEARCH_QUERIES             2000
#define SEARCH_TARGET_COMPARISONS  10000000L
#define SORT_TARGET_WORK           20000
#define HASH_LOOKUPS               200000
#define RNG_SEED                   2463534242u

/* ==================================================================
 * Small helpers
 * ================================================================== */

/* Our own random generator, so every computer gets the same dataset
 * (rand() gives different numbers on different systems). */
static uint32_t g_rng = RNG_SEED;

static uint32_t nextRand(void)
{
    uint32_t x = g_rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_rng = x;
    return x;
}

static int randRange(int lo, int hi)   /* inclusive */
{
    return lo + (int)(nextRand() % (uint32_t)(hi - lo + 1));
}

static double elapsedMs(clock_t start, clock_t end)
{
    return (double)(end - start) * 1000.0 / CLOCKS_PER_SEC;
}

static int ceilLog2(int n)
{
    int k = 0;
    int v = 1;
    while (v < n) { v <<= 1; k++; }
    return k;
}

static int cmpPriceForQsort(const void *a, const void *b)
{
    float x = ((const Product *)a)->price;
    float y = ((const Product *)b)->price;
    return (x > y) - (x < y);
}

static int isSortedByID(const Product *p, int n)
{
    for (int i = 1; i < n; i++) if (p[i - 1].productID > p[i].productID) return 0;
    return 1;
}

static int isSortedByPrice(const Product *p, int n)
{
    for (int i = 1; i < n; i++) if (p[i - 1].price > p[i].price) return 0;
    return 1;
}

/* ==================================================================
 * Dataset generation
 * ================================================================== */

static const char *CATEGORIES[8] = {
    "Grains", "Dairy", "Bakery", "Snacks", "Drinks", "Produce", "Meat", "Household"
};

/* IDs are 1000 .. 1000+n-1 in random order, so the data starts UNSORTED. */
static void generateDataset(Product *p, int n)
{
    for (int i = 0; i < n; i++) {
        memset(&p[i], 0, sizeof(Product));
        p[i].productID = 1000 + i;
        snprintf(p[i].name, sizeof p[i].name, "Product %d", i + 1);
        snprintf(p[i].category, sizeof p[i].category, "%s", CATEGORIES[randRange(0, 7)]);
        p[i].price = (float)randRange(500, 50000) / 100.0f;   /* 5.00 .. 500.00 */
        p[i].stock = randRange(0, 200);
        p[i].valueScore = (float)randRange(10, 100) / 10.0f;  /* 1.0 .. 10.0   */
    }

    for (int i = n - 1; i > 0; i--) {   /* Fisher-Yates shuffle */
        int j = randRange(0, i);
        Product tmp = p[i];
        p[i] = p[j];
        p[j] = tmp;
    }
}

/* ==================================================================
 * 1. Searching
 * ================================================================== */

typedef int (*IdSearchFn)(const Product *, int, int, int *);

static void benchSearchRow(const char *name, const char *queryType, IdSearchFn fn,
                           const Product *data, int n, const int *ids, int q,
                           int estComparisons, int expectFound, const char *theory)
{
    if (estComparisons < 1) estComparisons = 1;

    long rounds = SEARCH_TARGET_COMPARISONS / ((long)q * estComparisons);
    if (rounds < 1) rounds = 1;

    long totalCalls = rounds * q;
    long totalComparisons = 0;
    long wrong = 0;

    clock_t t0 = clock();
    for (long r = 0; r < rounds; r++) {
        for (int i = 0; i < q; i++) {
            int c = 0;
            int idx = fn(data, n, ids[i], &c);
            totalComparisons += c;
            if (expectFound) {
                if (idx < 0 || idx >= n || data[idx].productID != ids[i]) wrong++;
            } else if (idx != -1) {
                wrong++;
            }
        }
    }
    clock_t t1 = clock();

    double ms = elapsedMs(t0, t1);
    printf("%-14s %-10s %15.2f %19.4f   %s\n", name, queryType,
           (double)totalComparisons / (double)totalCalls,
           ms * 1000.0 / (double)totalCalls, theory);
    if (wrong > 0) printf("  WARNING: %ld wrong answer(s) from %s (%s)\n", wrong, name, queryType);
}

static void benchSearch(const Product *data, Product *aux, int n)
{
    printf("\n--- 1. SEARCHING (%d queries per case) ---\n", SEARCH_QUERIES);

    int *hitIds  = malloc(SEARCH_QUERIES * sizeof(int));
    int *missIds = malloc(SEARCH_QUERIES * sizeof(int));
    if (hitIds == NULL || missIds == NULL) {
        printf("Out of memory.\n");
        free(hitIds);
        free(missIds);
        return;
    }

    for (int i = 0; i < SEARCH_QUERIES; i++) {
        hitIds[i]  = data[randRange(0, n - 1)].productID;  /* exists     */
        missIds[i] = 1000 + n + i;                         /* never exists */
    }

    /* Binary Search needs data sorted by ID, so sort a copy with mergeSort. */
    memcpy(aux, data, (size_t)n * sizeof(Product));
    mergeSort(aux, n, SORT_BY_ID, NULL);
    int binaryOK = isSortedByID(aux, n);

    char theory[48];
    printf("%-14s %-10s %15s %19s   %s\n", "Algorithm", "Query", "Avg comparisons", "Time per query (us)", "Expected");
    printf("---------------------------------------------------------------------------\n");

    snprintf(theory, sizeof theory, "about n/2 = %d", n / 2);
    benchSearchRow("Linear Search", "found", linearSearch, data, n, hitIds, SEARCH_QUERIES, n / 2, 1, theory);
    snprintf(theory, sizeof theory, "n = %d", n);
    benchSearchRow("Linear Search", "not found", linearSearch, data, n, missIds, SEARCH_QUERIES, n, 0, theory);

    if (binaryOK) {
        snprintf(theory, sizeof theory, "about log2(n) = %d", ceilLog2(n));
        benchSearchRow("Binary Search", "found", binarySearch, aux, n, hitIds, SEARCH_QUERIES, ceilLog2(n) + 1, 1, theory);
        benchSearchRow("Binary Search", "not found", binarySearch, aux, n, missIds, SEARCH_QUERIES, ceilLog2(n) + 1, 0, theory);
    } else {
        printf("Binary Search skipped: mergeSort(SORT_BY_ID) did not produce sorted data.\n");
    }

    free(hitIds);
    free(missIds);
}

/* ==================================================================
 * 2. Sorting
 * ================================================================== */

typedef void (*SortFn)(Product *, int, SortCriteria, SortStats *);

typedef struct {
    const char *name;
    SortFn      run;
    const char *extraSpace;
} SortEntry;

static const SortEntry SORT_LIST[4] = {
    {"Insertion Sort", insertionSort, "O(1)"},
    {"Merge Sort",     mergeSort,     "O(n)"},
    {"Heap Sort",      heapSort,      "O(1)"},
    {"Quick Sort",     quickSort,     "O(log n)"}
};

static void benchSortScenario(const char *scenario, const Product *src, Product *work, int n)
{
    int reps = SORT_TARGET_WORK / n;
    if (reps < 1) reps = 1;
    size_t bytes = (size_t)n * sizeof(Product);

    /* Time the copying alone, so we can subtract it from the sort time. */
    clock_t b0 = clock();
    for (int r = 0; r < reps; r++) memcpy(work, src, bytes);
    clock_t b1 = clock();
    double baseline = elapsedMs(b0, b1);

    for (int a = 0; a < 4; a++) {
        SortStats st = {0, 0};

        clock_t t0 = clock();
        for (int r = 0; r < reps; r++) {
            memcpy(work, src, bytes);   /* every run gets an identical copy */
            st.comparisons = 0;
            st.swaps = 0;
            SORT_LIST[a].run(work, n, SORT_BY_PRICE, &st);
        }
        clock_t t1 = clock();

        double ms = (elapsedMs(t0, t1) - baseline) / reps;
        if (ms < 0.0) ms = 0.0;

        printf("%-15s %-9s %13ld %13ld %11.4f  %-8s %s\n",
               SORT_LIST[a].name, scenario, st.comparisons, st.swaps, ms,
               SORT_LIST[a].extraSpace, isSortedByPrice(work, n) ? "yes" : "NO (BUG)");
    }
}

static void benchSort(const Product *data, Product *work, Product *aux, int n)
{
    printf("\n--- 2. SORTING (by price; every algorithm gets an identical copy) ---\n");
    printf("%-15s %-9s %13s %13s %11s  %-8s %s\n",
           "Algorithm", "Input", "Comparisons", "Swaps/Moves", "Time (ms)", "Space", "Sorted?");
    printf("-----------------------------------------------------------------------------------------\n");

    benchSortScenario("Random", data, work, n);

    memcpy(aux, data, (size_t)n * sizeof(Product));
    qsort(aux, (size_t)n, sizeof(Product), cmpPriceForQsort);   /* independent of the group's sorts */
    benchSortScenario("Sorted", aux, work, n);

    for (int i = 0; i < n / 2; i++) {
        Product tmp = aux[i];
        aux[i] = aux[n - 1 - i];
        aux[n - 1 - i] = tmp;
    }
    benchSortScenario("Reverse", aux, work, n);

    printf("Sorted input = best case for Insertion Sort; Reverse = its worst case.\n");
}

/* ==================================================================
 * 3. Hashing
 * ================================================================== */

static void benchHash(const Product *data, int n)
{
    static const double LOAD_FACTORS[4] = {0.25, 0.50, 0.75, 0.90};

    printf("\n--- 3. HASH TABLE (Separate Chaining; average probes per operation) ---\n");
    printf("%-6s %9s %8s %8s %10s %8s %9s %12s\n",
           "Load", "Capacity", "Insert", "Found", "Not found", "Delete", "Longest", "Lookup (us)");
    printf("%-6s %9s %8s %8s %10s %8s %9s %12s\n",
           "factor", "", "", "", "", "", "chain", "");
    printf("--------------------------------------------------------------------------------\n");

    for (int f = 0; f < 4; f++) {
        int capacity = (int)((double)n / LOAD_FACTORS[f] + 0.5);
        if (capacity < 1) capacity = 1;

        HashTable *table = createHashTable(capacity);
        if (table == NULL) { printf("%-6.2f could not create table\n", LOAD_FACTORS[f]); continue; }

        HashStats st;
        Product out;

        /* Insert every product. */
        hashResetProbes(table);
        int inserted = 0;
        for (int i = 0; i < n; i++) if (hashInsert(table, &data[i])) inserted++;
        hashGetStats(table, &st);
        double insertProbes = (double)st.probes / n;
        int longest = st.longestChain;

        /* Successful lookups (the time is measured here). */
        hashResetProbes(table);
        long found = 0;
        clock_t t0 = clock();
        for (long k = 0; k < HASH_LOOKUPS; k++) {
            if (hashLookup(table, data[k % n].productID, &out)) found++;
        }
        clock_t t1 = clock();
        hashGetStats(table, &st);
        double foundProbes = (double)st.probes / HASH_LOOKUPS;
        double lookupUs = elapsedMs(t0, t1) * 1000.0 / HASH_LOOKUPS;

        /* Unsuccessful lookups (IDs that were never inserted). */
        hashResetProbes(table);
        long missFound = 0;
        for (long k = 0; k < HASH_LOOKUPS; k++) {
            if (hashLookup(table, 1000 + n + (int)(k % n), &out)) missFound++;
        }
        hashGetStats(table, &st);
        double missProbes = (double)st.probes / HASH_LOOKUPS;

        /* Delete half of the products. */
        int toDelete = n / 2 < 1 ? 1 : n / 2;
        hashResetProbes(table);
        int deleted = 0;
        for (int i = 0; i < toDelete; i++) if (hashDelete(table, data[i].productID)) deleted++;
        hashGetStats(table, &st);
        double deleteProbes = (double)st.probes / toDelete;

        printf("%-6.2f %9d %8.2f %8.2f %10.2f %8.2f %9d %12.4f\n",
               LOAD_FACTORS[f], capacity, insertProbes, foundProbes, missProbes,
               deleteProbes, longest, lookupUs);

        if (inserted != n)           printf("  WARNING: only %d of %d products were inserted\n", inserted, n);
        if (found != HASH_LOOKUPS)   printf("  WARNING: %ld lookups of existing IDs failed\n", HASH_LOOKUPS - found);
        if (missFound != 0)          printf("  WARNING: %ld missing IDs were reported as found\n", missFound);
        if (deleted != toDelete)     printf("  WARNING: only %d of %d deletes worked\n", deleted, toDelete);

        freeHashTable(table);
    }
    printf("Probes = key comparisons. Lower load factor = shorter chains = fewer probes.\n");
}

/* ==================================================================
 * 4. Budget optimization
 * ================================================================== */

static void benchOptimization(const Product *data, int n)
{
    static const int CANDIDATES[4] = {10, 20, 30, 40};

    printf("\n--- 4. BUDGET OPTIMIZATION (Greedy vs Meet-in-the-Middle) ---\n");
    printf("Candidates = first m products of the dataset; budget = 50%% of their total price.\n");
    printf("Meet-in-the-Middle grows like 2^(m/2), so it is only tested up to %d products.\n", MAX_DC_ITEMS);
    printf("%3s %9s | %9s %7s %9s | %9s %7s %9s | %s\n",
           "m", "Budget", "G.cost", "G.value", "G.ms", "D.cost", "D.value", "D.ms", "Check");
    printf("--------------------------------------------------------------------------------------\n");

    for (int c = 0; c < 4; c++) {
        int m = CANDIDATES[c];
        if (m > n || m > MAX_DC_ITEMS) break;

        float totalPrice = 0.0f;
        for (int i = 0; i < m; i++) totalPrice += data[i].price;
        float budget = totalPrice * 0.5f;

        int greedyReps = 1000;
        int dcReps = (m <= 10) ? 200 : (m <= 20) ? 20 : 1;
        OptResult g = {0, 0.0f, 0.0f};
        OptResult d = {0, 0.0f, 0.0f};

        clock_t t0 = clock();
        for (int r = 0; r < greedyReps; r++) g = greedySelect(data, m, budget);
        clock_t t1 = clock();
        double greedyMs = elapsedMs(t0, t1) / greedyReps;

        t0 = clock();
        for (int r = 0; r < dcReps; r++) d = meetInTheMiddleSelect(data, m, budget);
        t1 = clock();
        double dcMs = elapsedMs(t0, t1) / dcReps;

        const char *check = "OK";
        if (g.totalCost > budget + 0.01f || d.totalCost > budget + 0.01f) check = "BUDGET EXCEEDED (BUG)";
        else if (d.totalValue + 0.001f < g.totalValue)                   check = "D&C WORSE THAN GREEDY (BUG)";
        else if (d.totalValue > g.totalValue + 0.001f)                   check = "OK (D&C found better)";

        printf("%3d %9.2f | %9.2f %7.1f %9.4f | %9.2f %7.1f %9.4f | %s\n",
               m, budget, g.totalCost, g.totalValue, greedyMs,
               d.totalCost, d.totalValue, dcMs, check);
    }
    printf("Greedy is a heuristic. Meet-in-the-Middle is optimal for the 0/1 model,\n"
           "so its value must always be at least Greedy's.\n");
}

/* ==================================================================
 * 5. Memory (estimates)
 * ================================================================== */

static void printMemory(int n)
{
    double kb = (double)n * (double)sizeof(Product) / 1024.0;
    printf("\n--- 5. MEMORY (estimated) ---\n");
    printf("Size of one Product: %lu bytes\n", (unsigned long)sizeof(Product));
    printf("Dataset (%d products): %.1f KB\n", n, kb);
    printf("Merge Sort needs about one extra copy: ~%.1f KB. The other sorts need almost none.\n", kb);
}

/* ==================================================================
 * Public entry point
 * ================================================================== */

void runBenchmarks(int datasetSize)
{
    int n = datasetSize;
    if (n < 10 || n > 100000) {
        printf("Dataset size must be between 10 and 100000.\n");
        return;
    }

    Product *data = malloc((size_t)n * sizeof(Product));
    Product *work = malloc((size_t)n * sizeof(Product));
    Product *aux  = malloc((size_t)n * sizeof(Product));
    if (data == NULL || work == NULL || aux == NULL) {
        printf("Out of memory.\n");
        free(data);
        free(work);
        free(aux);
        return;
    }

    g_rng = RNG_SEED;   /* same dataset every time */
    generateDataset(data, n);

    printf("\n==========================================================\n");
    printf(" SMARTBASKET BENCHMARK: %d products\n", n);
    printf("==========================================================\n");

    benchSearch(data, aux, n);
    benchSort(data, work, aux, n);
    benchHash(data, n);
    benchOptimization(data, n);
    printMemory(n);

    printf("\nTimes use clock() and are averaged over repeated runs.\n");

    free(data);
    free(work);
    free(aux);
}