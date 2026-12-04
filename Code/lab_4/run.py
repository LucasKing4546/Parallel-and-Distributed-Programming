import csv
import filecmp
import random
import subprocess

RUNS = 10
STUDENTS = 100
FILES = 10
TESTS = [(p, pr) for pr in (2, 3) for p in (4, 8, 16)]


def write_input():
    totals = {}
    for k in range(1, FILES + 1):
        # random subset in random order: who submitted, in submission order
        ids = random.sample(range(1, STUDENTS + 1), random.randint(70, 100))
        with open(f"project{k}.txt", "w") as f:
            for i in ids:
                g = random.randint(1, 10)
                totals[i] = totals.get(i, 0) + g
                f.write(f"{i} {g}\n")
    return totals


def check_seq(totals):
    with open("Results_seq.txt") as f:
        got = [(int(a), float(b)) for a, b in (line.split() for line in f)]
    assert got == [(i, totals[i] / 10) for i in sorted(totals)], "sequential output is wrong!"


def run(cmd):
    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.returncode != 0:
        raise Exception(f"{' '.join(cmd)} failed:\n{result.stderr}")
    return float(result.stdout)


for name in ["sequential", "parallel"]:
    subprocess.run(["g++", "-O2", "-std=c++20", "-pthread", "-static", "-o", name, name + ".cpp"], check=True)
totals = write_input()
rows = []

seq_times = [run(["./sequential", "Results_seq.txt"]) for _ in range(RUNS)]
check_seq(totals)
seq_avg = sum(seq_times) / RUNS
rows += [["sequential", "", i + 1, t] for i, t in enumerate(seq_times)]
print(f"sequential: {seq_avg:.4f} ms", flush=True)

for p, pr in TESTS:
    par_times = []
    for i in range(RUNS):
        t = run(["./parallel", "Results.txt", str(p), str(pr)])
        if not filecmp.cmp("Results_seq.txt", "Results.txt", shallow=False):
            raise Exception(f"p={p} p_r={pr}: run {i + 1} gave a different output!")
        par_times.append(t)
        rows.append([p, pr, i + 1, t])
    par_avg = sum(par_times) / RUNS
    print(f"p={p} p_r={pr}: {par_avg:.4f} ms, speedup {seq_avg / par_avg:.4f}", flush=True)

with open("times.csv", "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(["p", "p_r", "run", "time_ms"])
    writer.writerows(rows)
