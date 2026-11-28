// Q1C: all-to-all exchange with MPI_Send/MPI_Recv, pairwise ordering
#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

#define TAG 20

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
    MPI_Status status;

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

    int *local_data = malloc(size * sizeof(int));
    int *recv_buf   = malloc(size * sizeof(int));
    if (local_data == NULL || recv_buf == NULL) {
        fprintf(stderr, "[Rank %d] malloc failed\n", rank);
        // MPI_Abort: stop all processes
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
    }

    for (int i = 0; i < size; i++)
        local_data[i] = rank * 10 + i;

    recv_buf[rank] = local_data[rank];

    for (int j = 0; j < size; j++) {
        if (j == rank)
            continue;

        // lower rank sends first, higher rank receives first -> no deadlock
        if (rank < j) {
            // MPI_Send: blocking send
            rc = MPI_Send(&local_data[j], 1, MPI_INT, j, TAG, MPI_COMM_WORLD);
            check_mpi(rc, "MPI_Send", rank);

            // MPI_Recv: blocking receive
            rc = MPI_Recv(&recv_buf[j], 1, MPI_INT, j, TAG, MPI_COMM_WORLD, &status);
            check_mpi(rc, "MPI_Recv", rank);
        } else {
            // MPI_Recv: blocking receive
            rc = MPI_Recv(&recv_buf[j], 1, MPI_INT, j, TAG, MPI_COMM_WORLD, &status);
            check_mpi(rc, "MPI_Recv", rank);

            // MPI_Send: blocking send
            rc = MPI_Send(&local_data[j], 1, MPI_INT, j, TAG, MPI_COMM_WORLD);
            check_mpi(rc, "MPI_Send", rank);
        }
    }

    int ok = 1;
    for (int i = 0; i < size; i++) {
        if (recv_buf[i] != i * 10 + rank)
            ok = 0;
    }

    printf("Process %d: recv_buf = [", rank);
    for (int i = 0; i < size; i++)
        printf(" %d", recv_buf[i]);
    printf(" ]  verification: %s\n", ok ? "PASS" : "FAIL");
    fflush(stdout);

    free(local_data);
    free(recv_buf);

    // MPI_Finalize: shut down MPI
    MPI_Finalize();
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
