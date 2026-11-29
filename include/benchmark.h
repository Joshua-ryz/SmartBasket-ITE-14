#ifndef BENCHMARK_H
#define BENCHMARK_H

/* Generates a dataset of "datasetSize" products (100, 500, 1000, 5000, 10000)
 * and prints performance tables for search, sort, hash and optimization. */
void runBenchmarks(int datasetSize);

#endif