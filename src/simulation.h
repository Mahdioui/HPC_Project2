#ifndef SIMULATION_H
#define SIMULATION_H

#include "grid.h"

// Configuration parameters
typedef struct {
  double transmission_rate; // Beta
  double recovery_rate;     // Gamma
  double mortality_rate;    // Mu
  double incubation_rate;   // Sigma (1/incubation_period)
} SimConfig;

// Core update function
// Updates 'next' grid based on 'current' grid state using SEIRD rules
void update_grid(Grid *current, Grid *next, SimConfig config);

#endif
