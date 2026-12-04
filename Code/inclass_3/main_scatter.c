#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

void generateRandom(int n, int* arr) {
    for (int i = 0; i < n; i++) {
        arr[i] = rand() % 100;
    }
}

void product(int* arr1, int* arr2, int* result, int n) {
    for (int i = 0; i < n; i++) {
        result[i] = arr1[i] * arr2[i];
    }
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
    int n = 100;
    int* a = (int*)malloc(n * sizeof(int));
    int* b = (int*)malloc(n * sizeof(int));
    int* c = (int*)malloc(n * sizeof(int));
    int* c_parallel = (int*)malloc(n * sizeof(int));
    int chunk_size;
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    chunk_size = n / size;

    int* a_chunk = (int*)malloc(chunk_size * sizeof(int));
    int* b_chunk = (int*)malloc(chunk_size * sizeof(int));
    int* c_chunk = (int*)malloc(chunk_size * sizeof(int));

    double parallel_start_time;

    if (rank == 0) {
        generateRandom(n, a);
        generateRandom(n, b);

        double start_time = MPI_Wtime();
        product(a, b, c, n);
        double end_time = MPI_Wtime();
        printf("Serial time: %f seconds\n", end_time - start_time);


        parallel_start_time = MPI_Wtime();
    }

    MPI_Scatter(a, chunk_size, MPI_INT, a_chunk, chunk_size, MPI_INT, 0, MPI_COMM_WORLD);

    MPI_Scatter(b, chunk_size, MPI_INT, b_chunk, chunk_size, MPI_INT, 0, MPI_COMM_WORLD);

    for (int i = 0; i < chunk_size; i++) {
        c_chunk[i] = a_chunk[i] * b_chunk[i];
    }

    MPI_Gather(c_chunk, chunk_size, MPI_INT, c_parallel, chunk_size, MPI_INT, 0, MPI_COMM_WORLD);
    
    if (rank == 0) {
        double parallel_end_time = MPI_Wtime();
        printf("Parallel time: %f seconds\n", parallel_end_time - parallel_start_time);

        printf("Results are %s\n", compare(n, c, c_parallel) ? "the same" : "different");

        free(a);
        free(b);
        free(c);
        free(c_parallel);
        free(a_chunk);
        free(b_chunk);
        free(c_chunk);
    }
    MPI_Finalize();
    return 0;
}