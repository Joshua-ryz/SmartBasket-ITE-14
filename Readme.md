# SmartBasket: Product Comparison and Budget Optimization System

A console application written in C. It stores products, searches and sorts them,
retrieves them through a hash table, and chooses products within a shopping budget
using Greedy and Divide-and-Conquer (Meet-in-the-Middle) strategies. It also measures
and compares how the algorithms perform.

## Requirements

- GCC (MinGW-w64 on Windows, or gcc on Linux/macOS)
- Git
- Optional: `make` (`mingw32-make` on Windows)

## Build and run

From the project root (the folder that contains `src/` and `include/`):

```
gcc -Wall -Wextra -std=c11 -Iinclude src/*.c -o SmartBasket
```

| System | Run |
|---|---|
| Linux / macOS / Git Bash | `./SmartBasket` |
| Windows PowerShell | `.\SmartBasket.exe` |

Always run the program from the project root, because it reads `data/products.txt`.

With `make`:

| Command | What it does |
|---|---|
| `make` | Builds `SmartBasket` from every file in `src/` |
| `make run` | Builds, then starts the program |
| `make stubs` | Builds with `stubs/stubs.c` instead of the missing modules |
| `make test` | Builds and runs every `tests/test_*.c` |
| `make clean` | Deletes built files |

`make run`, `make test` and `make clean` use Unix-style commands. On Windows, use Git Bash or WSL for them.

### Building before every module is finished

`stubs/stubs.c` holds temporary placeholder versions of search, sort, hash, optimization
and benchmark. Use it only while those modules are missing:

```
gcc -Wall -Wextra -std=c11 -Iinclude src/main.c src/product.c stubs/stubs.c -o SmartBasket
```

Never compile `stubs.c` together with the real module files. It causes "multiple definition" errors.
When all modules are pushed, delete `stubs/`.

## Project structure

```
SmartBasket/
├── include/        Header files (declarations and shared types)
│   ├── engine.h        Includes every module + shared constants
│   ├── product.h       Product struct + Inventory (shared by everyone)
│   ├── search.h  sort.h  hash.h  optimization.h  benchmark.h
├── src/            Source files (the real code)
│   ├── main.c  product.c  search.c  sort.c  hash.c  optimization.c  benchmark.c
├── tests/          test_search.c  test_sort.c  test_hash.c  test_optimization.c
├── data/           products.txt
├── docs/           Proposal, report, presentation
├── stubs/          Temporary placeholders (delete when modules are done)
├── Makefile
└── README.md
```

The folder name must be lowercase `include`. Linux and macOS treat `Include` and `include` as different folders.

## Who owns what

| Module | Files | Member Contributed|
|---|---|---|
| Searching | `search.h`, `search.c` | Adelin |
| Sorting | `sort.h`, `sort.c` | Lariosa |
| Hash table | `hash.h`, `hash.c` | Collado |
| Budget optimization | `optimization.h`, `optimization.c` | Termoso, Adelin, Lariosa, Collado |
| Product management, menu, integration | `product.*`, `engine.h`, `main.c` | Termoso |
| Benchmarking | `benchmark.h`, `benchmark.c` | Lariosa coordinates, everyone contributes |

## Agreed interfaces

These are the signatures `main.c` calls. If you must change one, tell the group first.

```c
/* search.h  (all return the index, or -1 if not found; comparisons may be NULL) */
int linearSearch(const Product *products, int size, int productID, int *comparisons);
int binarySearch(const Product *products, int size, int productID, int *comparisons);
int searchProduct(const Product *products, int size, int productID, int isSorted);
int linearSearchByName(const Product *products, int size, const char *name, int *comparisons);

/* sort.h  (in place, ascending; stats may be NULL) */
typedef enum { SORT_BY_ID, SORT_BY_NAME, SORT_BY_PRICE, SORT_BY_VALUE, SORT_BY_STOCK } SortCriteria;
typedef struct { long comparisons; long swaps; } SortStats;
void insertionSort(Product *products, int size, SortCriteria criteria, SortStats *stats);
void mergeSort(Product *products, int size, SortCriteria criteria, SortStats *stats);
void heapSort(Product *products, int size, SortCriteria criteria, SortStats *stats);
void quickSort(Product *products, int size, SortCriteria criteria, SortStats *stats);

/* hash.h  (HashTable is opaque; hashInsert copies the product) */
HashTable *createHashTable(int capacity);
int  hashInsert(HashTable *table, const Product *product);          /* 1 ok, 0 fail/duplicate */
int  hashLookup(HashTable *table, int productID, Product *result);  /* 1 found, 0 not found   */
int  hashDelete(HashTable *table, int productID);                   /* 1 deleted, 0 not found */
void freeHashTable(HashTable *table);
void hashPrintStats(const HashTable *table);

/* optimization.h  (0/1 Knapsack; both functions print their own results) */
void greedyOptimization(const Product *products, int size, float budget);
void divideAndConquerOptimization(const Product *products, int size, float budget);

/* benchmark.h */
void runBenchmarks(int datasetSize);   /* 100, 500, 1000, 5000 or 10000 */
```

Execution time is measured in `main.c` with `clock()`. Your module only counts comparisons and swaps.

## Data file format

`data/products.txt` has one product per line:

```
# ID|name|category|price|stock|valueScore
1001|Rice|Grains|60.00|50|10
```

Blank lines and lines starting with `#` are ignored. Product IDs must be unique.

## Team rules

1. Everyone uses the same `Product` struct from `product.h`.
2. Do not edit another member's `.c` or `.h` file without coordinating.
3. Test your module on its own before integration (`tests/test_<module>.c`).
4. Every function must be declared in its header file.
5. Work on your own branch. Do not push unfinished or untested code to `main`.
6. Tell the group when your module is ready for integration.
7. Sorting by price or value must use a copy, so the original inventory order is not changed.
   Binary Search needs data sorted by product ID.

### Git workflow

```
git checkout -b feature/search       # create your branch (use your module name)
git add src/search.c include/search.h
git commit -m "Add linear and binary search"
git push -u origin feature/search    # then open a pull request into main
```

Before you start work each day: `git checkout main`, then `git pull`.

## Module status

- [x] product.c: product management
- [x] main.c: menu and integration
- [ ] search.c
- [ ] sort.c
- [ ] hash.c
- [ ] optimization.c
- [ ] benchmark.c
- [ ] Tests, report, presentation
