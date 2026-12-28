#include <stddef.h>

#include "cglm/struct.h"

#include "surv/core.h"
#include "surv/common.h"

#include "surv/file.h"
#include "surv/render/render.h"
#include "surv/render/buffer.h"
#include "surv/render/window.h"
#include "surv/render/material.h"
#include "surv/render/texture.h"
#include "tritest_shaders.h"

typedef struct {
	SurvVertexBuffer* triangleubo;
	SurvVertexBuffer* trianglevbo;
	SurvMaterial* trianglemat;
	SurvTexture* triangletex;
	u32 vertexcount;
	
	float angle;
	float time_acc;
	vec3s pos;
	vec3s campos;
} TriangleSceneData;

struct TriangleUBO {
	_Alignas(16) mat4s model;
	_Alignas(16) mat4s view;
	_Alignas(16) mat4s projection;
};

typedef struct {
    vec3s pos;
    vec3s color;
    vec2s uv;
} Vertex;

static TriangleSceneData state = {
	.trianglevbo = NULL,
	.vertexcount = 3,
};

static void setupParams (TriangleSceneData* data) {
	data->angle = 0.0f;
	data->time_acc = 0.0f;
	data->pos = (vec3s){{ 0.0f, 0.0f, 0.0f }};
	data->campos = (vec3s){{ 0.0f, 0.0f, 3.0f }};

}

static File TRIANGLE_VERTEX;
static File TRIANGLE_FRAGMENT;

static void stopWithError(void) {
    SDL_Log("Triangle example failed to initialize or draw");
    survSetExitCode(FAIL);
    survStopPlay();
}

static void onInit ( Payload* payload ) {
	TriangleSceneData* data = payload->ptr;
	TRIANGLE_VERTEX = (File) {	triangle_vertex,	triangle_vertex_size };
	TRIANGLE_FRAGMENT = (File) { 	triangle_fragment,	triangle_fragment_size };

	setupParams(data);
	
	char* path = NULL;
	const char* base = SDL_GetBasePath();
	if (!base || SDL_asprintf(&path, "%stestpic.png", base) < 0) {
		stopWithError();
		return;
	}
	int result = survRSpawnTexture(payload->rootwin, path, &data->triangletex);
	SDL_free(path);
	if (result != OK) {
		stopWithError();
		return;
	}
	
	SurvVertexAttribute attrs[] = {
		{0, 0, SURV_VERTEX_VEC3, offsetof(Vertex, pos)},
		{1, 0, SURV_VERTEX_VEC3, offsetof(Vertex, color)},
		{2, 0, SURV_VERTEX_VEC2, offsetof(Vertex, uv)},
	};
	SurvVertexBinding bind = {
		.binding = 0,
		.stride = sizeof(Vertex),
		.rate = SURV_INPUT_RATE_VERTEX
	};
	if (survRSetVertexAttributes(attrs, 3) != OK || survRSetVertexBindings(&bind, 1) != OK) {
		stopWithError();
		return;
	}
	data->trianglemat = survRCreateMaterial();
	if (!data->trianglemat || survRSetupMaterialBinding ( payload->rootwin, data->trianglemat, 2,
		(SurvMaterialBinding) { 0, SURV_DESCRIPTOR_UNIFORM_BUFFER, SURV_SHADER_STAGE_VERTEX_BIT },
		(SurvMaterialBinding) { 1, SURV_DESCRIPTOR_SAMPLER, SURV_SHADER_STAGE_FRAGMENT_BIT }
	) != OK || survRSetupMaterialShader ( payload->rootwin, data->trianglemat, 2,
		(Shader) { SURV_SHADER_STAGE_VERTEX_BIT,	"main",	TRIANGLE_VERTEX		},
		(Shader) { SURV_SHADER_STAGE_FRAGMENT_BIT,	"main",	TRIANGLE_FRAGMENT	}
	) != OK) {
		stopWithError();
		return;
	}

	static const Vertex vertices[] = {
		{ {{ -0.5f, -0.5f, 0.0f }}, {{ 1.0f, 0.0f, 0.0f }}, {{0.0f, 0.0f}} },
		{ {{  0.5f, -0.5f, 0.0f }}, {{ 0.0f, 1.0f, 0.0f }}, {{1.0f, 0.0f}} },
		{ {{  0.0f,  0.5f, 0.0f }}, {{ 0.0f, 0.0f, 1.0f }}, {{0.5f, 1.0f}} },
	};

	data->vertexcount = sizeof(vertices) / sizeof(Vertex);

	if (survRBufferCreate(&data->triangleubo, sizeof(struct TriangleUBO),
	                      SURV_BUFFER_USAGE_UNIFORM | SURV_BUFFER_USAGE_WRITE) != OK ||
	    survRBufferCreate(&data->trianglevbo, sizeof(vertices),
	                      SURV_BUFFER_USAGE_VERTEX | SURV_BUFFER_USAGE_WRITE) != OK ||
	    survRBufferWrite(data->trianglevbo, vertices, 0, sizeof(vertices)) != OK ||
	    survRMaterialSetUniform(data->trianglemat, 0, data->triangleubo, 0, sizeof(struct TriangleUBO)) != OK ||
	    survRMaterialSetTexture(data->trianglemat, 1, data->triangletex) != OK) {
		stopWithError();
	}
}

static void onUpdate ( Payload* payload ) {
	TriangleSceneData* data = (TriangleSceneData*)payload->ptr;

	float dt = (float) payload->delta;
	data->time_acc += dt;
	data->angle += glm_rad ( 90.0f ) * dt;
	data->pos.x = sinf ( data->time_acc * 2.0f ) * 1.2f;
}

static void onRender ( Payload* payload ) {
	TriangleSceneData* data = (TriangleSceneData*)payload->ptr;

	mat4s model = glms_mat4_identity ( );
	model = glms_translate ( model, data->pos );
	model = glms_rotate_y ( model, data->angle );

	mat4s view = glms_lookat (
		data->campos,
		(vec3s){{ 0.0f, 0.0f, 0.0f }},
		(vec3s){{ 0.0f, 1.0f, 0.0f }}
	);
	mat4s proj = glms_perspective ( glm_rad ( 60.0f ), (float)DEFAULT_WIDTH / (float)DEFAULT_HEIGHT, 0.1f, 100.0f );
	struct TriangleUBO ubo = {
		.model = model,
		.view = view,
		.projection = proj
	};
	/* All frames share this uniform buffer. */
	if (survRWindowWaitForDraws(payload->rootwin) != OK ||
	    survRBufferWrite(data->triangleubo, &ubo, 0, sizeof(ubo)) != OK ||
	    survRSetCurrentMaterial(payload->rootwin, data->trianglemat) != OK ||
	    survRDrawVertices(payload->rootwin, data->trianglevbo, data->vertexcount) != OK) {
		stopWithError();
	}
}

static void onTerminate ( Payload* payload ) {
	TriangleSceneData* data = (TriangleSceneData*)payload->ptr;
	
	survRBufferDestroy(&data->trianglevbo);
	survRBufferDestroy(&data->triangleubo);
	survRDestroyMaterial(data->trianglemat);
	if (data->triangletex) survRDestroyTexture(&data->triangletex);
	data->trianglemat = NULL;
}

static const Scene game = {
	.payload = &state,
	.init = onInit,
	.update = onUpdate,
	.render = onRender,
	.terminate = onTerminate,
};


int preinit ( void ) {
	// survSetTitle ( "Triangle test - Surv Engine" );
	survLoadScene ( &game );
	return OK;
}

void postterminate ( void ) { /* PLACEHOLDER */ }