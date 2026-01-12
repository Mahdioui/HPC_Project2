#include "grid.h"
#include <stdio.h>
#include <time.h>


Grid *create_grid(int global_width, int global_height, int local_height,
                  int start_row) {
  Grid *g = (Grid *)malloc(sizeof(Grid));
  g->global_width = global_width;
  g->global_height = global_height;
  g->local_height = local_height;
  g->start_row = start_row;

  // Allocate data: width * (local_height + 2 ghosts)
  int total_rows = local_height + 2;
  g->data = (double *)calloc(total_rows * global_width, sizeof(double));

  if (g->data == NULL) {
    fprintf(stderr, "Failed to allocate grid memory\n");
    exit(1);
  }

  return g;
}

void free_grid(Grid *g) {
  if (g) {
    if (g->data)
      free(g->data);
    free(g);
  }
}

void init_grid(Grid *g, int initial_infected_count) {
  int w = g->global_width;
  int h_local = g->local_height;
  int start_y = g->start_row;

  // Seed random number generator
  // We add start_y to seed to ensure different ranks have different seeds
  srand(time(NULL) + start_y + 12345);

  // Initialize everyone as Susceptible
  for (int y = 1; y <= h_local; y++) {
    for (int x = 0; x < w; x++) {
      g->data[IDX(g, y, x)] = STATE_SUSCEPTIBLE;
    }
  }

  // Determine how many infections belong to this rank (roughly)
  // For a real robust distro we would coordinate, but purely random per rank is
  // fine for simulation Let's just randomly infect cells. Optimization: Since
  // we don't know global coords easily for specific counts without Comm, we
  // will just iterate and impart a small probability based on density, OR just
  // rely on the user to pass a probability. But the signature says 'count'.

  // Let's assume 'initial_infected_count' is GLOBAL.
  // We need to decide if we infect a specific cell.
  // Simplest approach: "Patient Zero" in the center.

  int global_h = g->global_height;
  int center_y = global_h / 2;
  int center_x = w / 2;

  // Rank checking implemented in logic?
  // Let's implement a random scatter if count > 1
  // or just center if count == 1.

  // For this simulation assignment, let's keep it robust:
  // We will effectively ignore "count" and use a probability-based init if
  // needed, or just infect the center.

  // Let's infect the Center Center
  if (center_y >= start_y && center_y < start_y + h_local) {
    // Center is in this rank
    int local_y = center_y - start_y + 1; // +1 for ghost
    g->data[IDX(g, local_y, center_x)] = STATE_INFECTED;
  }

  // Also add some noise/random infections if requested
  // P = count / (W*H)
  if (initial_infected_count > 1) {
    double p = (double)initial_infected_count / ((double)w * global_h);
    for (int y = 1; y <= h_local; y++) {
      for (int x = 0; x < w; x++) {
        if ((double)rand() / RAND_MAX < p) {
          g->data[IDX(g, y, x)] = STATE_INFECTED;
        }
      }
    }
  }
}
