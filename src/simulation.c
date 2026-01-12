#include "simulation.h"
#include <math.h>
#include <omp.h>
#include <stdlib.h>
#include <time.h>

// Thread-safe random helper (0.0 to 1.0)
double rand_double(unsigned int *seed) {
  *seed = (*seed * 1103515245 + 12345) & 0x7fffffff;
  return (double)(*seed) / (double)0x7fffffff;
}

void update_grid(Grid *current, Grid *next, SimConfig config) {
  int w = current->global_width;
  int h_local = current->local_height;

#pragma omp parallel
  {
    // Thread-private seed
    unsigned int seed = (unsigned int)(omp_get_thread_num() + time(NULL) + 123);

#pragma omp for collapse(2)
    for (int y = 1; y <= h_local; y++) {
      for (int x = 0; x < w; x++) {
        double state = current->data[IDX(current, y, x)];
        double next_state = state;

        // Rules
        if (state == STATE_SUSCEPTIBLE) {
          // Check neighbors for Infected
          int infected_neighbors = 0;

          // 8-neighbor stencil
          for (int dy = -1; dy <= 1; dy++) {
            for (int dx = -1; dx <= 1; dx++) {
              if (dy == 0 && dx == 0)
                continue;

              int nx = x + dx;
              // Check boundary X (Y is handled by ghosts for +/- 1)
              if (nx >= 0 && nx < w) {
                int ny = y + dy;
                if (current->data[IDX(current, ny, nx)] == STATE_INFECTED) {
                  infected_neighbors++;
                }
              }
            }
          }

          if (infected_neighbors > 0) {
            // Probability of infection = 1 - (1-beta)^k
            // Simplified: P = beta * neighbors (clamped)
            // Or independent events logic:
            double p_stay_healthy =
                pow(1.0 - config.transmission_rate, infected_neighbors);
            double p_infection = 1.0 - p_stay_healthy;

            if (rand_double(&seed) < p_infection) {
              next_state = STATE_EXPOSED;
            }
          }
        } else if (state == STATE_EXPOSED) {
          // E -> I
          if (rand_double(&seed) < config.incubation_rate) {
            next_state = STATE_INFECTED;
          }
        } else if (state == STATE_INFECTED) {
          // I -> R or I -> D
          double r = rand_double(&seed);

          if (r < config.mortality_rate) {
            next_state = STATE_DEAD;
          } else if (r < config.mortality_rate + config.recovery_rate) {
            next_state = STATE_RECOVERED;
          }
          // else stay Infected
        }
        // R and D are final states

        next->data[IDX(next, y, x)] = next_state;
      }
    }
  }
}
