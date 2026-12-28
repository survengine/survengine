#include "simulation.h"
#include "surv/core.h"
#include "surv/render/material.h"
#include "surv/render/render.h"
#include "default_shaders.h"

typedef struct {
    float x, y, z;
} Vertex;

typedef struct {
    Simulation sim;
    SurvVertexBuffer* vertices;
    SurvMaterial* material;
} Demo;

static Demo demo;

static void stopWithError(void) {
    SDL_Log("Could not initialize or draw the physics example");
    survSetExitCode(FAIL);
    survStopPlay();
}

static void onInit(Payload* pl) {
    Demo* state = pl->ptr;
    if (!createSimulation(&state->sim)) {
        stopWithError();
        return;
    }

    SurvVertexAttribute attr = { 0, 0, SURV_VERTEX_VEC3, 0 };
    SurvVertexBinding binding = { 0, sizeof(Vertex), SURV_INPUT_RATE_VERTEX };
    Shader shaders[] = {
        { SURV_SHADER_STAGE_VERTEX_BIT, "main", { default_vertex, default_vertex_size } },
        { SURV_SHADER_STAGE_FRAGMENT_BIT, "main", { default_fragment, default_fragment_size } }
    };

    state->material = survRCreateMaterial();
    if (!state->material ||
        survRSetVertexAttributes(&attr, 1) != OK ||
        survRSetVertexBindings(&binding, 1) != OK ||
        survRSetupMaterialShaderv(pl->rootwin, state->material, 2, shaders) != OK ||
        survRBufferCreate(&state->vertices, 12 * sizeof(Vertex),
                          SURV_BUFFER_USAGE_VERTEX | SURV_BUFFER_USAGE_WRITE) != OK) {
        stopWithError();
    }
}

static void onUpdate(Payload* pl) {
    Demo* state = pl->ptr;
    updateSimulation(&state->sim, pl->delta);
}

/* Show seven vertical metres, with one metre below the floor. */
static void rectangle(Vertex* v, b2Vec2 centre, float half_width, float half_height) {
    const float sy = 2.0f / 7.0f;
    const float sx = sy * DEFAULT_HEIGHT / DEFAULT_WIDTH;
    float left = (centre.x - half_width) * sx;
    float right = (centre.x + half_width) * sx;
    float bottom = (centre.y - half_height + 1.0f) * sy - 1.0f;
    float top = (centre.y + half_height + 1.0f) * sy - 1.0f;
    v[0] = (Vertex){ left, bottom, 0 };
    v[1] = (Vertex){ right, bottom, 0 };
    v[2] = (Vertex){ right, top, 0 };
    v[3] = v[0];
    v[4] = v[2];
    v[5] = (Vertex){ left, top, 0 };
}

static void onRender(Payload* pl) {
    Demo* state = pl->ptr;
    Vertex vertices[12];
    rectangle(vertices, b2Body_GetPosition(state->sim.floor_body), 20.0f, 0.5f);
    rectangle(vertices + 6, b2Body_GetPosition(state->sim.box), 0.5f, 0.5f);

    /* One mapped buffer and one presentation for the whole scene. */
    if (survRWindowWaitForDraws(pl->rootwin) != OK ||
        survRBufferWrite(state->vertices, vertices, 0, sizeof(vertices)) != OK ||
        survRSetCurrentMaterial(pl->rootwin, state->material) != OK ||
        survRDrawVertices(pl->rootwin, state->vertices, 12) != OK) {
        stopWithError();
    }
}

static void onTerminate(Payload* pl) {
    Demo* state = pl->ptr;
    if (state->vertices) survRBufferDestroy(&state->vertices);
    survRDestroyMaterial(state->material);
    state->material = NULL;
    destroySimulation(&state->sim);
}

static const Scene scene = {
    .payload = &demo,
    .init = onInit,
    .update = onUpdate,
    .render = onRender,
    .terminate = onTerminate
};

int preinit(void) {
    survLoadScene(&scene);
    return OK;
}

void postterminate(void) {}
