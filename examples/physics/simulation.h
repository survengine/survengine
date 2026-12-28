#ifndef PHYSICS_EXAMPLE_SIMULATION_H
#define PHYSICS_EXAMPLE_SIMULATION_H

#include <stdbool.h>
#include <box2d/box2d.h>

#define TICKS_PER_SECOND 60
#define MAX_STEPS_PER_FRAME 6

/* One owner per scene. Zero-initialize, never copy a live simulation. */
typedef struct {
    b2WorldId world;
    b2BodyId floor_body;
    b2BodyId box;
    double pending_ticks;
} Simulation;

/* Example-local functions. Positions are in metres, time in seconds. */
/* Create only on a zeroed or destroyed Simulation. Returns false if already live or no world is available. */
bool createSimulation(Simulation* sim);
void destroySimulation(Simulation* sim);
/* Consume one frame and return the number of fixed steps taken. */
int updateSimulation(Simulation* sim, double seconds);

#endif
