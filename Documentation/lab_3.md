# Lab 3: adding two big numbers with MPI

Adds two large numbers stored as digit strings. `Numar1.txt` and `Numar2.txt` hold the number of digits on the first line and the digits on the second, **least significant digit first**. The sum goes to the file given as the first argument, in the same digit order (without the length line). The numbers can have different lengths: the shorter one is padded with zeros.

| File | What it does |
|---|---|
| `sequential.cpp` | Reads both numbers, adds them digit by digit with a carry, writes the result. |
| `variant1.cpp` | Process 0 reads and sends chunks with `MPI_Send`/`MPI_Recv`; processes `1..p-1` add, pass the carry along. |
| `variant1.cpp` with `-DMPI_Send=MPI_Ssend` | Same as variant 1, built as `variant1_ssend` with synchronous sends. |
| `variant1_1.cpp` | Variant 1, but each process adds its digits *before* it receives the carry. |
| `variant2.cpp` | Process 0 reads everything, then `MPI_Scatter` / `MPI_Gather`; all `p` processes add. |
| `variant3.cpp` | Variant 1 with non-blocking `MPI_Isend`/`MPI_Irecv` + `MPI_Waitall`. |
| `run.py` | Generates the inputs, compiles, runs everything 10 times and checks the results. |

## How it works

**Sequential.** `c[i] = (a[i] + b[i] + carry) % 10`, `carry = (a[i] + b[i] + carry) / 10`, from the least significant digit up. A final carry of 1 adds one more digit.

**Variant 1 (blocking send/receive).** `n` (the longer length) is broadcast with `MPI_Bcast`. The digits are split among processes `1..p-1` (process 0 only does I/O): each gets `n / (p-1)` digits, the last one also gets the remainder. Process 0 reads one chunk of each number at a time and sends it to its process, so process `i` can start while process 0 is still reading chunk `i+1`. Process `i`:

1. Receives its two chunks from process 0.
2. Waits for the carry from process `i-1` (process 1 starts with carry 0).
3. Adds its digits and sends its outgoing carry to process `i+1`.
4. Sends its digits back to process 0. The last process also sends the final carry to process 0.

Process 0 receives the chunks in order, writes them, and appends `1` if the final carry is 1.

**Variant 1 with `MPI_Ssend`.** Same code; `MPI_Ssend` only returns after the receiver has started receiving, so process 0 cannot hand a chunk to MPI and move on.

**Variant 1_1 (add before the carry arrives).** Process `i` adds its chunk as if the incoming carry were 0, *then* waits for the carry. If the carry is 1, it adds it to the lowest digit and lets it ripple up: every 9 becomes 0 until the first digit that is not 9 is incremented. If all its digits were 9 (e.g. `4444 + 5555 = 9999`), the carry goes on to the next process. The addition no longer waits for the carry; only the (usually short) carry fix does.

**Variant 2 (scatter / gather).** Process 0 reads both numbers completely, padded with zeros up to a multiple of `p`. `MPI_Scatter` gives every process (0 included) `n / p` digits, the carry is passed from process `i` to `i+1` with `MPI_Send`/`MPI_Recv`, and `MPI_Gather` collects the result on process 0, which removes the padding zeros before writing.

**Variant 3 (non-blocking).** Like variant 1, but process 0 starts all its sends and receives with `MPI_Isend`/`MPI_Irecv` and waits once with `MPI_Waitall`. The workers post the receives for both chunks and the carry at the same time, so they can arrive in any order.

All variants need at least 2 processes.

## Instructions

From `Code/lab_3`:
```
python run.py
```
It needs MS-MPI (`mpiexec` on PATH, `MSMPI_INC` and `MSMPI_LIB64` set) and g++. For every test case it:
1. Writes `Numar1.txt` and `Numar2.txt` with random digits (most significant digit not 0). For the 16-digit case the numbers are fixed: `9999444444449999 + 9999555555559999`, so the carry has to go through every process.
2. Runs `sequential` 10 times, then the MPI program 10 times for every process count.
3. After every MPI run, checks that `Numar3.txt` is identical to `Numar3_seq.txt` and stops with an error if not.
4. Prints the averages and speedups, and saves every individual time to `times.csv`.

Manual use:
```
g++ -O2 -static -o sequential sequential.cpp
g++ -O2 -static -o variant1 variant1.cpp -I "$env:MSMPI_INC" -L "$env:MSMPI_LIB64" -lmsmpi
./sequential Numar3_seq.txt
mpiexec -n 5 variant1.exe Numar3.txt
```
(`$env:...` is PowerShell; in cmd use `%MSMPI_INC%`.)

The whole program is timed, including reading and writing the files: in the MPI versions process 0 measures with `MPI_Wtime` from right after `MPI_Init` until the output file is written.

## Results

Machine: Intel Core Ultra 9 185H, 16 cores / 22 threads. Average of 10 runs, in ms. All MPI outputs were identical to the sequential output. The sequential program was rerun for every test, so its time differs a little between rows of the same size.

| Program | Digits | Processes | Sequential (ms) | MPI (ms) | Speedup |
|---|---|---|---|---|---|
| variant1 | 16+16 | 5 | 0.515 | 1.180 | 0.436 |
| variant1 | 10000+10000 | 5 | 4.263 | 3.076 | 1.386 |
| variant1 | 10000+10000 | 9 | 4.263 | 3.753 | 1.136 |
| variant1 | 10000+10000 | 17 | 4.263 | 6.102 | 0.699 |
| variant1 | 100+100000 | 5 | 20.219 | 12.845 | 1.574 |
| variant1 | 100+100000 | 9 | 20.219 | 13.990 | 1.445 |
| variant1 | 100+100000 | 17 | 20.219 | 18.055 | 1.120 |
| variant1_ssend | 16+16 | 5 | 0.545 | 1.782 | 0.306 |
| variant1_ssend | 10000+10000 | 5 | 4.826 | 3.685 | 1.310 |
| variant1_ssend | 10000+10000 | 9 | 4.826 | 4.372 | 1.104 |
| variant1_ssend | 10000+10000 | 17 | 4.826 | 7.630 | 0.632 |
| variant1_ssend | 100+100000 | 5 | 19.085 | 12.379 | 1.542 |
| variant1_ssend | 100+100000 | 9 | 19.085 | 13.647 | 1.398 |
| variant1_ssend | 100+100000 | 17 | 19.085 | 18.306 | 1.043 |
| variant1_1 | 16+16 | 5 | 0.606 | 1.346 | 0.451 |
| variant1_1 | 10000+10000 | 5 | 4.037 | 2.986 | 1.352 |
| variant1_1 | 10000+10000 | 9 | 4.037 | 3.451 | 1.170 |
| variant1_1 | 10000+10000 | 17 | 4.037 | 5.343 | 0.756 |
| variant1_1 | 100+100000 | 5 | 18.854 | 11.912 | 1.583 |
| variant1_1 | 100+100000 | 9 | 18.854 | 13.139 | 1.435 |
| variant1_1 | 100+100000 | 17 | 18.854 | 17.239 | 1.094 |
| variant2 | 16+16 | 4 | 0.519 | 1.322 | 0.393 |
| variant2 | 1000+1000 | 4 | 0.847 | 1.958 | 0.433 |
| variant2 | 1000+1000 | 8 | 0.847 | 1.984 | 0.427 |
| variant2 | 1000+1000 | 16 | 0.847 | 3.850 | 0.220 |
| variant2 | 100+100000 | 4 | 19.003 | 12.614 | 1.507 |
| variant2 | 100+100000 | 8 | 19.003 | 14.256 | 1.333 |
| variant2 | 100+100000 | 16 | 19.003 | 17.669 | 1.075 |
| variant3 | 16+16 | 5 | 0.781 | 1.532 | 0.510 |
| variant3 | 10000+10000 | 5 | 3.648 | 3.069 | 1.189 |
| variant3 | 10000+10000 | 9 | 3.648 | 4.217 | 0.865 |
| variant3 | 10000+10000 | 17 | 3.648 | 5.388 | 0.677 |
| variant3 | 100+100000 | 5 | 19.669 | 12.725 | 1.546 |
| variant3 | 100+100000 | 9 | 19.669 | 14.292 | 1.376 |
| variant3 | 100+100000 | 17 | 19.669 | 17.460 | 1.126 |

Every individual time is in `Code/lab_3/times.csv`.

## Analysis

- **The addition is not where the time goes.** Timing the phases of the sequential program for 100+100000 digits: reading ~18-22 ms (one `fscanf` per digit), the addition ~0.2 ms, writing ~3.5 ms. So splitting the addition among processes cannot save much; most of the work is file I/O on process 0, which every variant does alone.
- **Where the ~1.5x on 100+100000 comes from.** Timing the phases inside variant 2 shows that process 0 reads the same file in ~10 ms instead of ~18 ms. That accounts for the speedup, not the parallel addition. It is not caused by `MPI_Init`, `mpiexec`, or other processes waiting in a barrier (each was tested separately with the sequential code and stayed at ~18 ms), so the exact cause is still open.
- **16+16:** starting the communication costs ~1 ms, the whole sequential program takes ~0.5 ms. Every variant is slower (speedup 0.3-0.5).
- **More processes = slower.** The carry has to go through the processes one after another, and every extra process adds messages for process 0 to send and receive. For 10000+10000 the best result is always with 5 processes (1.39x for variant 1); with 17 every variant is below 1.
- **`MPI_Ssend` vs `MPI_Send`:** synchronous sends are slower when messages dominate: 1.78 vs 1.18 ms for 16+16, 7.63 vs 6.10 ms for 10000+10000 with 17 processes. Process 0 has to wait for each worker to start receiving instead of handing the data to MPI and moving on. For 100000 digits reading dominates and the two are about equal.
- **Variant 1_1** is the fastest variant 1 in almost every case (e.g. 5.34 vs 6.10 ms with 17 processes for 10000+10000): the addition runs while the carry is still on its way, and only the short carry fix waits for it.
- **Variant 2** reads the whole input before any other process can start, so nothing overlaps with reading. For 1000+1000 it is 2-4x slower than sequential; for 100000 digits it ends up close to the others because reading dominates everywhere.
- **Variant 3:** non-blocking communication helps most with many processes (5.39 vs 6.10 ms for variant 1 with 17 processes, 10000+10000), since process 0 does not block on each send in turn. With fewer processes it is the same as variant 1 or slower (4.22 vs 3.75 ms with 9 processes).
