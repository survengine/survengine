#include "simulation.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* Keep the checks active in Release builds too. */
#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "Line %d failed: %s\n", __LINE__, #condition); \
        exit(EXIT_FAILURE); \
    } \
} while (0)

static void checkClock(void) {
    Simulation sim = { 0 };
    CHECK(createSimulation(&sim));
    CHECK(!createSimulation(&sim));
    CHECK(updateSimulation(&sim, -1.0) == 0);
    CHECK(updateSimulation(&sim, 0.0) == 0);
    CHECK(updateSimulation(&sim, NAN) == 0);
    CHECK(updateSimulation(&sim, INFINITY) == 0);
    CHECK(updateSimulation(&sim, 1.0 / 120) == 0);
    CHECK(updateSimulation(&sim, 5.0) == MAX_STEPS_PER_FRAME);
    CHECK(updateSimulation(&sim, 1.0 / 120) == 1);
    CHECK(updateSimulation(&sim, 1.0 / 120) == 0);
    b2WorldId old_world = sim.world;
    b2BodyId old_box = sim.box;
    destroySimulation(&sim);
    CHECK(!b2World_IsValid(old_world));
    CHECK(updateSimulation(&sim, 1.0 / 60) == 0);
    CHECK(!b2Body_IsValid(old_box));
    CHECK(createSimulation(&sim));
    CHECK(updateSimulation(&sim, 1.0 / 120) == 0);
    destroySimulation(&sim);
}

static b2Vec2 positionAfterTwoSeconds(int hz) {
    Simulation sim = { 0 };
    CHECK(createSimulation(&sim));
    int steps = 0;
    for (int i = 0; i < 2 * hz; ++i) {
        /* hz == 48 alternates short and long frames with the same total. */
        double dt = hz == 48 ? (i % 2 ? 1.5 : 0.5) / hz : 1.0 / hz;
        steps += updateSimulation(&sim, dt);
    }
    CHECK(steps == 120);
    b2Vec2 result = b2Body_GetPosition(sim.box);
    destroySimulation(&sim);
    return result;
}

static void checkMotion(void) {
    Simulation sim = { 0 };
    CHECK(createSimulation(&sim));
    for (int i = 1; i <= 600; ++i) {
        updateSimulation(&sim, 1.0 / 60);
        b2Vec2 p = b2Body_GetPosition(sim.box);
        b2Vec2 v = b2Body_GetLinearVelocity(sim.box);
        CHECK(isfinite(p.x) && isfinite(p.y) && isfinite(v.x) && isfinite(v.y));
        CHECK(p.y > 0.40f);
        if (i == 30) {
            CHECK(fabsf(v.y + 5.0f) < 0.01f);
            CHECK(fabsf(p.x + 1.5f) < 0.01f);
        }
        if (i == 60) CHECK(v.y > 0.0f);
        if (i >= 240) {
            CHECK(fabsf(p.y - 0.5f) < 0.01f);
            CHECK(fabsf(v.x) < 0.01f && fabsf(v.y) < 0.01f);
        }
    }
    CHECK(b2Body_GetPosition(sim.floor_body).y == -0.5f);
    destroySimulation(&sim);
}

static b2Vec2 sampleMaterial(float friction, float restitution) {
    Simulation sim = { 0 };
    CHECK(createSimulation(&sim));
    b2ShapeId shape;
    CHECK(b2Body_GetShapes(sim.box, &shape, 1) == 1);
    b2Shape_SetFriction(shape, friction);
    b2Shape_SetRestitution(shape, restitution);
    for (int i = 0; i < 84; ++i) updateSimulation(&sim, 1.0 / 60);
    b2Vec2 p = b2Body_GetPosition(sim.box);
    destroySimulation(&sim);
    return p;
}

int main(void) {
    checkClock();
    checkMotion();
    b2Vec2 reference = positionAfterTwoSeconds(60);
    const int rates[] = { 30, 48, 144 };
    for (int i = 0; i < 3; ++i) {
        b2Vec2 p = positionAfterTwoSeconds(rates[i]);
        CHECK(fabsf(reference.x - p.x) < 0.001f);
        CHECK(fabsf(reference.y - p.y) < 0.001f);
    }
    b2Vec2 baseline = sampleMaterial(0.0f, 0.0f);
    CHECK(sampleMaterial(0.0f, 0.6f).y > baseline.y + 0.5f);
    CHECK(sampleMaterial(0.8f, 0.0f).x < baseline.x - 0.5f);
    return EXIT_SUCCESS;
}
