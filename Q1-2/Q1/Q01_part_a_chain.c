// Q1A: point-to-point chain 42 -> 84 -> 94 (run with -np 4)
#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

#define REQUIRED_PROCS 4

#define TAG_0_TO_1 100
#define TAG_1_TO_2 200
#define TAG_2_TO_3 300

static void check_mpi(int rc, const char* call, int rank){

    if(rc != MPI_SUCCESS){
        char msg[MPI_MAX_ERROR_STRING];
        int len = -1;
        // MPI_Error_string: convert error code to text
        MPI_Error_string(rc,msg,&len);
        fprintf(stderr, "[rank %d] %s failed: %s\n", rank, call, msg);
        // MPI_Abort: stop all processes
        MPI_Abort(MPI_COMM_WORLD, rc);
    }
}

int main(int argc, char *argv[]){

    int rank = -1, size = 0, rc;
    int value;
    MPI_Status status;

    // MPI_Init: start MPI
    rc = MPI_Init(&argc, &argv);
    if(rc != MPI_SUCCESS){
        fprintf(stderr, "MPI_Init failed\n");
        return EXIT_FAILURE;
    }

    // MPI_Comm_set_errhandler: return error codes instead of aborting
    MPI_Comm_set_errhandler(MPI_COMM_WORLD, MPI_ERRORS_RETURN);

    // MPI_Comm_rank: get this process's rank
    rc = MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    check_mpi(rc,"MPI_Comm_rank",rank);

    // MPI_Comm_size: get number of processes
    rc = MPI_Comm_size(MPI_COMM_WORLD, &size);
    check_mpi(rc, "MPI_Comm_size", rank);

    if (size != REQUIRED_PROCS){
        if (rank == 0){
            fprintf(stderr, "Error: this program requires exactly %d processes (got %d), RUN: mpirun -np 4 ./Q01_part_a_chain\n", REQUIRED_PROCS, size);
        }
        // MPI_Finalize: shut down MPI
        MPI_Finalize();
        return EXIT_FAILURE;
    }

    if (rank == 0){
        value = 42;
        // MPI_Send: blocking send
        rc = MPI_Send(&value, 1, MPI_INT, 1, TAG_0_TO_1, MPI_COMM_WORLD);
        check_mpi(rc, "MPI_Send (0->1)", rank);
        printf("Process 0: initialized x = %d and send to process 1\n", value);
        fflush(stdout);

    } else if ( rank == 1 ){
        // MPI_Recv: blocking receive
        rc = MPI_Recv(&value, 1, MPI_INT, 0, TAG_0_TO_1, MPI_COMM_WORLD, &status);
        check_mpi(rc, "MPI_Recv (0->1)", rank);
        int received = value;
        value = received *2;

        // MPI_Send: blocking send
        rc = MPI_Send(&value, 1, MPI_INT, 2, TAG_1_TO_2,MPI_COMM_WORLD);
        check_mpi(rc, "MPI_Send (1->2)",rank);

        printf("Process 1: Recieved %d from process %d and sent %d to process 2\n", received, status.MPI_SOURCE, value);
        fflush(stdout);
    } else if ( rank == 2 ){
        // MPI_Recv: blocking receive
        rc = MPI_Recv(&value, 1, MPI_INT, 1, TAG_1_TO_2, MPI_COMM_WORLD,&status);
        check_mpi(rc, "MPI_Recv (1->2)", rank);

        int received = value;
        value = received + 10;

        // MPI_Send: blocking send
        rc = MPI_Send(&value, 1, MPI_INT, 3, TAG_2_TO_3,MPI_COMM_WORLD);
        check_mpi(rc, "MPI_Send (2->3)", rank);

        printf("Process 2: recevied %d from process %d and sent %d to process 3\n", received, status.MPI_SOURCE,value);
        fflush(stdout);

    } else {
        // MPI_Recv: blocking receive
        rc = MPI_Recv(&value, 1, MPI_INT, 2, TAG_2_TO_3,MPI_COMM_WORLD,&status);
        check_mpi(rc, "MPI_Recv (2->3)", rank);

        printf("Process 3: recevied %d from process %d and Final value is %d\n", value,status.MPI_SOURCE,value);
        fflush(stdout);
    }

    // MPI_Finalize: shut down MPI
    MPI_Finalize();
    return EXIT_SUCCESS;
}
