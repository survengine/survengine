#include "simulation.h"

#include <stdio.h>

int main(void) {
    Simulation sim = { 0 };
    if (!createSimulation(&sim)) return 1;

    /* Simulate a 30 Hz host. No sleeping or wall clock is needed. */
    puts("seconds,x_m,y_m,vx_m_s,vy_m_s");
    for (int frame = 0; frame <= 120; ++frame) {
        if (frame != 0) updateSimulation(&sim, 1.0 / 30.0);
        b2Vec2 p = b2Body_GetPosition(sim.box);
        b2Vec2 v = b2Body_GetLinearVelocity(sim.box);
        printf("%.4f,%.4f,%.4f,%.4f,%.4f\n", frame / 30.0, p.x, p.y, v.x, v.y);
    }

    destroySimulation(&sim);
    return 0;
}
