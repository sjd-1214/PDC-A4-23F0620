// Q2B: prime counter with MPI_Bcast + MPI_Gather (args: a b)
#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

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

static int is_prime(int n)
{
    if (n < 2) return 0;
    if (n < 4) return 1;
    if (n % 2 == 0 || n % 3 == 0) return 0;
    for (int d = 5; (long long)d * d <= n; d += 6)
        if (n % d == 0 || n % (d + 2) == 0)
            return 0;
    return 1;
}

int main(int argc, char *argv[])
{
    int rank = -1, size = 0, rc;
    int range[2] = {0, 0};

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

    if (rank == 0) {
        if (argc != 3) {
            fprintf(stderr, "Usage: mpirun -np <p> %s <a> <b>\n", argv[0]);
            // MPI_Abort: stop all processes
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        }
        range[0] = atoi(argv[1]);
        range[1] = atoi(argv[2]);
        if (range[0] > range[1]) {
            fprintf(stderr, "Error: a (%d) must be <= b (%d)\n", range[0], range[1]);
            // MPI_Abort: stop all processes
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        }
    }

    // MPI_Bcast: copy root's data to all processes
    rc = MPI_Bcast(range, 2, MPI_INT, 0, MPI_COMM_WORLD);
    check_mpi(rc, "MPI_Bcast", rank);

    int a = range[0], b = range[1];
    int total_numbers = b - a + 1;
    int chunk = (total_numbers + size - 1) / size;

    int lo = a + rank * chunk;
    int hi = a + (rank + 1) * chunk - 1;
    if (hi > b) hi = b;

    int local_count = 0;
    for (int n = lo; n <= hi; n++)
        local_count += is_prime(n);

    int *counts = NULL;
    if (rank == 0) {
        counts = malloc(size * sizeof(int));
        if (counts == NULL) {
            fprintf(stderr, "[Rank 0] malloc failed\n");
            // MPI_Abort: stop all processes
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        }
    }

    // MPI_Gather: collect one block from every process onto root
    rc = MPI_Gather(&local_count, 1, MPI_INT, counts, 1, MPI_INT, 0, MPI_COMM_WORLD);
    check_mpi(rc, "MPI_Gather", rank);

    if (rank == 0) {
        int total = 0;
        for (int r = 0; r < size; r++) {
            int r_lo = a + r * chunk;
            int r_hi = a + (r + 1) * chunk - 1;
            if (r_hi > b) r_hi = b;
            printf("Process %d: range [%d, %d] -> %d primes\n", r, r_lo, r_hi, counts[r]);
            total += counts[r];
        }
        printf("Total primes between %d and %d: %d\n", a, b, total);
        fflush(stdout);
        free(counts);
    }

    // MPI_Finalize: shut down MPI
    MPI_Finalize();
    return EXIT_SUCCESS;
}
