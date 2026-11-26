# Hackathon Viva & Walkthrough Guide
## The Scoreboard That Couldn't Keep Up (Live Score Statistics System)

---

## 1. 30-Second Judge Pitch

> "When competition scores stream in one by one, re-sorting the whole list every time takes $O(N^2 \log N)$ time—at 100,000 scores that's over 160 billion operations. Instead, our C11 system splits the stream into two manually implemented binary heaps: a **Max-Heap** for the smaller half and a **Min-Heap** for the larger half. Each new score takes $O(\log n)$ to insert, and the exact running median is read in $O(1)$ directly from the heap roots—using exact `2 * median` integer math so `.5` fractions and `INT32_MIN`/`INT32_MAX` never lose precision or overflow."

---

## 2. Step-by-Step Walkthrough: Input `[5, 1, 9, 3]`

Remember the two rules our `MedianEngine` (`src/median_engine.c`) always enforces:
1. **Partition rule:** Every value in `lowerHeap` (Max-Heap) $\le$ every value in `upperHeap` (Min-Heap).
2. **Size rule:** `lowerSize == upperSize` OR `lowerSize == upperSize + 1`.

### Initial State
- `lowerHeap = []` (size `0`, root `EMPTY`)
- `upperHeap = []` (size `0`, root `EMPTY`)
- Median: `NO MEDIAN`

---

### Insertion 1: Score = `5`
1. **Which heap?** `lowerHeap` is empty, so `5` goes into `lowerHeap`.
2. **Rebalancing:** `lowerSize = 1`, `upperSize = 0`. Since `1 <= 0 + 1`, no rebalancing is needed.
3. **State after Step 1:**
   - `lowerHeap`: `[5]` (root = `5`, size = `1`)
   - `upperHeap`: `[]` (root = `EMPTY`, size = `0`)
4. **Median calculation:** Total count is odd (`1`). `lowerHeap` holds the middle element:  
   `median2 = 2 * 5 = 10` -> **Median = `5`**.

---

### Insertion 2: Score = `1`
1. **Which heap?** `1 <= lowerRoot (5)`, so `1` goes into `lowerHeap` -> `[5, 1]`.
2. **Rebalancing:** `lowerSize = 2`, `upperSize = 0` (`2 > 0 + 1` — `lowerHeap` is too big!).
   - Remove root `5` from `lowerHeap` (`lowerHeap` becomes `[1]`).
   - Insert `5` into `upperHeap` (`upperHeap` becomes `[5]`).
3. **State after Step 2:**
   - `lowerHeap`: `[1]` (root = `1`, size = `1`)
   - `upperHeap`: `[5]` (root = `5`, size = `1`)
4. **Median calculation:** Total count is even (`2`). Average the two roots:  
   `median2 = 1 + 5 = 6` -> **Median = `3`**.

---

### Insertion 3: Score = `9`
1. **Which heap?** `9 > lowerRoot (1)`, so `9` goes into `upperHeap` -> `[5, 9]`.
2. **Rebalancing:** `lowerSize = 1`, `upperSize = 2` (`upperSize > lowerSize` — `upperHeap` is never allowed to be larger!).
   - Remove root `5` from `upperHeap` (`upperHeap` becomes `[9]`).
   - Insert `5` into `lowerHeap` (`siftUp` swaps `5 > 1`, so `lowerHeap` becomes `[5, 1]`).
3. **State after Step 3:**
   - `lowerHeap`: `[5, 1]` (root = `5`, size = `2`)
   - `upperHeap`: `[9]` (root = `9`, size = `1`)
4. **Median calculation:** Total count is odd (`3`). `lowerRoot` is the middle element:  
   `median2 = 2 * 5 = 10` -> **Median = `5`**.

---

### Insertion 4: Score = `3`
1. **Which heap?** `3 <= lowerRoot (5)`, so `3` goes into `lowerHeap` -> `[5, 1, 3]` (indices: `0->5`, `1->1`, `2->3`).
2. **Rebalancing:** `lowerSize = 3`, `upperSize = 1` (`3 > 1 + 1` — `lowerHeap` is too big!).
   - Remove root `5` from `lowerHeap`: last element `3` moves to index `0` -> `[3, 1]` (`3 > 1`, so `siftDown` stops).
   - Insert `5` into `upperHeap`: `[9, 5]` -> `siftUp` swaps `5 < 9` -> `[5, 9]`.
3. **State after Step 4:**
   - `lowerHeap`: `[3, 1]` (root = `3`, size = `2`)
   - `upperHeap`: `[5, 9]` (root = `5`, size = `2`)
4. **Median calculation:** Total count is even (`4`). Average the two roots:  
   `median2 = 3 + 5 = 8` -> **Median = `4`**.

---

## 3. Why Heap Arrays Are NOT Sorted

Look at `lowerHeap` right before rebalancing in Step 4: **`[5, 1, 3]`**.
- Is `[5, 1, 3]` sorted? **No!** (`1 < 3`, yet `1` is at index `1` and `3` is at index `2`.)
- Why is `[5, 1, 3]` still a **100% valid Max-Heap**?
  - Index `0` (parent = `5`) has left child at `2*0 + 1 = 1` (`1`) and right child at `2*0 + 2 = 2` (`3`).
  - `5 >= 1` and `5 >= 3` — both parent-child rules hold!
- Sibling elements (`data[1]` and `data[2]`) have **no ordering requirement** between each other. That is why inserting or removing takes only $O(\log n)$ (walking one root-to-leaf path) instead of $O(n \log n)$ (sorting everything).

---

## 4. Common Judge Questions & Crisp Answers

1. **Q: Why didn't you use `qsort()` or a library `PriorityQueue`?**  
   **A:** The goal is to implement the core data structures manually in C11. Both binary heaps (`src/heap.c`) and the Merge Sort baseline (`src/baseline.c`) are written from scratch using arrays, loops, and explicit index math.

2. **Q: Why store `median2` (`int64_t`) instead of a `double`?**  
   **A:** The average of two `int32_t` integers is always either an integer or ends in `.5`. Storing `2 * median` in `int64_t` avoids floating-point rounding errors and prevents 32-bit overflow (e.g., `INT32_MIN + INT32_MAX = -1LL`, formatted cleanly as `"-0.5"`).

3. **Q: Why do you keep a separate `scores[]` array and `medianHistory[]` array?**  
   **A:** Heaps only maintain partial order for fast root access, not insertion order. Keeping `scores[]` and `medianHistory[]` lets us display the exact historical table and export CSVs in $O(N)$ without ever re-sorting.

4. **Q: How do you prove your Two-Heap engine is bug-free?**  
   **A:** Two ways: (1) `validateEngine()` checks heap invariants, size balance, and full element-wise partition ordering (`max(lowerHeap) <= min(upperHeap)`), and (2) `compareMedianHistories()` compares every single insertion against our independent manual Merge Sort baseline.

5. **Q: What does Python do in this project?**  
   **A:** Strictly read-only plotting. `visualization/graphs.py` reads `output/median_history.csv` and `output/benchmark_results.csv` and draws PNG charts with Matplotlib—it never computes medians or benchmarks.
