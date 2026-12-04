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
    int n, n1, n2;
    FILE *f1, *f2;
    double start_time;

    if (rank == 0) {
        start_time = MPI_Wtime();
        f1 = fopen("Numar1.txt", "r");
        f2 = fopen("Numar2.txt", "r");
        fscanf(f1, "%d", &n1);
        fscanf(f2, "%d", &n2);
        n = n1 > n2 ? n1 : n2;
    }
    MPI_Bcast(&n, 1, MPI_INT, 0, MPI_COMM_WORLD);
    int chunk_size = n / (size - 1);
    int last_size = n - (size - 2) * chunk_size;

    if (rank == 0) {
        unsigned char* a = new unsigned char[last_size];
        unsigned char* b = new unsigned char[last_size];
        for (int i = 1; i < size; i++) {
            int len = i == size - 1 ? last_size : chunk_size;
            readDigits(f1, &n1, a, len);
            readDigits(f2, &n2, b, len);
            MPI_Send(a, len, MPI_UNSIGNED_CHAR, i, 1, MPI_COMM_WORLD);
            MPI_Send(b, len, MPI_UNSIGNED_CHAR, i, 2, MPI_COMM_WORLD);
        }

        FILE* out = fopen(argv[1], "w");
        for (int i = 1; i < size; i++) {
            int len = i == size - 1 ? last_size : chunk_size;
            MPI_Recv(a, len, MPI_UNSIGNED_CHAR, i, 3, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            for (int j = 0; j < len; j++)  
                fputc('0' + a[j], out);
        }
        int carry;
        MPI_Recv(&carry, 1, MPI_INT, size - 1, 4, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        if (carry) fputc('1', out);
        fclose(out);
        printf("%f\n", (MPI_Wtime() - start_time) * 1000);

        delete[] a;
        delete[] b;
    }
    else {
        int len = rank == size - 1 ? last_size : chunk_size;
        unsigned char* a = new unsigned char[len];
        unsigned char* b = new unsigned char[len];
        unsigned char* c = new unsigned char[len];

        MPI_Recv(a, len, MPI_UNSIGNED_CHAR, 0, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Recv(b, len, MPI_UNSIGNED_CHAR, 0, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        int carry = 0;
        if (rank > 1) MPI_Recv(&carry, 1, MPI_INT, rank - 1, 5, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        for (int i = 0; i < len; i++) {
            int d = a[i] + b[i] + carry;
            c[i] = d % 10;
            carry = d / 10;
        }

        if (rank < size - 1) MPI_Send(&carry, 1, MPI_INT, rank + 1, 5, MPI_COMM_WORLD);
        MPI_Send(c, len, MPI_UNSIGNED_CHAR, 0, 3, MPI_COMM_WORLD);
        if (rank == size - 1) MPI_Send(&carry, 1, MPI_INT, 0, 4, MPI_COMM_WORLD);

        delete[] a;
        delete[] b;
        delete[] c;
    }
    MPI_Finalize();
    return 0;
}
