// Q2C: y = A*x with MPI_Bcast, MPI_Scatter, MPI_Gather
#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

#define M 8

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
    int A[M * M];
    int x[M];
    int y[M];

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

    if (M % size != 0) {
        if (rank == 0)
            fprintf(stderr, "Error: M = %d must be divisible by p = %d\n", M, size);
        // MPI_Finalize: shut down MPI
        MPI_Finalize();
        return EXIT_FAILURE;
    }

    int rows = M / size;

    if (rank == 0) {
        for (int i = 0; i < M; i++) {
            x[i] = i + 1;
            for (int j = 0; j < M; j++)
                A[i * M + j] = i + j;
        }
    }

    // MPI_Bcast: copy root's data to all processes
    rc = MPI_Bcast(x, M, MPI_INT, 0, MPI_COMM_WORLD);
    check_mpi(rc, "MPI_Bcast", rank);

    int local_A[M * M];
    // MPI_Scatter: split root's array into equal chunks for all processes
    rc = MPI_Scatter(A, rows * M, MPI_INT, local_A, rows * M, MPI_INT, 0, MPI_COMM_WORLD);
    check_mpi(rc, "MPI_Scatter", rank);

    int local_y[M];
    for (int r = 0; r < rows; r++) {
        local_y[r] = 0;
        for (int j = 0; j < M; j++)
            local_y[r] += local_A[r * M + j] * x[j];
    }

    printf("Process %d: computed rows %d..%d\n", rank, rank * rows, rank * rows + rows - 1);
    fflush(stdout);

    // MPI_Gather: collect one block from every process onto root
    rc = MPI_Gather(local_y, rows, MPI_INT, y, rows, MPI_INT, 0, MPI_COMM_WORLD);
    check_mpi(rc, "MPI_Gather", rank);

    if (rank == 0) {
        int y_serial[M];
        int ok = 1;
        for (int i = 0; i < M; i++) {
            y_serial[i] = 0;
            for (int j = 0; j < M; j++)
                y_serial[i] += A[i * M + j] * x[j];
            if (y_serial[i] != y[i])
                ok = 0;
        }

        printf("\nParallel y (p = %d): [", size);
        for (int i = 0; i < M; i++)
            printf(" %d", y[i]);
        printf(" ]\n");

        printf("Serial   y        : [");
        for (int i = 0; i < M; i++)
            printf(" %d", y_serial[i]);
        printf(" ]\n");

        printf("Verification      : %s\n", ok ? "PASS" : "FAIL");
        fflush(stdout);
    }

    // MPI_Finalize: shut down MPI
    MPI_Finalize();
    return EXIT_SUCCESS;
}
