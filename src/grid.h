#ifndef GRID_H
#define GRID_H

#include <stdlib.h>

// SEIRD States
#define STATE_SUSCEPTIBLE 0.0
#define STATE_EXPOSED 1.0
#define STATE_INFECTED 2.0
#define STATE_RECOVERED 3.0
#define STATE_DEAD 4.0

typedef struct {
  int global_width;
  int global_height;
  int local_height; // Height of the subdomain for this MPI rank
  int start_row;    // Global starting row index for this rank
  double
      *data; // 1D array representing 2D grid (local_height + 2 ghosts) * width
} Grid;

// Allocate memory for the grid (including ghost rows)
Grid *create_grid(int global_width, int global_height, int local_height,
                  int start_row);

// Free grid memory
void free_grid(Grid *g);

// Initialize population
// initial_infected_count: number of initial random infections
void init_grid(Grid *g, int initial_infected_count);

// Accessor macros for 2D indexing on the 1D array
// y is row index (0 to local_height + 1), x is col index
#define IDX(g, y, x) ((y) * (g)->global_width + (x))

#endif
