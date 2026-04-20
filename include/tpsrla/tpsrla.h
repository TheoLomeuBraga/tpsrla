#ifndef TPSRLA_H
#define TPSRLA_H

#define TPSRLA_THREAD_COUNT 4

#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif

// Color
#define TPSRLA_BYTE_TO_FLOAT(num) (float)(((float)num) / 255.0)
#define TPSRLA_FLOAT_TO_BYTE(num) (unsigned char)(num * 255.0)
struct tpsrla_Color {
  unsigned char r;
  unsigned char g;
  unsigned char b;
  unsigned char a;
};
typedef struct tpsrla_Color tpsrla_Color;
tpsrla_Color lerp_color(const tpsrla_Color *color_a,
                        const tpsrla_Color *color_b, float value);

// Texure
struct tpsrla_Texture {
  int width;
  int height;
  unsigned char *data;
};
typedef struct tpsrla_Texture tpsrla_Texture;
tpsrla_Texture *tpsrla_new_texture(int width, int height, unsigned char *data);
void tpsrla_delete_texture(tpsrla_Texture *texture);

tpsrla_Color tpsrla_texture_get_color(const tpsrla_Texture *texture, int x, int y);
void tpsrla_texture_set_color(tpsrla_Texture *texture, int x, int y,
                              const tpsrla_Color *color);

enum tpsrla_SampleMode { CLOSEST, LINEAR };
typedef enum tpsrla_SampleMode tpsrla_SampleMode;
tpsrla_Color tpsrla_texture_sample(const tpsrla_Texture *texture,
                                   tpsrla_SampleMode mode, const float *uv);

// Depth buffer
struct tpsrla_DepthBuffer {
  int width;
  int height;
  unsigned char *data;
};
typedef struct tpsrla_DepthBuffer tpsrla_DepthBuffer;
tpsrla_DepthBuffer *tpsrla_new_depth_buffer(int width, int height, unsigned char *data);
void tpsrla_delete_depth_buffer(tpsrla_DepthBuffer *depth_buffer);
unsigned char tpsrla_depth_buffer_get_depth(tpsrla_DepthBuffer *depth_buffer, int x,int y);
void tpsrla_depth_buffer_set_depth(tpsrla_DepthBuffer *depth_buffer, int x,int y, unsigned char depth);

// Context
struct tpsrla_Context;
typedef struct tpsrla_Context tpsrla_Context;
tpsrla_Context *tpsrla_new_context(int width, int height);
void tpsrla_delete_context(tpsrla_Context *ctx);

// Render Clean
void tpsrla_set_clear_color(tpsrla_Context *ctx, tpsrla_Color color);
void tpsrla_clear_color(tpsrla_Context *ctx);
void tpsrla_set_clear_depth(tpsrla_Context *ctx, unsigned char depth);
void tpsrla_clear_depth(tpsrla_Context *ctx);

// Render Options

enum tpsrla_DepthMode {
  NONE,
  LESS,
  GREATER,
};
typedef enum tpsrla_DepthMode tpsrla_DepthMode;
void tpsrla_set_depth_mode(tpsrla_Context *ctx, tpsrla_DepthMode mode);

enum tpsrla_CullMode {
  FRONT,
  BACK,
  ALL,
};
typedef enum tpsrla_CullMode tpsrla_CullMode;
void tpsrla_set_cull_mode(tpsrla_Context *ctx, tpsrla_CullMode mode);



void tpsrla_set_depth_write(tpsrla_Context *ctx, bool on);
void tpsrla_set_color_write(tpsrla_Context *ctx, bool on);

// Result
tpsrla_Texture *tpsrla_get_color_buffer(tpsrla_Context *ctx);
tpsrla_DepthBuffer *tpsrla_get_depth_buffer(tpsrla_Context *ctx);

// Draw 2D Shapes
void tpsrla_draw_pixel(tpsrla_Context *ctx, const int *position,
                       const tpsrla_Color *color);
void tpsrla_draw_line(tpsrla_Context *ctx, const int *position_a,
                      const int *position_b, const tpsrla_Color *color);
void tpsrla_draw_box(tpsrla_Context *ctx, const int *position_a,
                     const int *position_b, const tpsrla_Color *color);
void tpsrla_draw_texture(tpsrla_Context *ctx, const int *position, const int *rect,
                         const tpsrla_Texture *texture);
void tpsrla_draw_texture_with_color(tpsrla_Context *ctx, const int *position, const int *rect,
                                    const tpsrla_Texture *texture,
                                    const tpsrla_Color *color);



// Matrix
void tpsrla_set_view_matrix(tpsrla_Context *ctx, const float *matrix);
void tpsrla_set_projection_matrix(tpsrla_Context *ctx, const float *matrix);
void tpsrla_set_transform_matrix(tpsrla_Context *ctx, const float *matrix);

// Vertex
struct tpsrla_Vertex {
  float position[3];
  float normal[3];
  float uv_1[2];
  float uv_2[2];
  float color[3];
};
typedef struct tpsrla_Vertex tpsrla_Vertex;

// Mesh
struct tpsrla_Mesh {
  int *index;
  int index_count;

  tpsrla_Vertex *vertex;
  int vertex_count;
};
typedef struct tpsrla_Mesh tpsrla_Mesh;
tpsrla_Mesh *tpsrla_new_mesh(int *index, int index_count, tpsrla_Vertex *vertex, int vertex_count);
void tpsrla_delete_mesh(tpsrla_Mesh *mesh);

// Draw Mesh
struct tpsrla_Material {
  tpsrla_Vertex (*vertex_shader)(tpsrla_Context *ctx,
                                 const tpsrla_Vertex *vertex,
                                 const void *material_data);
  tpsrla_Color (*fragment_shader)(tpsrla_Context *ctx,
                                  const tpsrla_Vertex *pixel,
                                  const void *material_data);
  void *material_data;
};
typedef struct tpsrla_Material tpsrla_Material;
void tpsrla_set_material(tpsrla_Context *ctx, tpsrla_Material *material);

void tpsrla_draw_polygon(tpsrla_Context *ctx, const tpsrla_Vertex *vert_1,
                         const tpsrla_Vertex *vert_2,
                         const tpsrla_Vertex *vert_3);

void tpsrla_draw_mesh(tpsrla_Context *ctx, const tpsrla_Mesh *mesh);


#ifdef TPSRLA_THREAD_COUNT
#endif

#ifdef __cplusplus
}
#endif

#endif
