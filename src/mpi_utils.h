#ifndef MPI_UTILS_H
#define MPI_UTILS_H

#include "grid.h"
#include <mpi.h>


// Initialize MPI and determine domain decomposition
void setup_mpi(int *rank, int *size, int global_height, int *local_height,
               int *start_row);

// Exchange halo rows (ghost cells) with neighbors
void exchange_halos(Grid *g, int rank, int size);

// Parallel I/O: Write grid state to binary file
void save_grid_parallel(Grid *g, int step, int rank, int size, int global_width,
                        int global_height);

#endif
