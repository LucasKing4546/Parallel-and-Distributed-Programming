# Lab 5: final grades with fine-grained locks and a bounded queue

The problem from Lab 4, with two changes:

- A grade of `-1` means improper AI use. That student must **not** be in the result list (they are deleted if already added) and their ID goes into a special list.
- The list has one lock **per node**, the queue holds at most `MAX` pairs, and producer-consumer uses **condition variables**.

| File | What it does |
|---|---|
| `sequential.cpp` | Reads the files one after another and processes every pair. |
| `parallel.cpp` | `p_r` reader threads + `p_w` worker threads, with a bounded queue between them. |
| `run.py` | Generates the input files, compiles, runs everything 10 times and checks the results. |

## How it works

**The lists.** There are two: `results` (ID and total grade) and `banned` (IDs only). Both are linked lists ordered by ID, with two empty **sentinel** nodes: a start node (`INT_MIN`) and an end node (`INT_MAX`). Every real node is always between two nodes, so there are no special cases for the first, last or empty list.

**What `add(id, grade)` does.**

| Case | Action |
|---|---|
| grade is `-1` | delete the ID from `results` (if it is there), add it to `banned` (only once) |
| normal grade, ID is banned | ignore it |
| normal grade, ID not banned | add to its node, or insert a new node |

The second case is needed because a normal grade can arrive after the `-1`.

**Node locks (hand-over-hand).** Each `Node` has its own `mutex`. `find` locks the start node and the next one, then moves forward by locking the next node *before* unlocking the previous one. It stops holding two locks: `prev` (last ID smaller than ours) and `curr` (first ID `>=` ours). With those two it is safe to change the grade, insert between them, or delete `curr`. Deleting `curr` is safe: nobody else can be waiting on its lock, because to reach it they would need `prev` first. Workers can be in different parts of the list at the same time, but they cannot pass each other.

**Two workers, same ID.** Both have to get through the same `prev` node, so the second one waits until the first one is completely done. `add` keeps `prev` and `curr` locked while it also checks or updates `banned`. So this cannot happen: worker 1 sees "not banned", worker 2 bans the ID, worker 1 inserts it anyway.

**No deadlock.** Everyone locks nodes from the start towards the end, and `results` before `banned`, never the other way around.

**Bounded queue.** A `queue` protected by `qMtx`, with two condition variables:

- `put` (readers) waits on `notFull` while the queue has `MAX` pairs, pushes, then signals `notEmpty`.
- `take` (workers) waits on `notEmpty` while the queue is empty, pops, then signals `notFull`.

The condition is passed to `wait`, so it is checked again after every wake-up.

**End.** Main joins the readers, then puts one end marker (ID `-1`) per worker. The markers are behind all the real pairs, so a worker that takes one knows nothing is left. Main joins the workers and writes both lists. (A ban is *grade* `-1`; the end marker is *ID* `-1`.)

**Sequential.** The same two lists and the same rules, without locks.

## Instructions

From `Code/lab_5`:
```
python run.py
```
It:
1. Writes 10 project files: each has a random 250-300 of the 300 students, in random order, grades 1-10, about 1% of them `-1`.
2. Runs `sequential` 10 times and checks `Results_seq.txt` and `Banned_seq.txt` against what Python computed.
3. Runs `parallel` 10 times for every `MAX = 20, 50`, `p_r = 2, 4, 6`, `p_w = 2, 4, 12`. After every run, checks that `Results.txt` and `Banned.txt` are identical to the sequential files.
4. Prints the averages and speedups, and saves every individual time to `times.csv`.

Manual use:
```
g++ -O2 -std=c++20 -pthread -static -o sequential sequential.cpp
g++ -O2 -std=c++20 -pthread -static -o parallel parallel.cpp
./sequential Results_seq.txt Banned_seq.txt
./parallel Results.txt Banned.txt 4 12 50          # p_r = 4, p_w = 12, MAX = 50
```

The whole program is timed, from the start of `main` until the output files are written.

## Results

Machine: Intel Core Ultra 9 185H, 16 cores / 22 threads. 300 students, 2756 pairs, 27 of them `-1` (25 banned students). Average of 10 runs, in ms. All parallel outputs were identical to the sequential output.

| MAX | p_r | p_w | Avg time (ms) | Speedup (T_seq / T_par) |
|---|---|---|---|---|
| sequential | | | 2.012 | 1.000 |
| 20 | 2 | 2 | 12.960 | 0.155 |
| 20 | 2 | 4 | 10.238 | 0.197 |
| 20 | 2 | 12 | 12.161 | 0.165 |
| 20 | 4 | 2 | 16.602 | 0.121 |
| 20 | 4 | 4 | 13.620 | 0.148 |
| 20 | 4 | 12 | 11.366 | 0.177 |
| 20 | 6 | 2 | 18.363 | 0.110 |
| 20 | 6 | 4 | 15.594 | 0.129 |
| 20 | 6 | 12 | 11.538 | 0.174 |
| 50 | 2 | 2 | 13.152 | 0.153 |
| 50 | 2 | 4 | 9.914 | 0.203 |
| 50 | 2 | 12 | 11.811 | 0.170 |
| 50 | 4 | 2 | 17.290 | 0.116 |
| 50 | 4 | 4 | 13.272 | 0.152 |
| 50 | 4 | 12 | 11.314 | 0.178 |
| 50 | 6 | 2 | 18.383 | 0.109 |
| 50 | 6 | 4 | 15.318 | 0.131 |
| 50 | 6 | 12 | 11.490 | 0.175 |

Every individual time is in `Code/lab_5/times.csv`.

## Analysis

- **Parallel is always slower** (5-9x). The work per pair is tiny, and hand-over-hand locking locks and unlocks every node on the way: with up to 300 nodes, that is on average over a hundred lock operations per pair, plus the queue. The sequential program just follows pointers.
- **Fine-grained is not automatically faster.** Workers can be in the list at the same time, but they move in a line behind each other and every node they lock is memory shared between cores.
- **More workers** help when there are many readers (`p_r = 4, 6`: 12 workers are the fastest, they empty the queue sooner). With `p_r = 2` the best is `p_w = 4`.
- **More readers** make it slower with 2 or 4 workers. Reading is not the slow part, so extra readers only wait on a full queue and compete for `qMtx`.
- **`MAX = 20` vs `MAX = 50`** makes almost no difference (under 1 ms, within the noise). Readers are faster than workers, so the queue fills up either way.
- **Compared with Lab 4** the times cannot be compared directly: the input is about 3x bigger and the rules are different. Lab 4 expected per-node locks to help; here they do not, because every pair now pays one lock per node walked.
- **To get a real speedup** each pair would need much more work than the synchronization around it.
