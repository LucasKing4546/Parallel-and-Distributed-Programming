#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

void generateRandom(int n, int* arr) {
    for (int i = 0; i < n; i++) {
        arr[i] = rand() % 100;
    }
}

int dot_product(int* arr1, int* arr2, int n) {
    int result = 0;
    for (int i = 0; i < n; i++) {
        result += arr1[i] * arr2[i];
    }
    return result;
}

int compare(int n, int c1, int c2) {
    return c1 == c2;
}

int main(int argc, char** argv) {
    int n = 100;
    int* a = (int*)malloc(n * sizeof(int));
    int* b = (int*)malloc(n * sizeof(int));
    int c=0;
    int c_parallel=0;
    int chunk_size;
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    chunk_size = n / size;

    int* a_chunk = (int*)malloc(chunk_size * sizeof(int));
    int* b_chunk = (int*)malloc(chunk_size * sizeof(int));
    int c_chunk = 0;
    double parallel_start_time;

    if (rank == 0) {
        generateRandom(n, a);
        generateRandom(n, b);

        double start_time = MPI_Wtime();
        c = dot_product(a, b, n);
        double end_time = MPI_Wtime();
        printf("Serial time: %f seconds\n", end_time - start_time);

        parallel_start_time = MPI_Wtime();
    }

    MPI_Scatter(a, chunk_size, MPI_INT, a_chunk, chunk_size, MPI_INT, 0, MPI_COMM_WORLD);

    MPI_Scatter(b, chunk_size, MPI_INT, b_chunk, chunk_size, MPI_INT, 0, MPI_COMM_WORLD);

    for (int i = 0; i < chunk_size; i++) {
        c_chunk += a_chunk[i] * b_chunk[i];
    }

    if (rank != 0){
        MPI_Send(&c_chunk, 1, MPI_INT, 0, 3, MPI_COMM_WORLD);
    }
    
    if (rank == 0) {
        MPI_Request arrStatus[size - 1];
        int arrChunk[size - 1];
        int flags[size - 1];
        for (int i = 0; i < size - 1; i++) {
            flags[i] = 0;
        }
        c_parallel += c_chunk;
        for (int i = 1; i < size; i++) {
            MPI_Irecv(&arrChunk[i - 1], 1, MPI_INT, i, 3, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }

        int num_requests = size - 1;

        while (num_requests > 0) {
            for (int i = 1; i < size; i++) {
                if (!flags[i - 1]) {
                    MPI_Test(&arrStatus[i - 1], &flags[i - 1], MPI_STATUS_IGNORE);
                    if (flags[i - 1]) {
                        c_parallel += arrChunk[i - 1];
                        num_requests--;
                    }
                }
            }
        }
        double parallel_end_time = MPI_Wtime();
        printf("Parallel time: %f seconds\n", parallel_end_time - parallel_start_time);

        printf("Results are %s\n", compare(n, c, c_parallel) ? "the same" : "different");

        free(a);
        free(b);
        free(a_chunk);
        free(b_chunk);
    }
    MPI_Finalize();
    return 0;
}