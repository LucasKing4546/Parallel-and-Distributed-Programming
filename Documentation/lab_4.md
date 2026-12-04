# Lab 4: final grades with producer-consumer

Ten files `project1.txt` ... `project10.txt` hold `ID grade` pairs, one per line, in submission order. Not every student has a grade in every file. The program adds up each student's grades in a linked list ordered by ID (one node per ID) and writes `ID total/10` to the output file, in ID order.

| File | What it does |
|---|---|
| `sequential.cpp` | Method A: reads the files one after another and adds every pair to the list. |
| `parallel.cpp` | Method B1: `p_r` reader threads + `p - p_r` worker threads, with a queue between them. |
| `run.py` | Generates the input files, compiles, runs everything 10 times and checks the results. |

## How it works

**The list.** A linked list of `Node {id, grade, next}`. `head` is an empty node before the first student, so inserting at the front needs no special case. `add(id, grade)` walks until the first node with ID `>= id`: if it is the same ID the grade is added, otherwise a new node is inserted before it, so the list stays ordered. In `parallel.cpp`, `add` locks `listMtx` (a `unique_lock`), so every insert locks the whole list (list-level synchronization).

**Sequential (A).** Reads the files one after another and calls `add` for every pair.

**Parallel (B1).** Only `std::thread`s, no thread pool.

- **Queue.** A `queue<pair<int, int>>`, which has no synchronization of its own. It is unbounded, so two C++20 semaphores are enough: `qMtx` (`binary_semaphore`, starts at 1) lets one thread use the queue at a time, `qCount` (`counting_semaphore`, starts at 0) counts the pairs in it. `put` pushes under `qMtx`, then releases `qCount`. `take` acquires `qCount` (waits while the queue is empty), then pops under `qMtx`. No condition variables.
- **Readers (producers).** Reader `r` reads files `r+1, r+1+p_r, ...` and `put`s every pair. The main thread is reader 0.
- **Workers (consumers).** `take` a pair, `add` it to the list, repeat.
- **End.** An empty queue does not mean the readers are done, so workers never stop on an empty queue. Main joins the other readers, then puts one end marker `(-1, 0)` per worker. The markers are behind all the real pairs, so a worker that takes one knows nothing is left. Main joins the workers and writes the list.

## Instructions

From `Code/lab_4`:
```
python run.py
```
It:
1. Writes the 10 project files: each one has a random 70-100 of the 100 students, in random order, with grades 1-10.
2. Runs `sequential` 10 times and checks `Results_seq.txt` against the totals computed in Python.
3. Runs `parallel` 10 times for `p = 4, 8, 16` with `p_r = 2` and `p_r = 3`. After every run, checks that `Results.txt` is identical to `Results_seq.txt` and stops with an error if not.
4. Prints the averages and speedups, and saves every individual time to `times.csv`.

Manual use:
```
g++ -O2 -std=c++20 -pthread -static -o sequential sequential.cpp
g++ -O2 -std=c++20 -pthread -static -o parallel parallel.cpp
./sequential Results_seq.txt
./parallel Results.txt 8 3          # p = 8, p_r = 3
```
`-std=c++20` is needed for `<semaphore>`; `-static` for the same reason as in Lab 2.

The whole program is timed, from the start of `main` until the output file is written, so reading and writing are included.

## Results

Machine: Intel Core Ultra 9 185H, 16 cores / 22 threads. 100 students, 903 pairs in total. Average of 10 runs, in ms. All parallel outputs were identical to the sequential output.

| p | p_r | Avg time (ms) | Speedup (T_seq / T_par) |
|---|---|---|---|
| sequential | | 0.997 | 1.000 |
| 4 | 2 | 1.488 | 0.670 |
| 8 | 2 | 1.910 | 0.522 |
| 16 | 2 | 3.170 | 0.315 |
| 4 | 3 | 1.587 | 0.628 |
| 8 | 3 | 2.004 | 0.498 |
| 16 | 3 | 2.298 | 0.434 |

Every individual time is in `Code/lab_4/times.csv`.

## Analysis

- **Parallel is always slower.** The input is tiny: 903 pairs, and the list has at most 100 nodes, so the whole sequential program takes ~1 ms, mostly opening and reading the files. Creating and joining threads, and passing every pair through the queue (two semaphores per `put` and per `take`), costs more than the work it splits.
- **More threads = slower.** p = 16 is 1.5-2x slower than p = 4. Each `add` locks the whole list, so only one worker inserts at a time no matter how many there are; extra workers only add threads to start and more contention on `listMtx` and `qMtx`.
- **`p_r = 2` vs `p_r = 3`.** With p = 4 and 8 they are about the same (1.49 vs 1.59 ms, 1.91 vs 2.00 ms). With p = 16, `p_r = 3` is faster (2.30 vs 3.17 ms): one worker less fights for the locks, and reading is the only part that really runs in parallel. With ~1 ms totals, these differences are close to the run-to-run noise (an earlier run on other random data had `p_r = 3` faster for every p).
- **To get a real speedup** the input would need to be much larger (many more students and pairs), and the list would need finer-grained locking (one lock per node, so workers can insert in different parts of the list at the same time).
