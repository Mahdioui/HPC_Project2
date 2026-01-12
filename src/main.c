#include "grid.h"
#include "mpi_utils.h"
#include "simulation.h"
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


// Config storage
typedef struct {
  int width;
  int height;
  int steps;
  SimConfig sim;
} AppConfig;

void load_config(const char *filename, AppConfig *cfg) {
  FILE *f = fopen(filename, "r");
  if (!f) {
    fprintf(stderr, "Error opening config file %s\n", filename);
    MPI_Abort(MPI_COMM_WORLD, 1);
  }

  char line[256];
  while (fgets(line, sizeof(line), f)) {
    if (line[0] == '#' || strlen(line) < 3)
      continue;

    char key[50];
    double val;
    if (sscanf(line, "%[^=]=%lf", key, &val) == 2) {
      if (strcmp(key, "WIDTH") == 0)
        cfg->width = (int)val;
      else if (strcmp(key, "HEIGHT") == 0)
        cfg->height = (int)val;
      else if (strcmp(key, "STEPS") == 0)
        cfg->steps = (int)val;
      else if (strcmp(key, "TRANSMISSION_RATE") == 0)
        cfg->sim.transmission_rate = val;
      else if (strcmp(key, "RECOVERY_RATE") == 0)
        cfg->sim.recovery_rate = val;
      else if (strcmp(key, "MORTALITY_RATE") == 0)
        cfg->sim.mortality_rate = val;
      else if (strcmp(key, "INCUBATION_RATE") == 0)
        cfg->sim.incubation_rate = val;
    }
  }
  fclose(f);
}

int main(int argc, char **argv) {
  int rank, size;

  MPI_Init(&argc, &argv);
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  // Default Config
  AppConfig cfg;
  cfg.width = 200;
  cfg.height = 200;
  cfg.steps = 200;
  cfg.sim.transmission_rate = 0.5; // High contagion
  cfg.sim.recovery_rate = 0.1;
  cfg.sim.mortality_rate = 0.01;
  cfg.sim.incubation_rate = 0.2; // 5 days avg

  if (argc > 1) {
    load_config(argv[1], &cfg);
  }

  if (rank == 0) {
    printf("Running Epidemic Simulation\n");
    printf("Grid: %dx%d, Steps: %d\n", cfg.width, cfg.height, cfg.steps);
    printf("Rates(beta=%.2f, gamma=%.2f, mu=%.2f, sigma=%.2f)\n",
           cfg.sim.transmission_rate, cfg.sim.recovery_rate,
           cfg.sim.mortality_rate, cfg.sim.incubation_rate);
  }

  // Domain setup
  int local_height, start_row;
  setup_mpi(&rank, &size, cfg.height, &local_height, &start_row);

  // Double Buffering
  Grid *current = create_grid(cfg.width, cfg.height, local_height, start_row);
  Grid *next = create_grid(cfg.width, cfg.height, local_height, start_row);

  // Initialize (Patient Zero)
  // We only want a few initial infections
  init_grid(current, 50);

  MPI_Barrier(MPI_COMM_WORLD);
  double start_time = MPI_Wtime();

  // Save Initial State
  save_grid_parallel(current, 0, rank, size, cfg.width, cfg.height);

  for (int step = 1; step <= cfg.steps; step++) {
    exchange_halos(current, rank, size);

    update_grid(current, next, cfg.sim);

    save_grid_parallel(next, step, rank, size, cfg.width, cfg.height);

    // Swap
    Grid *temp = current;
    current = next;
    next = temp;
  }

  double end_time = MPI_Wtime();
  if (rank == 0) {
    printf("Simulation finished in %f seconds.\n", end_time - start_time);
  }

  free_grid(current);
  free_grid(next);

  MPI_Finalize();
  return 0;
}
