#include "simulation.h"

#include <math.h>

bool createSimulation(Simulation* sim) {
    if (b2World_IsValid(sim->world)) return false;
    b2WorldDef world = b2DefaultWorldDef();
    world.gravity = (b2Vec2){ 0.0f, -10.0f };
    sim->world = b2CreateWorld(&world);
    if (!b2World_IsValid(sim->world)) return false;
    sim->pending_ticks = 0.0;

    /* A static rectangle centred at y = -0.5 puts its top at y = 0. */
    b2BodyDef floor_def = b2DefaultBodyDef();
    floor_def.position = (b2Vec2){ 0.0f, -0.5f };
    sim->floor_body = b2CreateBody(sim->world, &floor_def);
    b2Polygon floor_shape = b2MakeBox(20.0f, 0.5f);
    b2ShapeDef surface = b2DefaultShapeDef();
    surface.material.friction = 0.5f;
    b2CreatePolygonShape(sim->floor_body, &surface, &floor_shape);

    /* Lock rotation so sliding and bouncing can be studied separately. */
    b2BodyDef body = b2DefaultBodyDef();
    body.type = b2_dynamicBody;
    body.position = (b2Vec2){ -4.0f, 4.56f };
    body.linearVelocity = (b2Vec2){ 5.0f, 0.0f };
    body.fixedRotation = true;
    sim->box = b2CreateBody(sim->world, &body);
    b2Polygon square = b2MakeBox(0.5f, 0.5f);
    b2ShapeDef shape = b2DefaultShapeDef();
    shape.material.friction = 0.15f;
    shape.material.restitution = 0.55f;
    b2CreatePolygonShape(sim->box, &shape, &square);
    return true;
}

int updateSimulation(Simulation* sim, double seconds) {
    if (!b2World_IsValid(sim->world) || !isfinite(seconds) || seconds <= 0.0) return 0;

    /* Bound catch-up work, retaining the fraction of a tick still owed. */
    const double limit = (double)MAX_STEPS_PER_FRAME / TICKS_PER_SECOND;
    double ticks = seconds >= limit ? MAX_STEPS_PER_FRAME : seconds * TICKS_PER_SECOND;
    sim->pending_ticks += ticks;

    int steps = 0;
    /* Fractional frame intervals (e.g. 144 Hz) can round just below one. */
    while (steps < MAX_STEPS_PER_FRAME && sim->pending_ticks >= 1.0 - 1e-12) {
        b2World_Step(sim->world, 1.0f / TICKS_PER_SECOND, 4);
        sim->pending_ticks -= 1.0;
        ++steps;
    }
    if (sim->pending_ticks < 0.0) sim->pending_ticks = 0.0;
    return steps;
}

void destroySimulation(Simulation* sim) {
    /* The world owns its bodies and their shapes. */
    if (b2World_IsValid(sim->world)) b2DestroyWorld(sim->world);
    *sim = (Simulation){ 0 };
}
