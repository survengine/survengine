#include <stdio.h>

#include "surv/core.h"
#include "surv/render/material.h"
#include "surv/render/render.h"
#include "ecsusage_shaders.h"

#include "freeecs/component.h"
#include "freeecs/entitystore.h"
#include "freeecs/system.h"

enum {
	WIDTH = 4,
	HEIGHT = 4,
	VERTICES_PER_PANEL = 6,
	VERTEX_COUNT = WIDTH * HEIGHT * VERTICES_PER_PANEL,
	STAGE_BUILD_GRID = 0
};

typedef struct {
	float x, y;
} Vertex;

struct Panel {
	float size;
};

struct Position {
	int x, y;
};

typedef struct {
	ref_t store;
	Vertex vertices[VERTEX_COUNT];
	u32 vertex_count;
	SurvVertexBuffer* buffer;
	SurvMaterial* material;
	bool ready;
} State;

static State state;

static void panelCreate ( void* mem, const void* payload ) {
	*(struct Panel*)mem = *(const struct Panel*)payload;
}

static void positionCreate ( void* mem, const void* payload ) {
	*(struct Position*)mem = *(const struct Position*)payload;
}

static void buildPanel ( ref_t entity, void** components, void* payload ) {
	(void)entity;
	State* st = payload;
	const struct Panel* panel = components[0];
	const struct Position* pos = components[1];

	/* Center the grid in clip space and keep the cells square at the default aspect. */
	const float step_y = 2.0f / (HEIGHT + 1);
	const float step_x = step_y * DEFAULT_HEIGHT / DEFAULT_WIDTH;
	float x = (pos->x + 0.5f - WIDTH * 0.5f) * step_x;
	float y = (pos->y + 0.5f - HEIGHT * 0.5f) * step_y;
	float dx = panel->size * step_x * 0.5f;
	float dy = panel->size * step_y * 0.5f;

	Vertex* v = &st->vertices[st->vertex_count];
	v[0] = (Vertex) { x - dx, y - dy };
	v[1] = (Vertex) { x + dx, y - dy };
	v[2] = (Vertex) { x + dx, y + dy };
	v[3] = v[0];
	v[4] = v[2];
	v[5] = (Vertex) { x - dx, y + dy };
	st->vertex_count += VERTICES_PER_PANEL;
}

static int buildGrid ( State* st ) {
	component_t panel = componentRegister ( &(struct ComponentMeta) {
		.size = sizeof(struct Panel), .create = panelCreate
	} );
	component_t position = componentRegister ( &(struct ComponentMeta) {
		.size = sizeof(struct Position), .create = positionCreate
	} );
	if ( panel == NULL_COMPONENT || position == NULL_COMPONENT ) return FAIL;

	component_t components[] = { panel, position };
	st->store = storeInit ( (struct StoreConfiguration) {
		.component_count = 2,
		.components = components,
		.entity_capacity = WIDTH * HEIGHT
	} );
	if ( REF_IS_NULL(st->store) ) return FAIL;

	for ( int y = 0; y < HEIGHT; ++y ) {
		for ( int x = 0; x < WIDTH; ++x ) {
			ref_t entity = spawnEntity ( st->store );
			if ( REF_IS_NULL(entity) ) return FAIL;
			if ( entityAddComponent(entity, panel, &(struct Panel){ 0.9f }).component == NULL_COMPONENT ||
			     entityAddComponent(entity, position, &(struct Position){ x, y }).component == NULL_COMPONENT ) {
				return FAIL;
			}
		}
	}

	if ( systemRegister ( (struct System) {
		.stageidx = STAGE_BUILD_GRID,
		.count = 2,
		.req = components,
		.fn = buildPanel
	}, st ) != 0 ) return FAIL;

	/* The grid is static, so expand all entities into one triangle list once. */
	st->vertex_count = 0;
	systemsUpdate ( STAGE_BUILD_GRID, st->store.store );
	return st->vertex_count == VERTEX_COUNT ? OK : FAIL;
}

static int setupRenderer ( Window* window, State* st ) {
	SurvVertexAttribute attr = { 0, 0, SURV_VERTEX_VEC2, 0 };
	SurvVertexBinding binding = { 0, sizeof(Vertex), SURV_INPUT_RATE_VERTEX };
	Shader shaders[] = {
		{ SURV_SHADER_STAGE_VERTEX_BIT, "main", { plane_vertex, plane_vertex_size } },
		{ SURV_SHADER_STAGE_FRAGMENT_BIT, "main", { plane_fragment, plane_fragment_size } }
	};

	if ( survRSetVertexAttributes(&attr, 1) != OK ||
	     survRSetVertexBindings(&binding, 1) != OK ) return FAIL;

	st->material = survRCreateMaterial ( );
	if ( !st->material || survRSetupMaterialShaderv(window, st->material, 2, shaders) != OK ) {
		return FAIL;
	}

	if ( survRBufferCreate(&st->buffer, sizeof(st->vertices),
	                       SURV_BUFFER_USAGE_VERTEX | SURV_BUFFER_USAGE_WRITE) != OK ) return FAIL;
	return survRBufferWrite ( st->buffer, st->vertices, 0, sizeof(st->vertices) );
}

static void stopWithError ( const char* message ) {
	fprintf ( stderr, "ecsusage: %s\n", message );
	survSetExitCode ( FAIL );
	survStopPlay ( );
}

static void onInit ( Payload* pl ) {
	State* st = pl->ptr;
	if ( buildGrid(st) != OK ) {
		stopWithError ( "Failed to build the ECS grid" );
		return;
	}
	if ( setupRenderer(pl->rootwin, st) != OK ) {
		stopWithError ( "Failed to initialize the grid renderer" );
		return;
	}
	st->ready = true;
}

static void onRender ( Payload* pl ) {
	State* st = pl->ptr;
	if ( !st->ready ) return;

	if ( survRSetCurrentMaterial(pl->rootwin, st->material) != OK ||
	     survRDrawVertices(pl->rootwin, st->buffer, st->vertex_count) != OK ) {
		stopWithError ( "Failed to draw the grid" );
	}
}

static void onTerminate ( Payload* pl ) {
	State* st = pl->ptr;
	st->ready = false;
	if ( st->material ) {
		survRWindowResetCurrentMaterial ( pl->rootwin );
		survRDestroyMaterial ( st->material );
		st->material = NULL;
	}
	if ( st->buffer ) survRBufferDestroy ( &st->buffer );
	if ( !REF_IS_NULL(st->store) ) {
		storeDestroy ( st->store );
		st->store = NULL_REF;
	}
}

const Scene Game = {
	.payload = &state,
	.init = onInit,
	.render = onRender,
	.terminate = onTerminate
};
