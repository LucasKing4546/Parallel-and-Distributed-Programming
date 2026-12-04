import csv
import filecmp
import random
import subprocess

RUNS = 10
STUDENTS = 300
FILES = 10
TESTS = [(m, pr, pw) for m in (20, 50) for pr in (2, 4, 6) for pw in (2, 4, 12)]


def write_input():
    totals = {}
    banned = set()
    for k in range(1, FILES + 1):
        # random subset in random order: who submitted, in submission order
        ids = random.sample(range(1, STUDENTS + 1), random.randint(250, 300))
        with open(f"project{k}.txt", "w") as f:
            for i in ids:
                # about 1% of the grades are -1 (improper AI usage)
                g = -1 if random.random() < 0.01 else random.randint(1, 10)
                if g == -1:
                    banned.add(i)
                totals[i] = totals.get(i, 0) + g
                f.write(f"{i} {g}\n")
    return {i: t for i, t in totals.items() if i not in banned}, banned


def check_seq(totals, banned):
    with open("Results_seq.txt") as f:
        got = [(int(a), float(b)) for a, b in (line.split() for line in f)]
    assert got == [(i, totals[i] / 10) for i in sorted(totals)], "sequential results are wrong!"
    with open("Banned_seq.txt") as f:
        assert [int(line) for line in f] == sorted(banned), "sequential banned list is wrong!"


def run(cmd):
    # timeout: a deadlock fails instead of hanging forever
    result = subprocess.run(cmd, capture_output=True, text=True, timeout=60)
    if result.returncode != 0:
        raise Exception(f"{' '.join(cmd)} failed:\n{result.stderr}")
    return float(result.stdout)


for name in ["sequential", "parallel"]:
    subprocess.run(["g++", "-O2", "-std=c++20", "-pthread", "-static", "-o", name, name + ".cpp"], check=True)
totals, banned = write_input()
print(f"{len(totals)} students in the results, {len(banned)} banned")
rows = []

seq_times = [run(["./sequential", "Results_seq.txt", "Banned_seq.txt"]) for _ in range(RUNS)]
check_seq(totals, banned)
seq_avg = sum(seq_times) / RUNS
rows += [["sequential", "", "", i + 1, t] for i, t in enumerate(seq_times)]
print(f"sequential: {seq_avg:.4f} ms", flush=True)

for m, pr, pw in TESTS:
    par_times = []
    for i in range(RUNS):
        t = run(["./parallel", "Results.txt", "Banned.txt", str(pr), str(pw), str(m)])
        for seq, par in [("Results_seq.txt", "Results.txt"), ("Banned_seq.txt", "Banned.txt")]:
            if not filecmp.cmp(seq, par, shallow=False):
                raise Exception(f"MAX={m} p_r={pr} p_w={pw}: run {i + 1} gave a different {par}!")
        par_times.append(t)
        rows.append([m, pr, pw, i + 1, t])
    par_avg = sum(par_times) / RUNS
    print(f"MAX={m} p_r={pr} p_w={pw}: {par_avg:.4f} ms, speedup {seq_avg / par_avg:.4f}", flush=True)

with open("times.csv", "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(["MAX", "p_r", "p_w", "run", "time_ms"])
    writer.writerows(rows)
