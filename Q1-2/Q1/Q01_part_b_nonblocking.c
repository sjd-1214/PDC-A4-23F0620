// Q1B v2: ring with MPI_Isend/MPI_Irecv + MPI_Waitall
#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

#define TAG 10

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
    MPI_Request requests[2];
    MPI_Status  statuses[2];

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

    int next = (rank + 1) % size;
    int prev = (rank - 1 + size) % size;
    int sent = rank;
    int val  = -1;

    // post both calls before waiting -> no deadlock
    // MPI_Irecv: non-blocking receive, returns immediately
    rc = MPI_Irecv(&val, 1, MPI_INT, prev, TAG, MPI_COMM_WORLD, &requests[0]);
    check_mpi(rc, "MPI_Irecv", rank);

    // MPI_Isend: non-blocking send, returns immediately
    rc = MPI_Isend(&sent, 1, MPI_INT, next, TAG, MPI_COMM_WORLD, &requests[1]);
    check_mpi(rc, "MPI_Isend", rank);

    // MPI_Waitall: wait until all requests finish
    rc = MPI_Waitall(2, requests, statuses);
    check_mpi(rc, "MPI_Waitall", rank);

    printf("Process %d: sent %d to P%d, received %d from P%d\n",
           rank, sent, next, val, prev);
    fflush(stdout);

    // MPI_Finalize: shut down MPI
    MPI_Finalize();
    return EXIT_SUCCESS;
}
