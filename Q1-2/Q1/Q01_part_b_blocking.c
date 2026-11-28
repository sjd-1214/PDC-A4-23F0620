// Q1B v1: ring with blocking MPI_Send/MPI_Recv, even/odd ordering
#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

#define TAG 89

static void check_mpi(int rc, char *call, int rank){
    if (rc != MPI_SUCCESS){
        char msg[MPI_MAX_ERROR_STRING];
        int len = 0;

        // MPI_Error_string: convert error code to text
        MPI_Error_string(rc, msg, &len);
        fprintf(stderr, "[rank %d] %s failed: %s\n",rank, call, msg);
        // MPI_Abort: stop all processes
        MPI_Abort(MPI_COMM_WORLD,rc);
    }
}

int main (int argc, char *argv[]){

    int rank = -1,rc,size = 0;
    MPI_Status status;

    // MPI_Init: start MPI
    rc = MPI_Init(&argc, &argv);
    if( rc != MPI_SUCCESS){
        fprintf(stderr, "MPI_Init Failure\n");
        return EXIT_FAILURE;
    }

    // MPI_Comm_set_errhandler: return error codes instead of aborting
    MPI_Comm_set_errhandler(MPI_COMM_WORLD, MPI_ERRORS_RETURN);

    // MPI_Comm_rank: get this process's rank
    rc = MPI_Comm_rank(MPI_COMM_WORLD,&rank);
    check_mpi(rc, "MPI_Comm_rank", rank);

    // MPI_Comm_size: get number of processes
    rc = MPI_Comm_size(MPI_COMM_WORLD, &size);
    check_mpi(rc, "MPI_Comm_Size", rank);

    int next = (rank + 1 ) % size;
    int prev = (rank -1 + size) % size;
    int received = -1;
    int sent = rank;

    // even ranks send first, odd ranks receive first -> no deadlock
    if (rank % 2  == 0){

        // MPI_Send: blocking send
        rc = MPI_Send(&sent, 1, MPI_INT, next, TAG, MPI_COMM_WORLD);
        check_mpi(rc, "MPI_Send", rank);

        // MPI_Recv: blocking receive
        rc = MPI_Recv(&received, 1, MPI_INT, prev, TAG, MPI_COMM_WORLD,&status);
        check_mpi(rc, "MPI_Recv", rank);
    }
    else{
        // MPI_Recv: blocking receive
        rc = MPI_Recv(&received, 1, MPI_INT, prev, TAG, MPI_COMM_WORLD,&status);
        check_mpi(rc, "MPI_Recv", rank);

        // MPI_Send: blocking send
        rc = MPI_Send(&sent, 1, MPI_INT, next, TAG, MPI_COMM_WORLD);
        check_mpi(rc, "MPI_Send", rank);
    }

    printf("Process %d: sent %d to P%d, received %d from P%d\n",
           rank, sent, next, received, prev);
    fflush(stdout);

    // MPI_Finalize: shut down MPI
    MPI_Finalize();
    return EXIT_SUCCESS;

}
