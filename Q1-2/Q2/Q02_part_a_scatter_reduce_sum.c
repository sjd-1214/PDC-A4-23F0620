// Q2A: parallel array sum with MPI_Scatter + MPI_Reduce
#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

#define N 1000000

static void check_mpi(int rc, const char *call, int rank)
{
    if (rc != MPI_SUCCESS) {
        char msg[MPI_MAX_ERROR_STRING];
        int len = 0;
        // MPI_Error_string: convert error code to text
        MPI_Error_string(rc, msg, &len);
        fprintf(stderr, "[Rank %d] %s failed: %s\n", rank, call, msg);
        // MPI_Abort: stop all processes
        MPI_Abort(MPI_COMM_WORLD, rc);
    }
}

int main(int argc, char *argv[])
{
    int rank = -1, size = 0, rc;
    int *arr = NULL;

    // MPI_Init: start MPI
    rc = MPI_Init(&argc, &argv);
    if (rc != MPI_SUCCESS) {
        fprintf(stderr, "MPI_Init failed\n");
        return EXIT_FAILURE;
    }

    // MPI_Comm_set_errhandler: return error codes instead of aborting
    MPI_Comm_set_errhandler(MPI_COMM_WORLD, MPI_ERRORS_RETURN);

    // MPI_Comm_rank: get this process's rank
    rc = MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    check_mpi(rc, "MPI_Comm_rank", rank);

    // MPI_Comm_size: get number of processes
    rc = MPI_Comm_size(MPI_COMM_WORLD, &size);
    check_mpi(rc, "MPI_Comm_size", rank);

    if (N % size != 0) {
        if (rank == 0)
            fprintf(stderr, "Error: N = %d must be divisible by p = %d\n", N, size);
        // MPI_Finalize: shut down MPI
        MPI_Finalize();
        return EXIT_FAILURE;
    }

    int chunk = N / size;

    if (rank == 0) {
        arr = malloc(N * sizeof(int));
        if (arr == NULL) {
            fprintf(stderr, "[Rank 0] malloc failed\n");
            // MPI_Abort: stop all processes
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        }
        for (int i = 0; i < N; i++)
            arr[i] = i + 1;
    }

    int *local = malloc(chunk * sizeof(int));
    if (local == NULL) {
        fprintf(stderr, "[Rank %d] malloc failed\n", rank);
        // MPI_Abort: stop all processes
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
    }

    // MPI_Barrier: sync all processes before timing
    rc = MPI_Barrier(MPI_COMM_WORLD);
    check_mpi(rc, "MPI_Barrier", rank);

    // MPI_Wtime: wall-clock time
    double t_start = MPI_Wtime();

    // MPI_Scatter: split root's array into equal chunks for all processes
    rc = MPI_Scatter(arr, chunk, MPI_INT, local, chunk, MPI_INT, 0, MPI_COMM_WORLD);
    check_mpi(rc, "MPI_Scatter", rank);

    long long local_sum = 0;
    for (int i = 0; i < chunk; i++)
        local_sum += local[i];

    long long global_sum = 0;
    // MPI_Reduce: sum all local values onto root
    rc = MPI_Reduce(&local_sum, &global_sum, 1, MPI_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD);
    check_mpi(rc, "MPI_Reduce", rank);

    // MPI_Wtime: wall-clock time
    double t_end = MPI_Wtime();

    printf("Process %d: local sum of %d elements = %lld\n", rank, chunk, local_sum);
    fflush(stdout);

    if (rank == 0) {
        long long expected = (long long)N * (N + 1) / 2;
        printf("\nGlobal sum = %lld\n", global_sum);
        printf("Expected   = %lld  (N*(N+1)/2)\n", expected);
        printf("Result     : %s\n", global_sum == expected ? "PASS" : "FAIL");
        printf("Processes  : %d\n", size);
        printf("Elapsed    : %.6f seconds\n", t_end - t_start);
        fflush(stdout);
        free(arr);
    }

    free(local);

    // MPI_Finalize: shut down MPI
    MPI_Finalize();
    return EXIT_SUCCESS;
}
