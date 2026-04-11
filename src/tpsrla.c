#include "tpsrla/tpsrla.h"

#include "cglm/cglm.h"
#include "cglm/mat4.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <stdio.h>

#define TPSRLA_THREAD_COUNT 4
#ifdef TPSRLA_THREAD_COUNT
#include "thpool.h"
#endif

#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define CLAMP(x, lower, upper) (MIN((upper), MAX((x), (lower))))

unsigned char uc_lerp(unsigned char a, unsigned char b, float f) {
  return (unsigned char)((float)a * (1.0 - f) + ((float)b * f));
}

tpsrla_Color lerp_color(const tpsrla_Color *color_a,
                        const tpsrla_Color *color_b, float value) {
  tpsrla_Color ret = {
      uc_lerp(color_a->r, color_b->r, value),
      uc_lerp(color_a->g, color_b->g, value),
      uc_lerp(color_a->b, color_b->b, value),
      uc_lerp(color_a->a, color_b->a, value),
  };
  return ret;
}

tpsrla_Color multply_color(const tpsrla_Color *color_a,
                           const tpsrla_Color *color_b) {
  tpsrla_Color ret = {
      TPSRLA_FLOAT_TO_BYTE(TPSRLA_BYTE_TO_FLOAT(color_a->r) *
                           TPSRLA_BYTE_TO_FLOAT(color_b->r)),
      TPSRLA_FLOAT_TO_BYTE(TPSRLA_BYTE_TO_FLOAT(color_a->g) *
                           TPSRLA_BYTE_TO_FLOAT(color_b->g)),
      TPSRLA_FLOAT_TO_BYTE(TPSRLA_BYTE_TO_FLOAT(color_a->b) *
                           TPSRLA_BYTE_TO_FLOAT(color_b->b)),
      TPSRLA_FLOAT_TO_BYTE(TPSRLA_BYTE_TO_FLOAT(color_a->a) *
                           TPSRLA_BYTE_TO_FLOAT(color_b->a)),
  };
  // printf("%u %u %u %u \n",ret.r,ret.g,ret.b,ret.a);
  return ret;
}

tpsrla_Texture *tpsrla_new_texture(int width, int height, unsigned char *data) {
  tpsrla_Texture *ret = malloc(sizeof(tpsrla_Texture));
  ret->width = width;
  ret->height = height;
  ret->data = malloc(width * height * 4);
  if (data != NULL) {
    memcpy(ret->data, data, width * height * 4);
  }
  return ret;
}
void tpsrla_delete_texture(tpsrla_Texture *texture) {
  free(texture->data);
  free(texture);
}

#define pixel_out_of_bounds(texture, x, y)                                     \
  x<0 || y<0 || x> texture->width - 1 || y> texture->height - 1

tpsrla_Color tpsrla_texture_get_color(const tpsrla_Texture *texture, int x,
                                      int y) {

  tpsrla_Color ret = {0, 0, 0, 255};
  int _x = CLAMP(x, 0, texture->width - 1);
  int _y = CLAMP(y, 0, texture->height - 1);

  int offset = ((_y * texture->width + _x) * sizeof(tpsrla_Color));
  memcpy(&ret, texture->data + offset, sizeof(tpsrla_Color));

  return ret;
}

void tpsrla_texture_set_color(tpsrla_Texture *texture, int x, int y,
                              const tpsrla_Color *color) {

  if (pixel_out_of_bounds(texture, x, y)) {
    return;
  }

  int offset = ((y * texture->width + x) * 4);

  if (color->a == 255) {
    memcpy(texture->data + offset, color, sizeof(tpsrla_Color));
  } else if (color->a > 0) {
    tpsrla_Color last_color = tpsrla_texture_get_color(texture, x, y);
    tpsrla_Color ret =
        lerp_color(&last_color, color, TPSRLA_BYTE_TO_FLOAT(color->a));
    ret.a = color->a + last_color.a;
    memcpy(texture->data + offset, &ret, sizeof(tpsrla_Color));
  }
}

tpsrla_Color tpsrla_texture_sample(const tpsrla_Texture *texture,
                                   tpsrla_SampleMode mode, const float *uv) {
  tpsrla_Color ret = {0, 0, 0, 255};

  float fixed_uv[2] = {uv[0], 1.0 - uv[1]};
  fixed_uv[0] = fmod(fixed_uv[0], 1.0);
  if (fixed_uv[0] < 0) {
    fixed_uv[0] = 1.0 + fixed_uv[0];
  }

  fixed_uv[1] = fmod(fixed_uv[1], 1.0);
  if (fixed_uv[1] < 0) {
    fixed_uv[1] = 1.0 + fixed_uv[1];
  }

  float coord[2] = {fixed_uv[0] * texture->width,
                    fixed_uv[1] * texture->height};
  float coord_i[2] = {floor(coord[0]), floor(coord[1])};
  float coord_f[2] = {coord[0] - (int)coord[0], coord[1] - (int)coord[1]};

  switch (mode) {
  case CLOSEST:
    ret = tpsrla_texture_get_color(texture, (int)coord[0], (int)coord[1]);
    break;
  case LINEAR:
    tpsrla_Color a1 =
        tpsrla_texture_get_color(texture, (int)coord[0], (int)coord[1]);
    tpsrla_Color a2 =
        tpsrla_texture_get_color(texture, (int)coord[0] + 1, (int)coord[1]);
    tpsrla_Color b1 =
        tpsrla_texture_get_color(texture, (int)coord[0], (int)coord[1] + 1);
    tpsrla_Color b2 =
        tpsrla_texture_get_color(texture, (int)coord[0] + 1, (int)coord[1] + 1);

    tpsrla_Color c1 = lerp_color(&a1, &a2, coord_f[0]);
    tpsrla_Color c2 = lerp_color(&b1, &b2, coord_f[0]);

    ret = lerp_color(&c1, &c2, coord_f[1]);

    break;
  }
  return ret;
}

tpsrla_DepthBuffer *tpsrla_new_depth_buffer(int width, int height,
                                            unsigned char *data) {
  tpsrla_DepthBuffer *ret = malloc(sizeof(tpsrla_DepthBuffer));
  ret->width = width;
  ret->height = height;
  ret->data = malloc(sizeof(unsigned char) * width * height);
  if (data != NULL) {
    memcpy(ret->data, data, sizeof(unsigned char) * width * height);
  }
  return ret;
}

void tpsrla_delete_depth_buffer(tpsrla_DepthBuffer *depth_buffer) {
  free(depth_buffer->data);
  free(depth_buffer);
}

unsigned char tpsrla_depth_buffer_get_depth(tpsrla_DepthBuffer *depth_buffer,
                                            int x, int y) {

  unsigned char ret = 0;
  int _x = CLAMP(x, 0, depth_buffer->width - 1);
  int _y = CLAMP(y, 0, depth_buffer->height - 1);

  int offset = (_y * depth_buffer->width + _x);

  return depth_buffer->data[offset];
}
void tpsrla_depth_buffer_set_depth(tpsrla_DepthBuffer *depth_buffer, int x,
                                   int y, unsigned char depth) {
  if (pixel_out_of_bounds(depth_buffer, x, y)) {
    return;
  }

  int offset = (y * depth_buffer->width + x);

  depth_buffer->data[offset] = depth;
}

struct tpsrla_Context {
  tpsrla_Texture *color_buffer;
  tpsrla_DepthBuffer *depth_buffer;

  tpsrla_Color clear_color;
  unsigned char clear_depth;

  tpsrla_DepthMode depth_mode;
  tpsrla_CullMode cull_mode;

  float view[4][4];
  float projection[4][4];
  float transform[4][4];

  tpsrla_Material *material;

  bool color_write;
  bool depth_write;
  #ifdef  TPSRLA_THREAD_COUNT
  threadpool tp;
  #endif
};

tpsrla_Context *tpsrla_new_context(int width, int height) {
  tpsrla_Context *ret = malloc(sizeof(tpsrla_Context));
  ret->color_buffer = tpsrla_new_texture(width, height, NULL);
  ret->depth_buffer = tpsrla_new_depth_buffer(width, height, NULL);
  ret->color_write = true;
  ret->color_write = true;
  ret->clear_depth = 0;
  ret->material = NULL;
  #ifdef  TPSRLA_THREAD_COUNT
  ret->tp = thpool_init(TPSRLA_THREAD_COUNT);
  #endif
  return ret;
}
void tpsrla_delete_context(tpsrla_Context *ctx) {
  tpsrla_delete_texture(ctx->color_buffer);
  tpsrla_delete_depth_buffer(ctx->depth_buffer);
  #ifdef  TPSRLA_THREAD_COUNT
  thpool_destroy(ctx->tp);
  #endif
  free(ctx);
}

void tpsrla_set_clear_color(tpsrla_Context *ctx, tpsrla_Color color) {
  ctx->clear_color = color;
}
void tpsrla_clear_color(tpsrla_Context *ctx) {

  for (int x = 0; x < ctx->color_buffer->width * ctx->color_buffer->height;
       x++) {
    memcpy(ctx->color_buffer->data + (x * 4), &ctx->clear_color,
           sizeof(tpsrla_Color));
  }
}
void tpsrla_set_clear_depth(tpsrla_Context *ctx, const unsigned char depth) {
  ctx->clear_depth = depth;
}
void tpsrla_clear_depth(tpsrla_Context *ctx) {
  for (int x = 0; x < ctx->depth_buffer->width * ctx->depth_buffer->height;
       x++) {
    ctx->depth_buffer->data[x] = ctx->clear_depth;
  }
}

void tpsrla_set_depth_mode(tpsrla_Context *ctx, tpsrla_DepthMode mode) {
  ctx->depth_mode = mode;
}
void tpsrla_set_cull_mode(tpsrla_Context *ctx, tpsrla_CullMode mode) {
  ctx->cull_mode = mode;
}

void tpsrla_set_depth_write(tpsrla_Context *ctx, bool on) {
  ctx->depth_write = on;
}
void tpsrla_set_color_write(tpsrla_Context *ctx, bool on) {
  ctx->color_write = on;
}

tpsrla_Texture *tpsrla_get_color_buffer(tpsrla_Context *ctx) {
  return ctx->color_buffer;
}
tpsrla_DepthBuffer *tpsrla_get_depth_buffer(tpsrla_Context *ctx) {
  return ctx->depth_buffer;
}

void tpsrla_draw_pixel(tpsrla_Context *ctx, const int *position,
                       const tpsrla_Color *color) {
  if (!ctx->color_write) {
    return;
  }
  tpsrla_texture_set_color(ctx->color_buffer, position[0], position[1], color);
}

void iswap(int *a, int *b) {
  int storage = *a;
  *a = *b;
  *b = storage;
}
void tpsrla_draw_line(tpsrla_Context *ctx, const int *position_a,
                      const int *position_b, const tpsrla_Color *color) {
  if (!ctx->color_write) {
    return;
  }
  int ax = position_a[0];
  int ay = position_a[1];
  int bx = position_b[0];
  int by = position_b[1];

  bool steep = abs(ax - bx) < abs(ay - by);
  if (steep) { // if the line is steep, we transpose the image
    iswap(&ax, &ay);
    iswap(&bx, &by);
  }
  if (ax > bx) { // make it left−to−right
    iswap(&ax, &bx);
    iswap(&ay, &by);
  }
  int y = ay;
  int ierror = 0;
  for (int x = ax; x <= bx; x++) {
    if (steep) {
      tpsrla_texture_set_color(ctx->color_buffer, y, x, color);
    } else {
      tpsrla_texture_set_color(ctx->color_buffer, x, y, color);
    }

    ierror += 2 * abs(by - ay);
    if (ierror > bx - ax) {
      y += by > ay ? 1 : -1;
      ierror -= 2 * (bx - ax);
    }
  }
}

void tpsrla_draw_box(tpsrla_Context *ctx, const int *position_a,
                     const int *position_b, const tpsrla_Color *color) {
  if (!ctx->color_write) {
    return;
  }
  int ax = position_a[0];
  int ay = position_a[1];
  int bx = position_b[0];
  int by = position_b[1];

  for (int x = ax; x < bx; x++) {
    for (int y = ay; y < by; y++) {
      tpsrla_texture_set_color(ctx->color_buffer, x, y, color);
    }
  }
}

void tpsrla_draw_texture(tpsrla_Context *ctx, const int *position,
                         const int *rect, const tpsrla_Texture *texture) {
  if (!ctx->color_write) {
    return;
  }
  if (rect == NULL) {
    for (int x = 0; x < texture->width; x++) {
      for (int y = 0; y < texture->height; y++) {
        tpsrla_Color color = tpsrla_texture_get_color(texture, x, y);
        tpsrla_texture_set_color(ctx->color_buffer, x + position[0],
                                 y + position[1], &color);
      }
    }
  } else {
    for (int x = 0; x < rect[2] - rect[0]; x++) {
      for (int y = 0; y < rect[3] - rect[1]; y++) {
        tpsrla_Color color =
            tpsrla_texture_get_color(texture, x + rect[0], y + rect[1]);
        tpsrla_texture_set_color(ctx->color_buffer, x + position[0],
                                 y + position[1], &color);
      }
    }
  }
}

void tpsrla_draw_texture_with_color(tpsrla_Context *ctx, const int *position,
                                    const int *rect,
                                    const tpsrla_Texture *texture,
                                    const tpsrla_Color *color) {
  if (!ctx->color_write) {
    return;
  }

  if (rect == NULL) {
    for (int x = 0; x < texture->width; x++) {
      for (int y = 0; y < texture->height; y++) {
        tpsrla_Color pixel_color = tpsrla_texture_get_color(texture, x, y);
        pixel_color = multply_color(&pixel_color, color);
        tpsrla_texture_set_color(ctx->color_buffer, x + position[0],
                                 y + position[1], &pixel_color);
      }
    }
  } else {
    for (int x = 0; x < rect[2] - rect[0]; x++) {
      for (int y = 0; y < rect[3] - rect[1]; y++) {
        tpsrla_Color pixel_color =
            tpsrla_texture_get_color(texture, x + rect[0], y + rect[1]);
        pixel_color = multply_color(&pixel_color, color);
        tpsrla_texture_set_color(ctx->color_buffer, x + position[0],
                                 y + position[1], &pixel_color);
      }
    }
  }
}

void tpsrla_set_view_matrix(tpsrla_Context *ctx, const float *matrix) {
  memcpy(ctx->view, matrix, sizeof(float[4][4]));
}

void tpsrla_set_projection_matrix(tpsrla_Context *ctx, const float *matrix) {
  memcpy(ctx->projection, matrix, sizeof(float[4][4]));
}
void tpsrla_set_transform_matrix(tpsrla_Context *ctx, const float *matrix) {
  memcpy(ctx->transform, matrix, sizeof(float[4][4]));
}

tpsrla_Mesh *tpsrla_new_mesh(int *index, int index_count, tpsrla_Vertex *vertex,
                             int vertex_count) {
  tpsrla_Mesh *ret = malloc(sizeof(tpsrla_Mesh));

  ret->index = malloc(sizeof(int) * index_count);
  if (index != NULL) {
    memcpy(ret->index, index, sizeof(int) * index_count);
  }

  ret->index_count = index_count;

  ret->vertex = malloc(sizeof(tpsrla_Vertex) * vertex_count);
  if (vertex != NULL) {
    memcpy(ret->vertex, vertex, sizeof(tpsrla_Vertex) * vertex_count);
  }

  ret->vertex_count = vertex_count;

  return ret;
}
void tpsrla_delete_mesh(tpsrla_Mesh *mesh) {
  free(mesh->index);
  free(mesh->vertex);
  free(mesh);
}

void tpsrla_set_material(tpsrla_Context *ctx, tpsrla_Material *material) {
  ctx->material = material;
}

float signed_triangle_area(int ax, int ay, int bx, int by, int cx, int cy) {
  return .5 * ((by - ay) * (bx + ax) + (cy - by) * (cx + bx) +
               (ay - cy) * (ax + cx));
}

bool pass_on_deep_test(tpsrla_Context *ctx, unsigned char last,
                       unsigned char current) {
  if (ctx->depth_mode == LESS) {
    return last < current;
  } else if (ctx->depth_mode == GREATER) {
    return last > current;
  }
  return true;
}

tpsrla_Vertex vertex_multply(const tpsrla_Vertex *vert, float mul) {
  tpsrla_Vertex ret;

  ret.position[0] = vert->position[0] * mul;
  ret.position[1] = vert->position[1] * mul;
  ret.position[2] = vert->position[2] * mul;

  ret.normal[0] = vert->normal[0] * mul;
  ret.normal[1] = vert->normal[1] * mul;
  ret.normal[2] = vert->normal[2] * mul;

  ret.uv_1[0] = vert->uv_1[0] * mul;
  ret.uv_1[1] = vert->uv_1[1] * mul;

  ret.uv_2[0] = vert->uv_2[0] * mul;
  ret.uv_2[1] = vert->uv_2[1] * mul;

  ret.color[0] = vert->color[0] * mul;
  ret.color[1] = vert->color[1] * mul;
  ret.color[2] = vert->color[2] * mul;

  return ret;
}

tpsrla_Vertex vertex_add(const tpsrla_Vertex *a, const tpsrla_Vertex *b) {
  tpsrla_Vertex ret;

  ret.position[0] = a->position[0] + b->position[0];
  ret.position[1] = a->position[1] + b->position[1];
  ret.position[2] = a->position[2] + b->position[2];

  ret.normal[0] = a->normal[0] + b->normal[0];
  ret.normal[1] = a->normal[1] + b->normal[1];
  ret.normal[2] = a->normal[2] + b->normal[2];

  ret.uv_1[0] = a->uv_1[0] + b->uv_1[0];
  ret.uv_1[1] = a->uv_1[1] + b->uv_1[1];

  ret.uv_2[0] = a->uv_2[0] + b->uv_2[0];
  ret.uv_2[1] = a->uv_2[1] + b->uv_2[1];

  ret.color[0] = a->color[0] + b->color[0];
  ret.color[1] = a->color[1] + b->color[1];
  ret.color[2] = a->color[2] + b->color[2];

  return ret;
}

void triangle(tpsrla_Context *ctx, int ax, int ay, int az, int bx, int by,
              int bz, int cx, int cy, int cz,
              const tpsrla_Vertex *vert_1,const tpsrla_Vertex *vert_2,const tpsrla_Vertex *vert_3) {
  int bbminx = MIN(MIN(ax, bx), cx);
  int bbminy = MIN(MIN(ay, by), cy);
  int bbmaxx = MAX(MAX(ax, bx), cx);
  int bbmaxy = MAX(MAX(ay, by), cy);
  float total_area = signed_triangle_area(ax, ay, bx, by, cx, cy);

  if (ctx->cull_mode == FRONT && !(total_area < 1)) {
    return;
  } else if (ctx->cull_mode == BACK && (total_area < 1)) {
    return;
  }

  if (total_area == 0) {
    return;
  }

  for (int x = bbminx; x <= bbmaxx; x++) {
    for (int y = bbminy; y <= bbmaxy; y++) {
      float alpha = signed_triangle_area(x, y, bx, by, cx, cy) / total_area;
      float beta = signed_triangle_area(x, y, cx, cy, ax, ay) / total_area;
      float gamma = signed_triangle_area(x, y, ax, ay, bx, by) / total_area;

      if (alpha < 0 || beta < 0 || gamma < 0) {
        continue;
      }

      unsigned char last_z =
          tpsrla_depth_buffer_get_depth(ctx->depth_buffer, x, y);
      unsigned char z = (alpha * az + beta * bz + gamma * cz);
      if (!pass_on_deep_test(ctx, last_z, z)) {
        continue;
      }

      if (ctx->depth_buffer) {
        tpsrla_depth_buffer_set_depth(ctx->depth_buffer, x, y, z);
      }

      if (ctx->color_write) {

        if (ctx->material == NULL || ctx->material->fragment_shader == NULL) {

          tpsrla_Color debug_color = {TPSRLA_FLOAT_TO_BYTE(alpha),
                                      TPSRLA_FLOAT_TO_BYTE(beta),
                                      TPSRLA_FLOAT_TO_BYTE(gamma), 255};
          tpsrla_texture_set_color(ctx->color_buffer, x, y, &debug_color);
        } else {



            tpsrla_Vertex a = vertex_multply(vert_1, alpha);
            tpsrla_Vertex b = vertex_multply(vert_2, beta);
            tpsrla_Vertex c = vertex_multply(vert_3, gamma);

            //printf("%f %f %f\n",alpha,beta,gamma);

            tpsrla_Vertex pixel_vertex = vertex_add(&a, &b);
            pixel_vertex = vertex_add(&pixel_vertex, &c);

            tpsrla_Color color = ctx->material->fragment_shader(
                ctx, &pixel_vertex, ctx->material->material_data);
            tpsrla_texture_set_color(ctx->color_buffer, x, y, &color);
        }
      }
    }
  }
}

#define SET_VEC_W(v3, w) {v3[0], v3[1], v3[2], w}

void tpsrla_draw_polygon(tpsrla_Context *ctx, const tpsrla_Vertex *vert_1,
                         const tpsrla_Vertex *vert_2,
                         const tpsrla_Vertex *vert_3) {

  tpsrla_Color color = {255, 255, 0, 255};
  mat4 mvp;
  mat4 temp;

  glm_mat4_mul((vec4 *)ctx->projection, (vec4 *)ctx->view, temp);
  glm_mat4_mul(temp, (vec4 *)ctx->transform, mvp);

  float positions[3][4];

  if (ctx->material == NULL || ctx->material->vertex_shader == NULL) {
    glm_mat4_mulv(mvp, (vec4)SET_VEC_W(vert_1->position, 1.0), positions[0]);
    glm_mat4_mulv(mvp, (vec4)SET_VEC_W(vert_2->position, 1.0), positions[1]);
    glm_mat4_mulv(mvp, (vec4)SET_VEC_W(vert_3->position, 1.0), positions[2]);

  } else {

    tpsrla_Vertex new_v[3] = {
        ctx->material->vertex_shader(ctx, vert_1, ctx->material->material_data),
        ctx->material->vertex_shader(ctx, vert_2, ctx->material->material_data),
        ctx->material->vertex_shader(ctx, vert_3, ctx->material->material_data),
    };
    glm_mat4_mulv(mvp, (vec4)SET_VEC_W(new_v[0].position, 1.0), positions[0]);
    glm_mat4_mulv(mvp, (vec4)SET_VEC_W(new_v[1].position, 1.0), positions[1]);
    glm_mat4_mulv(mvp, (vec4)SET_VEC_W(new_v[2].position, 1.0), positions[2]);
  }

  int pixel_poses[3][3];

  for (int i = 0; i < 3; i++) {

    float w = positions[i][3];

    //todo fix
    float pos[3] = {-positions[i][0], -positions[i][1], w};

    pixel_poses[i][0] = (int)((pos[0] + 1.0) * ctx->color_buffer->width / 2);
    pixel_poses[i][1] = (int)((pos[1] + 1.0) * ctx->color_buffer->height / 2);
    pixel_poses[i][2] = (int)MAX(((pos[2] + 1.0) * 255.0 / 2), 0.0);
  }

  triangle(ctx, pixel_poses[0][0], pixel_poses[0][1], pixel_poses[0][2],
           pixel_poses[1][0], pixel_poses[1][1], pixel_poses[1][2],
           pixel_poses[2][0], pixel_poses[2][1], pixel_poses[2][2],
           vert_1,
           vert_2,
           vert_3);
}

void tpsrla_draw_mesh(tpsrla_Context *ctx, const tpsrla_Mesh *mesh) {
  for (int i = 0; i < mesh->index_count / 3; i++) {
    int idx[3] = {
        mesh->index[3 * i + 0],
        mesh->index[3 * i + 1],
        mesh->index[3 * i + 2],
    };
    tpsrla_draw_polygon(ctx, &mesh->vertex[idx[0]], &mesh->vertex[idx[1]],
                        &mesh->vertex[idx[2]]);
  }
}
