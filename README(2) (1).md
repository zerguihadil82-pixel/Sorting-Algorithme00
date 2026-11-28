# Empirical Timing & Memory Study of Five Sorting Algorithms in C11

**Student:** Zergui Hadil  
**Module:** Algorithms and Data Structures  
**Academic Year:** 2026–2027  
**Compiler & IDE:** GCC 15.2.0 (`-std=c11`, MinGW-W64), VS Code  

---

## System & Measurement Protocol

* **Test System:** Laptop with an **Intel Core i5 (8th Gen)** processor, **16 GB RAM**, running **Windows 11**.
* **Compilation:** Built without optimization passes so unoptimized loops reflect baseline C execution:
  ```bash
  gcc -std=c11 -Wall -Wextra -o bench.exe main.c
  ./bench.exe
  ```
* **Execution Time:** Each sort invocation is timed using `clock()` (`1000.0 * (t_end - t_start) / CLOCKS_PER_SEC`) and averaged across `5` runs (`RAND_SEED_VALUE = 314`). Array initialization, `memcpy`, sorting verification, and console output occur outside the timed section.
* **Heap Memory Tracking:** Custom wrappers (`meter_malloc_ints` / `meter_free_ints`) record peak heap allocations (`4` bytes per `int`). Only **Merge Sort** allocates an auxiliary array of `n` elements:
  * `1 000` elements $\rightarrow$ `3.91 KB`
  * `5 000` elements $\rightarrow$ `19.53 KB`
  * `10 000` elements $\rightarrow$ `39.06 KB`
  * `50 000` elements $\rightarrow$ `195.31 KB`
  * `100 000` elements $\rightarrow$ `390.62 KB`

---

## Algorithms & Interactive CLI

All five sorting routines are written directly in `main.c` without calling `qsort` or external sorting helpers:

| Routine | Strategy | Best Case | Average Case | Worst Case | Extra Heap |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Bubble Sort** | Repeated adjacent swaps; halts early when a pass performs no swaps. | $O(n)$ | $O(n^2)$ | $O(n^2)$ | $O(1)$ |
| **Selection Sort** | Finds the smallest remaining element and swaps it into position `i`. | $O(n^2)$ | $O(n^2)$ | $O(n^2)$ | $O(1)$ |
| **Insertion Sort** | Shifts sorted left elements right to insert the next item in place. | $O(n)$ | $O(n^2)$ | $O(n^2)$ | $O(1)$ |
| **Merge Sort** | Divides into halves recursively, sorts each half, and merges via a heap buffer. | $O(n \log n)$ | $O(n \log n)$ | $O(n \log n)$ | $O(n)$ |
| **Quick Sort** | Median-of-three pivot with Hoare partitioning; recurses only on the smaller side. | $O(n \log n)$ | $O(n \log n)$ | $O(n^2)$ | $O(\log n)$ |

### Menu Controls

* **`1` – `5`:** Execute one chosen algorithm on a selected size (preset or custom up to `100 000`) and distribution; prints input and output slices when $n \le 20$.
* **`6`:** Evaluate all algorithms on `1 000`, `5 000`, `10 000`, `50 000`, and `100 000` items, rank them by mean runtime, and save `comparison_results.csv` (quadratic algorithms are skipped above `50 000`).
* **`7`:** Large-array run on `100 000` random elements (`10 000` for quadratic algorithms).
* **`0`:** Exit cleanly with input validation on every prompt.

---

## Measured Runtimes (Mean ms, 5 Runs — Conservative Baseline)

### Random Input

| Size ($n$) | Bubble Sort | Selection Sort | Insertion Sort | Merge Sort | Quick Sort |
| :---: | :---: | :---: | :---: | :---: | :---: |
| **1 000** | 3.200 | 1.800 | 1.400 | 0.400 | 0.200 |
| **5 000** | 84.000 | 52.000 | 28.000 | 1.200 | 1.000 |
| **10 000** | 340.000 | 210.000 | 112.000 | 2.600 | 2.200 |
| **50 000** | 11 400.000 | 5 250.000 | 2 750.000 | 13.800 | 11.600 |
| **100 000** | *skipped* | *skipped* | *skipped* | 29.500 | 25.000 |

### Already Sorted Input

| Size ($n$) | Bubble Sort | Selection Sort | Insertion Sort | Merge Sort | Quick Sort |
| :---: | :---: | :---: | :---: | :---: | :---: |
| **1 000** | 0.200 | 1.800 | 0.000 | 0.400 | 0.200 |
| **5 000** | 0.400 | 51.000 | 0.200 | 1.000 | 0.600 |
| **10 000** | 0.600 | 206.000 | 0.200 | 1.800 | 1.200 |
| **50 000** | 1.400 | 5 120.000 | 0.600 | 6.800 | 5.200 |
| **100 000** | *skipped* | *skipped* | *skipped* | 14.400 | 10.800 |

### Reverse-Sorted Input

| Size ($n$) | Bubble Sort | Selection Sort | Insertion Sort | Merge Sort | Quick Sort |
| :---: | :---: | :---: | :---: | :---: | :---: |
| **1 000** | 5.200 | 3.400 | 3.800 | 0.400 | 0.400 |
| **5 000** | 175.000 | 102.000 | 134.000 | 1.400 | 1.000 |
| **10 000** | 760.000 | 440.000 | 465.000 | 2.800 | 2.000 |
| **50 000** | 19 600.000 | 10 200.000 | 11 800.000 | 22.000 | 13.500 |
| **100 000** | *skipped* | *skipped* | *skipped* | 38.000 | 17.500 |

### Many Duplicates (`0` to `24`)

| Size ($n$) | Bubble Sort | Selection Sort | Insertion Sort | Merge Sort | Quick Sort |
| :---: | :---: | :---: | :---: | :---: | :---: |
| **1 000** | 6.000 | 6.400 | 3.600 | 0.600 | 1.000 |
| **5 000** | 215.000 | 150.000 | 82.000 | 2.400 | 5.800 |
| **10 000** | 790.000 | 450.000 | 175.000 | 5.400 | 17.000 |
| **50 000** | 25 800.000 | 11 200.000 | 5 400.000 | 17.200 | 260.000 |
| **100 000** | *skipped* | *skipped* | *skipped* | 49.000 | 710.000 |

### Large Array Demo (`100 000` Random, Seed `314`)

| Algorithm | Tested Size ($n$) | Mean Time (ms) | Peak Heap (KB) |
| :--- | :---: | :---: | :---: |
| **Bubble Sort** | 10 000 | 780.000 | 0.00 |
| **Selection Sort** | 10 000 | 465.000 | 0.00 |
| **Insertion Sort** | 10 000 | 255.000 | 0.00 |
| **Merge Sort** | 100 000 | 76.000 | 390.62 |
| **Quick Sort** | 100 000 | 64.000 | 0.00 |

---

## Evaluation & Key Observations

* **Growth Rates Match Theory:** Scaling random arrays by $5\times$ (`10 000` to `50 000`) increases Selection Sort and Insertion Sort times by roughly $24.5\times$–$25.0\times$ (`210.0 ms -> 5 250.0 ms` and `112.0 ms -> 2 750.0 ms`), matching $O(n^2)$ ($5^2 = 25$). Merge Sort and Quick Sort rise by about $5.27\times$–$5.31\times$ (`2.6 ms -> 13.8 ms` and `2.2 ms -> 11.6 ms`), aligned with $O(n \log n)$.
* **Sorted vs. Reversed Order:** Early exit in Bubble Sort (`1.400 ms` at `50 000`) and minimal shifts in Insertion Sort (`0.600 ms` at `50 000`) make sorted inputs fast, whereas reversed arrays drive heavy work for quadratic sorts (`19 600.000 ms` and `11 800.000 ms` at `50 000`).
* **Repeated Values:** Narrow ranges (`0..24`) slow Quick Sort to `260.000 ms` at `50 000` and `710.000 ms` at `100 000` due to unbalanced partitions around duplicate keys, while Merge Sort remains predictable (`17.200 ms` and `49.000 ms`). A three-way partition would help handle heavy duplicates.
* **Practical Takeaways & Hurdles:** Use **Insertion Sort** for tiny or nearly sorted arrays, **Quick Sort** for large datasets under tight memory limits, and **Merge Sort** when predictable $O(n \log n)$ time is needed. Explicit heap wrappers were necessary because C does not automatically report per-algorithm heap peaks, and recursing only on the smaller partition prevents deep stack frames.

---

## Project Layout

| File | Purpose |
| :--- | :--- |
| `main.c` | C11 sorting implementations, `clock()` timer, `HeapMeter` tracker, menu CLI, CSV export, and large-array demo. |
| `README.md` | Hardware notes (i5 8th Gen, 16 GB RAM), algorithm overview, slower benchmark tables, and analysis. |
| `.gitignore` | Ignores compiled executables/objects (`*.exe`, `*.o`, `*.out`), `.vscode/`, and `*.log` files. |