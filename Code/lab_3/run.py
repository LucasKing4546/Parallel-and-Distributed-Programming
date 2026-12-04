import csv
import filecmp
import os
import random
import subprocess

RUNS = 10
TESTS = [  # program, N1, N2, process counts
    ("variant1", 16, 16, [5]), ("variant1", 10000, 10000, [5, 9, 17]), ("variant1", 100, 100000, [5, 9, 17]),
    ("variant1_ssend", 16, 16, [5]), ("variant1_ssend", 10000, 10000, [5, 9, 17]), ("variant1_ssend", 100, 100000, [5, 9, 17]),
    ("variant1_1", 16, 16, [5]), ("variant1_1", 10000, 10000, [5, 9, 17]), ("variant1_1", 100, 100000, [5, 9, 17]),
    ("variant2", 16, 16, [4]), ("variant2", 1000, 1000, [4, 8, 16]), ("variant2", 100, 100000, [4, 8, 16]),
    ("variant3", 16, 16, [5]), ("variant3", 10000, 10000, [5, 9, 17]), ("variant3", 100, 100000, [5, 9, 17]),
]


def write_number(path, n, digits):
    if digits is None:  # least significant digit first, the most significant one is not 0
        digits = "".join(random.choices("0123456789", k=n - 1)) + random.choice("123456789")
    with open(path, "w") as f:
        f.write(f"{n}\n{digits}\n")


def run(cmd):
    result = subprocess.run(cmd, capture_output=True, text=True, check=True)
    return float(result.stdout)


MPI = ["-I", os.environ["MSMPI_INC"], "-L", os.environ["MSMPI_LIB64"], "-lmsmpi"]
subprocess.run(["g++", "-O2", "-static", "-o", "sequential", "sequential.cpp"], check=True)
subprocess.run(["g++", "-O2", "-static", "-o", "variant1", "variant1.cpp"] + MPI, check=True)
subprocess.run(["g++", "-O2", "-static", "-DMPI_Send=MPI_Ssend", "-o", "variant1_ssend", "variant1.cpp"] + MPI, check=True)
subprocess.run(["g++", "-O2", "-static", "-o", "variant1_1", "variant1_1.cpp"] + MPI, check=True)
subprocess.run(["g++", "-O2", "-static", "-o", "variant2", "variant2.cpp"] + MPI, check=True)
subprocess.run(["g++", "-O2", "-static", "-o", "variant3", "variant3.cpp"] + MPI, check=True)

with open("times.csv", "w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(["program", "size", "processes", "run", "time_ms"])
    for name, n1, n2, processes in TESTS:
        write_number("Numar1.txt", n1, "9999444444449999" if n1 == 16 else None)
        write_number("Numar2.txt", n2, "9999555555559999" if n2 == 16 else None)
        size = f"{n1}+{n2}"

        seq_times = [run(["./sequential", "Numar3_seq.txt"]) for _ in range(RUNS)]
        seq_avg = sum(seq_times) / RUNS
        for i, t in enumerate(seq_times):
            writer.writerow(["sequential", size, 1, i + 1, t])

        for p in processes:
            par_times = []
            for i in range(RUNS):
                t = run(["mpiexec", "-n", str(p), f"{name}.exe", "Numar3.txt"])
                if not filecmp.cmp("Numar3_seq.txt", "Numar3.txt", shallow=False):
                    raise Exception(f"{name} {size} p={p}: run {i + 1} gave a different sum!")
                par_times.append(t)
                writer.writerow([name, size, p, i + 1, t])
            par_avg = sum(par_times) / RUNS
            print(f"{name} | {size} | sequential: {seq_avg:.4f} ms | p={p}: {par_avg:.4f} ms, speedup {seq_avg / par_avg:.4f}", flush=True)
