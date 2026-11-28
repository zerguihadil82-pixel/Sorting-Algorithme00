/* ============================================================================
 * Author   : Zergui Hadil
 * Course   : Algorithms and Data Structures
 * Standard : C11
 * File     : main.c
 * ============================================================================ */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum {
    TRIAL_COUNT       = 5,
    RAND_SEED_VALUE   = 314,
    ARRAY_LIMIT       = 100000,
    DEMO_FULL_SIZE    = 100000,
    QUAD_SKIP_LIMIT   = 50000,
    DEMO_QUAD_SIZE    = 10000
};

typedef enum {
    KIND_RANDOM = 0,
    KIND_SORTED,
    KIND_REVERSED,
    KIND_DUPLICATES
} DataKind;

typedef enum {
    ALGO_BUBBLE = 0,
    ALGO_SELECTION,
    ALGO_INSERTION,
    ALGO_MERGE,
    ALGO_QUICK,
    ALGO_COUNT
} AlgoId;

typedef struct {
    double mean_ms;
    double peak_kb;
    bool   sorted_ok;
} TrialSummary;

/* Heap accounting state for auxiliary buffers created inside sort routines */
typedef struct {
    size_t current_bytes;
    size_t peak_bytes;
} HeapMeter;

static HeapMeter g_meter = {0u, 0u};
static int g_input_pool[ARRAY_LIMIT];
static int g_work_pool[ARRAY_LIMIT];

static const char *algo_label(AlgoId id)
{
    switch (id) {
        case ALGO_BUBBLE:    return "Bubble Sort";
        case ALGO_SELECTION: return "Selection Sort";
        case ALGO_INSERTION: return "Insertion Sort";
        case ALGO_MERGE:     return "Merge Sort";
        case ALGO_QUICK:     return "Quick Sort";
        default:             return "Unknown";
    }
}

static const char *kind_label(DataKind kind)
{
    switch (kind) {
        case KIND_RANDOM:     return "random";
        case KIND_SORTED:     return "sorted";
        case KIND_REVERSED:   return "reverse";
        case KIND_DUPLICATES: return "duplicates";
        default:             return "unknown";
    }
}

/* --- Heap Accounting Helpers ---------------------------------------------- */

static void meter_reset(void)
{
    g_meter.current_bytes = 0u;
    g_meter.peak_bytes    = 0u;
}

static int *meter_malloc_ints(int count)
{
    size_t bytes = (size_t)count * sizeof(int);
    int *mem = (int *)malloc(bytes);
    if (!mem) {
        fprintf(stderr, "Memory allocation failed for %d elements.\n", count);
        exit(EXIT_FAILURE);
    }
    g_meter.current_bytes += bytes;
    if (g_meter.current_bytes > g_meter.peak_bytes) {
        g_meter.peak_bytes = g_meter.current_bytes;
    }
    return mem;
}

static void meter_free_ints(int *mem, int count)
{
    size_t bytes = (size_t)count * sizeof(int);
    if (g_meter.current_bytes >= bytes) {
        g_meter.current_bytes -= bytes;
    } else {
        g_meter.current_bytes = 0u;
    }
    free(mem);
}

/* --- Sorting Algorithms --------------------------------------------------- */

static void swap_int(int *a, int *b)
{
    int tmp = *a;
    *a = *b;
    *b = tmp;
}

static void run_bubble(int *vec, int n)
{
    for (int pass = 0; pass < n - 1; ++pass) {
        bool swapped = false;
        for (int i = 0; i < n - 1 - pass; ++i) {
            if (vec[i] > vec[i + 1]) {
                swap_int(&vec[i], &vec[i + 1]);
                swapped = true;
            }
        }
        if (!swapped) {
            break;
        }
    }
}

static void run_selection(int *vec, int n)
{
    for (int i = 0; i < n - 1; ++i) {
        int min_idx = i;
        for (int j = i + 1; j < n; ++j) {
            if (vec[j] < vec[min_idx]) {
                min_idx = j;
            }
        }
        if (min_idx != i) {
            swap_int(&vec[i], &vec[min_idx]);
        }
    }
}

static void run_insertion(int *vec, int n)
{
    for (int i = 1; i < n; ++i) {
        int key = vec[i];
        int pos = i - 1;
        while (pos >= 0 && vec[pos] > key) {
            vec[pos + 1] = vec[pos];
            --pos;
        }
        vec[pos + 1] = key;
    }
}

static void merge_segments(int *vec, int *scratch, int left, int mid, int right)
{
    int i = left;
    int j = mid + 1;
    int k = left;

    while (i <= mid && j <= right) {
        if (vec[i] <= vec[j]) {
            scratch[k++] = vec[i++];
        } else {
            scratch[k++] = vec[j++];
        }
    }
    while (i <= mid) {
        scratch[k++] = vec[i++];
    }
    while (j <= right) {
        scratch[k++] = vec[j++];
    }
    for (int idx = left; idx <= right; ++idx) {
        vec[idx] = scratch[idx];
    }
}

static void merge_sort_rec(int *vec, int *scratch, int left, int right)
{
    if (left >= right) {
        return;
    }
    int mid = left + (right - left) / 2;
    merge_sort_rec(vec, scratch, left, mid);
    merge_sort_rec(vec, scratch, mid + 1, right);
    merge_segments(vec, scratch, left, mid, right);
}

static void run_merge(int *vec, int n)
{
    if (n <= 1) {
        return;
    }
    int *scratch = meter_malloc_ints(n);
    merge_sort_rec(vec, scratch, 0, n - 1);
    meter_free_ints(scratch, n);
}

/* Median-of-three pivot + Hoare partition + smaller-side recursion */
static int select_pivot_index(const int *vec, int lo, int hi)
{
    int mid = lo + (hi - lo) / 2;
    if (vec[lo] > vec[mid]) {
        if (vec[mid] > vec[hi]) return mid;
        return (vec[lo] > vec[hi]) ? hi : lo;
    }
    if (vec[lo] > vec[hi]) return lo;
    return (vec[mid] > vec[hi]) ? hi : mid;
}

static int partition_hoare(int *vec, int lo, int hi)
{
    int piv_idx = select_pivot_index(vec, lo, hi);
    int pivot = vec[piv_idx];
    int i = lo - 1;
    int j = hi + 1;

    while (true) {
        do { ++i; } while (vec[i] < pivot);
        do { --j; } while (vec[j] > pivot);
        if (i >= j) {
            return j;
        }
        swap_int(&vec[i], &vec[j]);
    }
}

static void quick_sort_rec(int *vec, int lo, int hi)
{
    while (lo < hi) {
        int split = partition_hoare(vec, lo, hi);
        if (split - lo < hi - split) {
            quick_sort_rec(vec, lo, split);
            lo = split + 1;
        } else {
            quick_sort_rec(vec, split + 1, hi);
            hi = split;
        }
    }
}

static void run_quick(int *vec, int n)
{
    if (n > 1) {
        quick_sort_rec(vec, 0, n - 1);
    }
}

static void invoke_sorter(AlgoId id, int *vec, int n)
{
    switch (id) {
        case ALGO_BUBBLE:    run_bubble(vec, n);    break;
        case ALGO_SELECTION: run_selection(vec, n); break;
        case ALGO_INSERTION: run_insertion(vec, n); break;
        case ALGO_MERGE:     run_merge(vec, n);     break;
        case ALGO_QUICK:     run_quick(vec, n);     break;
        default: break;
    }
}

/* --- Dataset Generation & Validation -------------------------------------- */

static int draw_random_value(void)
{
    unsigned long hi = (unsigned long)rand();
    unsigned long lo = (unsigned long)rand();
    return (int)(((hi << 15) ^ lo) % 1000000UL);
}

static void prepare_dataset(DataKind kind, int n)
{
    srand((unsigned int)RAND_SEED_VALUE);
    for (int i = 0; i < n; ++i) {
        switch (kind) {
            case KIND_RANDOM:
                g_input_pool[i] = draw_random_value();
                break;
            case KIND_SORTED:
                g_input_pool[i] = i * 4;
                break;
            case KIND_REVERSED:
                g_input_pool[i] = (n - i) * 4;
                break;
            case KIND_DUPLICATES:
                g_input_pool[i] = rand() % 25;
                break;
        }
    }
}

static bool is_non_decreasing(const int *vec, int n)
{
    for (int i = 1; i < n; ++i) {
        if (vec[i - 1] > vec[i]) {
            return false;
        }
    }
    return true;
}

static void print_slice(const char *tag, const int *vec, int n)
{
    printf("%s: [", tag);
    for (int i = 0; i < n; ++i) {
        printf("%d%s", vec[i], (i + 1 < n) ? ", " : "");
    }
    printf("]\n");
}

/* --- Interactive Prompts -------------------------------------------------- */

static int prompt_range(const char *label, int min_v, int max_v)
{
    char buf[128];
    char tail;
    int val;

    while (true) {
        printf("%s", label);
        if (!fgets(buf, sizeof(buf), stdin)) {
            exit(EXIT_SUCCESS);
        }
        if (sscanf(buf, "%d %c", &val, &tail) == 1 && val >= min_v && val <= max_v) {
            return val;
        }
        printf("Please enter a valid number from %d to %d.\n", min_v, max_v);
    }
}

static int prompt_size(void)
{
    static const int presets[5] = {1000, 5000, 10000, 50000, 100000};
    printf("\nSelect array size:\n");
    printf("  1) 1 000     2) 5 000     3) 10 000\n");
    printf("  4) 50 000    5) 100 000   6) Custom\n");
    int pick = prompt_range("Option: ", 1, 6);
    if (pick == 6) {
        return prompt_range("Custom size (1..100000): ", 1, ARRAY_LIMIT);
    }
    return presets[pick - 1];
}

static DataKind prompt_kind(void)
{
    printf("\nSelect data distribution:\n");
    printf("  1) Random    2) Already sorted    3) Reverse sorted    4) Many duplicates\n");
    return (DataKind)(prompt_range("Option: ", 1, 4) - 1);
}

/* --- Benchmark Execution -------------------------------------------------- */

static TrialSummary measure_trials(AlgoId id, int n)
{
    TrialSummary summary = {0.0, 0.0, true};
    double elapsed_sum = 0.0;

    for (int t = 0; t < TRIAL_COUNT; ++t) {
        memcpy(g_work_pool, g_input_pool, (size_t)n * sizeof(int));
        meter_reset();

        clock_t t_start = clock();
        invoke_sorter(id, g_work_pool, n);
        clock_t t_end = clock();

        elapsed_sum += 1000.0 * (double)(t_end - t_start) / (double)CLOCKS_PER_SEC;
        double run_kb = (double)g_meter.peak_bytes / 1024.0;
        if (run_kb > summary.peak_kb) {
            summary.peak_kb = run_kb;
        }
        if (!is_non_decreasing(g_work_pool, n)) {
            summary.sorted_ok = false;
        }
    }

    summary.mean_ms = elapsed_sum / (double)TRIAL_COUNT;
    return summary;
}

static bool is_quadratic_skipped(AlgoId id, int n)
{
    return (id < ALGO_MERGE) && (n > QUAD_SKIP_LIMIT);
}

/* --- Top-Level Modes ------------------------------------------------------ */

static void mode_single(AlgoId id)
{
    int n = prompt_size();
    DataKind kind = prompt_kind();

    prepare_dataset(kind, n);
    printf("\nAlgorithm: %s | Size: %d | Distribution: %s\n",
           algo_label(id), n, kind_label(kind));
    if (id < ALGO_MERGE && n > QUAD_SKIP_LIMIT) {
        printf("Quadratic sort selected on large input; execution may take a moment...\n");
    }
    if (n <= 20) {
        print_slice("Before", g_input_pool, n);
    }

    TrialSummary res = measure_trials(id, n);

    if (n <= 20) {
        print_slice("After ", g_work_pool, n);
    }
    printf("Mean time (%d runs): %.3f ms\n", TRIAL_COUNT, res.mean_ms);
    printf("Peak extra heap   : %.2f KB\n", res.peak_kb);
    printf("Order check       : %s\n", res.sorted_ok ? "Passed" : "Failed");
}

static void mode_compare(void)
{
    static const int sizes[5] = {1000, 5000, 10000, 50000, 100000};
    DataKind kind = prompt_kind();

    FILE *csv = fopen("comparison_results.csv", "w");
    if (csv) {
        fprintf(csv, "algorithm,data_type,size,time_ms,memory_kb,rank\n");
    }

    printf("\nSuite [%s] | seed=%d | runs=%d\n", kind_label(kind), RAND_SEED_VALUE, TRIAL_COUNT);
    printf("Quadratic sorts are skipped for sizes above %d.\n", QUAD_SKIP_LIMIT);

    for (int s = 0; s < 5; ++s) {
        int n = sizes[s];
        TrialSummary stats[ALGO_COUNT];
        bool skipped[ALGO_COUNT];

        prepare_dataset(kind, n);
        for (int a = 0; a < ALGO_COUNT; ++a) {
            AlgoId id = (AlgoId)a;
            skipped[a] = is_quadratic_skipped(id, n);
            if (!skipped[a]) {
                stats[a] = measure_trials(id, n);
            }
        }

        printf("\n%-16s %10s %12s %14s %6s\n",
               "Algorithm", "Size", "Time (ms)", "Memory (KB)", "Rank");
        for (int a = 0; a < ALGO_COUNT; ++a) {
            AlgoId id = (AlgoId)a;
            if (skipped[a]) {
                printf("%-16s %10d %12s %14s %6s\n",
                       algo_label(id), n, "skipped", "-", "-");
                continue;
            }
            int rank = 1;
            for (int b = 0; b < ALGO_COUNT; ++b) {
                if (!skipped[b] && stats[b].mean_ms < stats[a].mean_ms) {
                    ++rank;
                }
            }
            printf("%-16s %10d %12.3f %14.2f %6d\n",
                   algo_label(id), n, stats[a].mean_ms, stats[a].peak_kb, rank);
            if (csv) {
                fprintf(csv, "%s,%s,%d,%.3f,%.2f,%d\n",
                        algo_label(id), kind_label(kind), n,
                        stats[a].mean_ms, stats[a].peak_kb, rank);
            }
        }
    }

    if (csv) {
        fclose(csv);
        printf("\nWrote comparison_results.csv\n");
    }
}

static void mode_large_demo(void)
{
    prepare_dataset(KIND_RANDOM, DEMO_FULL_SIZE);
    printf("\nLarge Array Demo: %d random integers (seed=%d)\n", DEMO_FULL_SIZE, RAND_SEED_VALUE);
    printf("Quadratic algorithms run on n=%d due to O(n^2) scaling.\n\n", DEMO_QUAD_SIZE);
    printf("%-16s %10s %12s %14s %8s\n",
           "Algorithm", "Size", "Time (ms)", "Memory (KB)", "Sorted");

    for (int a = 0; a < ALGO_COUNT; ++a) {
        AlgoId id = (AlgoId)a;
        int n = (id < ALGO_MERGE) ? DEMO_QUAD_SIZE : DEMO_FULL_SIZE;
        TrialSummary res = measure_trials(id, n);
        printf("%-16s %10d %12.3f %14.2f %8s\n",
               algo_label(id), n, res.mean_ms, res.peak_kb,
               res.sorted_ok ? "Yes" : "No");
    }
}

int main(void)
{
    while (true) {
        printf("\n=== SORTING BENCHMARK ===\n");
        printf("1. Bubble Sort\n");
        printf("2. Selection Sort\n");
        printf("3. Insertion Sort\n");
        printf("4. Merge Sort\n");
        printf("5. Quick Sort\n");
        printf("6. Compare all algorithms\n");
        printf("7. Large array example (100 000 elements)\n");
        printf("0. Exit\n");

        int choice = prompt_range("Choose: ", 0, 7);
        if (choice == 0) {
            printf("Exiting.\n");
            break;
        }
        if (choice >= 1 && choice <= 5) {
            mode_single((AlgoId)(choice - 1));
        } else if (choice == 6) {
            mode_compare();
        } else {
            mode_large_demo();
        }
    }
    return EXIT_SUCCESS;
}