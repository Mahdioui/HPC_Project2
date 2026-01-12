#include "mpi_utils.h"
#include <stdio.h>
#include <string.h>


void setup_mpi(int *rank, int *size, int global_height, int *local_height,
               int *start_row) {
  MPI_Comm_rank(MPI_COMM_WORLD, rank);
  MPI_Comm_size(MPI_COMM_WORLD, size);

  int base_height = global_height / *size;
  int remainder = global_height % *size;

  if (*rank < remainder) {
    *local_height = base_height + 1;
    *start_row = *rank * (*local_height);
  } else {
    *local_height = base_height;
    *start_row = *rank * base_height + remainder;
  }
}

void exchange_halos(Grid *g, int rank, int size) {
  int w = g->global_width;
  int h = g->local_height;

  int up_neighbor = (rank == 0) ? MPI_PROC_NULL : rank - 1;
  int down_neighbor = (rank == size - 1) ? MPI_PROC_NULL : rank + 1;

  MPI_Request reqs[4];
  MPI_Status stats[4];

  // Recv
  MPI_Irecv(&g->data[IDX(g, h + 1, 0)], w, MPI_DOUBLE, down_neighbor, 0,
            MPI_COMM_WORLD, &reqs[0]);
  MPI_Irecv(&g->data[IDX(g, 0, 0)], w, MPI_DOUBLE, up_neighbor, 1,
            MPI_COMM_WORLD, &reqs[1]);

  // Send
  MPI_Isend(&g->data[IDX(g, 1, 0)], w, MPI_DOUBLE, up_neighbor, 0,
            MPI_COMM_WORLD, &reqs[2]);
  MPI_Isend(&g->data[IDX(g, h, 0)], w, MPI_DOUBLE, down_neighbor, 1,
            MPI_COMM_WORLD, &reqs[3]);

  MPI_Waitall(4, reqs, stats);
}

void save_grid_parallel(Grid *g, int step, int rank, int size, int global_width,
                        int global_height) {
  (void)size;
  (void)global_height;

  char filename[256];
  sprintf(filename, "output_step_%03d.bin", step);

  MPI_File fh;
  if (MPI_File_open(MPI_COMM_WORLD, filename, MPI_MODE_CREATE | MPI_MODE_WRONLY,
                    MPI_INFO_NULL, &fh) != MPI_SUCCESS) {
    if (rank == 0)
      fprintf(stderr, "Error opening file %s\n", filename);
    return;
  }

  MPI_Offset offset = (MPI_Offset)g->start_row * global_width * sizeof(double);
  int count = g->local_height * global_width;

  MPI_Status status;
  MPI_File_write_at_all(fh, offset, &g->data[IDX(g, 1, 0)], count, MPI_DOUBLE,
                        &status);

  MPI_File_close(&fh);
}
