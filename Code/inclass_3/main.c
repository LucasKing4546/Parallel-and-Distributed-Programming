#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

int* generateRandom(int n) {
    int* arr = (int*)malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) {
        arr[i] = rand() % 100;
    }
    return arr;
}

int* product(int* arr1, int* arr2, int n) {
    int* result = (int*)malloc(n * sizeof(int));
    for (int i = 0; i < n; i++) {
        result[i] = arr1[i] * arr2[i];
    }
    return result;
}

int compare(int n, int* arr1, int* arr2) {
    for (int i = 0; i < n; i++) {
        if (arr1[i] != arr2[i]) {
            return 0;
        }
    }
    return 1;
}

int main(int argc, char** argv) {
    int* a = NULL;
    int* b = NULL;
    int* c = NULL;
    int* c_parallel = NULL;
    int n = 100;
    int chunk_size;
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    chunk_size = n / (size - 1);
    if (rank == 0) {
        a = generateRandom(n);
        b = generateRandom(n);

        double start_time = MPI_Wtime();
        c = product(a, b, n);
        double end_time = MPI_Wtime();
        printf("Serial time: %f seconds\n", end_time - start_time);

        c_parallel = (int*)malloc(n * sizeof(int));

        double parallel_start_time = MPI_Wtime();
        for (int i = 1; i < size; i++) {
            MPI_Send(a + (i - 1) * chunk_size, chunk_size, MPI_INT, i, 1, MPI_COMM_WORLD);
        }

        for (int i = 1; i < size; i++) {
            MPI_Send(b + (i - 1) * chunk_size, chunk_size, MPI_INT, i, 2, MPI_COMM_WORLD);
        }

        for (int i = 1; i < size; i++) {
            MPI_Recv(c_parallel + (i - 1) * chunk_size, chunk_size, MPI_INT, i, 3, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }
        double parallel_end_time = MPI_Wtime();
        printf("Parallel time: %f seconds\n", parallel_end_time - parallel_start_time);

        printf("Results are %s\n", compare(n, c, c_parallel) ? "the same" : "different");

        free(a);
        free(b);
        free(c);
        free(c_parallel);
    }
    else{
        int* a_chunk = (int*)malloc(chunk_size * sizeof(int));
        int* b_chunk = (int*)malloc(chunk_size * sizeof(int));
        int* c_chunk = (int*)malloc(chunk_size * sizeof(int));

        MPI_Recv(a_chunk, chunk_size, MPI_INT, 0, 1, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        MPI_Recv(b_chunk, chunk_size, MPI_INT, 0, 2, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        for (int i = 0; i < chunk_size; i++) {
            c_chunk[i] = a_chunk[i] * b_chunk[i];
        }

        MPI_Send(c_chunk, chunk_size, MPI_INT, 0, 3, MPI_COMM_WORLD);

        free(a_chunk);
        free(b_chunk);
        free(c_chunk);
    }
    MPI_Finalize();
    return 0;
}