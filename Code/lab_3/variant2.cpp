#include <mpi.h>
#include <stdio.h>

void readDigits(FILE* f, int* left, unsigned char* d, int len) {
    for (int i = 0; i < len; i++) {
        char c = '0';
        if (*left > 0) {
            fscanf(f, " %c", &c);
            (*left)--;
        }
        d[i] = c - '0';
    }
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    int n, n1, n2, real_n;
    unsigned char *a = NULL, *b = NULL, *c = NULL;
    double start_time;

    if (rank == 0) {
        start_time = MPI_Wtime();
        FILE* f1 = fopen("Numar1.txt", "r");
        FILE* f2 = fopen("Numar2.txt", "r");
        fscanf(f1, "%d", &n1);
        fscanf(f2, "%d", &n2);
        real_n = n1 > n2 ? n1 : n2;
        n = (real_n + size - 1) / size * size;
        a = new unsigned char[n];
        b = new unsigned char[n];
        c = new unsigned char[n];
        readDigits(f1, &n1, a, n);
        readDigits(f2, &n2, b, n);
    }
    MPI_Bcast(&n, 1, MPI_INT, 0, MPI_COMM_WORLD);
    int chunk_size = n / size;
    unsigned char* a_chunk = new unsigned char[chunk_size];
    unsigned char* b_chunk = new unsigned char[chunk_size];
    unsigned char* c_chunk = new unsigned char[chunk_size];

    MPI_Scatter(a, chunk_size, MPI_UNSIGNED_CHAR, a_chunk, chunk_size, MPI_UNSIGNED_CHAR, 0, MPI_COMM_WORLD);
    MPI_Scatter(b, chunk_size, MPI_UNSIGNED_CHAR, b_chunk, chunk_size, MPI_UNSIGNED_CHAR, 0, MPI_COMM_WORLD);

    int carry = 0;
    if (rank > 0) MPI_Recv(&carry, 1, MPI_INT, rank - 1, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    for (int i = 0; i < chunk_size; i++) {
        int d = a_chunk[i] + b_chunk[i] + carry;
        c_chunk[i] = d % 10;
        carry = d / 10;
    }
    if (rank < size - 1) MPI_Send(&carry, 1, MPI_INT, rank + 1, 1, MPI_COMM_WORLD);

    MPI_Gather(c_chunk, chunk_size, MPI_UNSIGNED_CHAR, c, chunk_size, MPI_UNSIGNED_CHAR, 0, MPI_COMM_WORLD);
    if (rank == size - 1) MPI_Send(&carry, 1, MPI_INT, 0, 2, MPI_COMM_WORLD);

    if (rank == 0) {
        MPI_Recv(&carry, 1, MPI_INT, size - 1, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        while (n > real_n && c[n - 1] == 0) n--;  // drop the padding zeros

        FILE* out = fopen(argv[1], "w");
        for (int i = 0; i < n; i++) fputc('0' + c[i], out);
        if (carry) fputc('1', out);
        fclose(out);
        printf("%f\n", (MPI_Wtime() - start_time) * 1000);

        delete[] a;
        delete[] b;
        delete[] c;
    }
    delete[] a_chunk;
    delete[] b_chunk;
    delete[] c_chunk;
    MPI_Finalize();
    return 0;
}
