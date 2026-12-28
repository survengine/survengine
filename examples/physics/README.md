# A falling box in Surv

Start with one question. What changes when a box hits the floor?
Run this example and watch the vertical velocity change sign. Then change
one material property and compare the motion.

The example uses [Box2D 3.1.1](https://github.com/erincatto/box2d/tree/v3.1.1)
([MIT](https://github.com/erincatto/box2d/blob/v3.1.1/LICENSE)) for collision
detection and response. The CSV driver runs without a window, Vulkan or a GPU.
The example adds no default dependencies. The window target uses Surv’s rendering API.

## Run from the repository root

You need Git, CMake 3.22 or newer, a C17 compiler for Box2D and a C++
compiler for its CMake configuration. The example itself uses C11.
These commands use a local install under the build directory (POSIX shell).

```sh
git clone --depth 1 --branch v3.1.1 https://github.com/erincatto/box2d.git build/box2d-src
cmake -S build/box2d-src -B build/box2d -DBOX2D_SAMPLES=OFF -DBOX2D_UNIT_TESTS=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build/box2d --config Release
cmake --install build/box2d --config Release --prefix "$PWD/build/local"
cmake -S examples/physics -B build/physics -DCMAKE_PREFIX_PATH="$PWD/build/local" -DCMAKE_BUILD_TYPE=Release
cmake --build build/physics --config Release
ctest --test-dir build/physics -C Release --output-on-failure
./build/physics/physics
```

With a multi-config generator the executable may be under Release/.
Already have Box2D 3.1.1? Start at the second configure command and
point CMAKE_PREFIX_PATH at its installation. In an existing full Surv
build, pass the same -DCMAKE_PREFIX_PATH="$PWD/build/local" to the root
configure step, enable SURV_BUILD_EXAMPLES and PHYSICS_EXAMPLE, then build
the physics target. Only the standalone route skips graphics dependencies.

## Read the output

[main.c](main.c) prints four seconds of simulated motion as CSV, including
the initial state. Each row gives time, position (metres), and velocity
(metres per second). Positive Y points up. Redirect stdout to a file to
plot the trajectory.

| Time | What to look for |
| --- | --- |
| 0 s | The centre starts at (-4, 4.56), moving right at 5 m/s. |
| 0.5 s | Gravity has changed vertical speed to about -5 m/s. |
| Around 0.9 s | Vertical velocity turns positive and horizontal speed drops. |
| 4 s | The box rests near y = 0.5. Its bottom is at y = 0. |

In [simulation.c](simulation.c), b2MakeBox takes **half** extents.
The static floor is one metre thick. The moving square is one metre wide.
Setting fixedRotation keeps the example focused on sliding and bouncing.

Try changing shape.material.restitution to 0 and compare the first bounce.
Restore it, then set shape.material.friction to 0 and compare the final X.
The tests check the original settings, so restore them before running CTest.

## Connect the same simulation to a Scene

Use a zero-initialized Simulation as the scene payload, or put it inside
your game state. The following callbacks use the framework types from
surv/core.h and the example-local simulation.h.

```c
static Simulation simulation;

static void onInit(Payload* pl) {
    if (!createSimulation(pl->ptr)) {
        survSetExitCode(FAIL);
        survStopPlay();
    }
}

static void onUpdate(Payload* pl) {
    updateSimulation(pl->ptr, pl->delta);
}

static void onTerminate(Payload* pl) {
    destroySimulation(pl->ptr);
}

static const Scene scene = {
    .payload = &simulation,
    .init = onInit,
    .update = onUpdate,
    .terminate = onTerminate,
};
```

Load the scene with survLoadScene(&scene) in preinit. Add a render callback
to display it. Read b2Body_GetPosition(sim->box) from the simulation,
convert metres to your view coordinates and keep drawing separate from
stepping. This snippet covers the simulation only. The CSV executable above
is a headless driver and has its own main, so exclude main.c, scene.c and tests.c
when copying simulation.c into a framework application.

**Why accumulate time?** At 30 frames/s each update advances the world twice.
At 144 frames/s some frames advance it zero times. Each tick lasts 1/60 s.
Box2D divides it into four smaller solver steps. To limit work after a stall,
the example accepts up to 0.1 s per frame, matching Surv's frame cap.
It retains the previous fractional tick. Skip updates while paused.

**Using freeecs?** Store the body ID with the entity. Apply inputs first,
advance the whole world once per update, then query entities and copy their
body positions to render components. Stepping inside a per-entity callback
would make time run faster as you add entities. Clear bindings before
destroying the world. Its body IDs are invalid after destruction.

## Watch the same simulation in Surv

With the scene framework and the renderer's survRWindowWaitForDraws
helper available, the full build also provides [physics_window](scene.c).
It uses the built-in shaders and draws both rectangles in one frame.
Close and reopen the window to repeat the drop. For a single-configuration
generator, after installing Box2D above, run:

```sh
cmake -S . -B build/window -DCMAKE_PREFIX_PATH="$PWD/build/local" -DSURV_BUILD_EXAMPLES=ON -DPHYSICS_EXAMPLE=ON -DBUILD_TESTING=ON
cmake --build build/window --target physics_window physics physics_tests
ctest --test-dir build/window/examples/physics --output-on-failure
./build/window/examples/physics/physics_window
```
