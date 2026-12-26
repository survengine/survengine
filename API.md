# Surv Engine API

## Life cycle

Game engine works in several states:

1. Window System initialization.

   Starts before `preinit`. Without it there are no reason to start.
   
2. `preinit` itself
   
   Here you can setup your engine, and your own external dependencies, like `ECS` system, or preload resources. Window not spawned yet.

3. Window spawn.

   It spawns right after preinit. If it fails - game not starts.
   Render system attaches here to it.
  
6. Game loop

  1. Load scene if it loaded
  2. Process input
  3. Update physics
  4. Render step

7. `postterminate`
8. Window destruction
9. Render termination
10. Window system termination
11. Exit with status

## `surv/render`

### `surv/render/render.h`

Holds actual binding data, and attribute data for current shader. Also draws vertices.

`int survRSetVertexBindings ( SurvVertexBinding* bindings, usize count );`
`int survRSetVertexAttributes ( SurvVertexAttribute* attrs, usize count );`
`int survRDrawVertices ( Window* window, SurvVertexBuffer* vb, u32 vertex_count );`

### `surv/render/buffer.h`

Creates, destroys, writes and reads buffers.

```c
int survRBufferCreate(SurvVertexBuffer** out, usize capacity, enum SurvBufferUsage);
int survRBufferDestroy(SurvVertexBuffer** pbuffer);
int survRBufferWrite(SurvVertexBuffer* buffer, const void* data, usize offset, usize size);
int survRBufferRead(SurvVertexBuffer* buffer, void* data, usize offset, usize size);
```

#### Supported buffer usages

```c
// Everything can be combined
enum SurvBufferUsage {
   // Allows to use buffers in different orders
	SURV_BUFFER_USAGE_VERTEX	= 1 << 0,
	SURV_BUFFER_USAGE_UNIFORM	= 1 << 1,
	SURV_BUFFER_USAGE_STORAGE	= 1 << 2, // Implemented proprerly. Not tested.
	SURV_BUFFER_USAGE_INDEX		= 1 << 3, // Not tested
	SURV_BUFFER_USAGE_INDIRECT	= 1 << 4, // Not implemented properly
   // Describes, how you can interact with buffer from shader
	SURV_BUFFER_USAGE_WRITE		= 1 << 5,
	SURV_BUFFER_USAGE_READ		= 1 << 6,
   // Describes, what buffer does with input. If Set, SRC sent to DST. Not used properly here
	SURV_BUFFER_USAGE_TRANSFER_SRC	= 1 << 7,
	SURV_BUFFER_USAGE_TRANSFER_DST	= 1 << 8,
	SURV_BUFFER_USAGE_TRANSFER	= (SURV_BUFFER_USAGE_TRANSFER_SRC | SURV_BUFFER_USAGE_TRANSFER_DST),
};
```

What about sorta crazy example?

```c
// Something like this is possible to pass once:
struct Model {
   struct Vertex {
      vec3s position;
      vec2s uv;
   } vertices[4]; // USAGE_VERTEX
   u32 indexes[6]; // USAGE_INDEX
   struct Uniform {
      mat4s model;
      mat4s view;
      mat4s projection;
   } uniforms; // USAGE_UNIFORM
};
```

For start it'll be okay.

```c
struct State {
   SurvVertexBuffer* buffer;
   SurvMaterial* material;
} st = {NULL, NULL};
struct Model model = {
   .vertices = (struct Vertex[]) {
      {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f} },
      {{1.0f, 0.0f, 0.0f}, {1.0f, 0.0f} },
      {{0.0f, 1.0f, 0.0f}, {0.0f, 1.0f} },
      {{1.0f, 1.0f, 0.0f}, {1.0f, 1.0f} },
   },
   .indexes = (u32[]) {
      0, 1, 2, 2, 1, 3,
   },
   .uniforms = (struct Uniform) {
      .model = { 0.0f, }
      .view = { 0.0f, }
      .projection = { 0.0f, }
   }
};

static void init ( Payload* pl ) {
   // Create somehow material, see this next section later
   // Also fill matrices
   survRBufferCreate(
      &st.buffer,
      sizeof(struct Model),
      SURV_BUFFER_USAGE_VERTEX | SURV_BUFFER_USAGE_UNIFORM | SURV_BUFFER_USAGE_INDEX |
      SURV_BUFFER_USAGE_READ
   );
   survRBufferWrite(st.buffer, &model, 0, sizeof(struct Model));
   SurvVertexAttribute attrs[2] = {
      {0, 0, SURV_VERTEX_VEC3, offsetof(struct Model, vertices) + offsetof(struct Vertex, position},
      {1, 0, SURV_VERTEX_VEC2, offsetof(struct Model, vertices) + offsetof(struct Vertex, uv},
   };
	SurvVertexBinding bind = {
		.binding = 0,
		.stride = sizeof(Vertex), // also known as step
		.rate = SURV_INPUT_RATE_VERTEX
	};
	survRSetVertexAttributes(attrs, 3);
	survRSetVertexBindings(&bind, 1);
}

static void render ( Payload* pl ) {
   // Just mark our
   survRMaterialSetUniform(
      state.material, 0,
      state.buffer,
      offsetof(struct Model, uniforms),
      sizeof(struct Uniform)
   );
   survRDrawVertices ( pl->rootwin, state.buffer, 3 ); // Currently no indexes setup
}
```

### `surv/render/material.h`

### `surv/render/texture.h`

### `surv/render/vma.h`

### `surv/render/window.h`

## Credits
