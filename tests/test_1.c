#include <stdio.h>

#include "cglm/cam.h"
#include "cglm/cglm.h"
#include "cglm/types.h"
#include "cglm/vec3.h"

#define TPSRLA_MULT_THREAD_OPTIMIZATIONS
#include "tpsrla/tpsrla.h"

#include "loaders.h"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL_main.h>

#include <string.h>

#define TIME ((float)SDL_GetTicks() / 1000.0)

SDL_Window *window;
SDL_Texture *texture_output;

SDL_Color font_color = {255, 255, 255, 255};
SDL_Renderer *sdl_render;
TTF_TextEngine *text_engine;
TTF_Font *font;

//const int window_size[2] = {640, 480};
const int window_size[2] = {1080, 720};
const int pich = window_size[0] * 4;

tpsrla_Context *ctx;

tpsrla_Texture *test_texture;

tpsrla_Mesh *test_mesh;

char fps_text[20];
unsigned int old_tick;
int fps = 0;
int fps_acumulator = 0;
void draw_fps() {
  SDL_SetRenderDrawColor(sdl_render, 0, 0, 0, 255);

  unsigned int new_tick = SDL_GetTicks();
  if (new_tick - old_tick >= 1000) {
    fps = fps_acumulator;
    fps_acumulator = 0;
    old_tick = new_tick;
  } else {
    fps_acumulator++;
  }

  sprintf(fps_text, "FPS: %i", fps);
  TTF_Text *text = TTF_CreateText(text_engine, font, fps_text, 0);
  TTF_DrawRendererText(text, 0, 0);
  TTF_DestroyText(text);
}

tpsrla_Vertex vert(tpsrla_Context *ctx, const tpsrla_Vertex *vertex,
                   const void *material_data) {
  tpsrla_Vertex ret;
  memcpy(&ret, vertex, sizeof(tpsrla_Vertex));
  float offset = sin(TIME * 4) * 0.05;
  vec3 offset_vec = {vertex->normal[0] * offset, vertex->normal[1] * offset,
                     vertex->normal[2] * offset};
  glm_vec3_add(ret.position, offset_vec, ret.position);
  return ret;
}

float absf(float f){
    if(f<0.0){
        return -f;
    }
    return f;
}
tpsrla_Color frag(tpsrla_Context *ctx, const tpsrla_Vertex *pixel,
                  const void *material_data) {

                      unsigned char times[3] = {
                          (absf(sin(TIME)) * 255.0),
                          (absf(sin(TIME*2)) * 255.0),
                          (absf(sin(TIME*4)) * 255.0),
                      };




  tpsrla_Texture *tex = (tpsrla_Texture*)material_data;
  tpsrla_Color ret =  tpsrla_texture_sample(tex, LINEAR, pixel->uv_1);
  return ret;
}

tpsrla_Material material = {vert, frag, NULL};

SDL_AppResult SDL_AppInit(void **appstate, int argc, char **argv) {

  SDL_Init(SDL_INIT_VIDEO);

  window = SDL_CreateWindow("Test 1", window_size[0], window_size[1], 0);

  if (window == NULL) {
    SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create window: %s\n",
                 SDL_GetError());
    return SDL_APP_FAILURE;
  }

  TTF_Init();
  sdl_render = SDL_CreateRenderer(window, NULL);
  text_engine = TTF_CreateRendererTextEngine(sdl_render);
  font = TTF_OpenFont("assets/RasterForgeRegular.ttf", 4);
  TTF_SetFontSize(font, 32);

  texture_output = SDL_CreateTexture(sdl_render, SDL_PIXELFORMAT_RGBA32,
                                     SDL_TEXTUREACCESS_STREAMING,
                                     window_size[0], window_size[1]);

  ctx = tpsrla_new_context(window_size[0], window_size[1]);
  tpsrla_Color clear_color = {100, 100, 100, 255};
  tpsrla_set_clear_color(ctx, clear_color);

  test_texture = load_texture("assets/test_texture.png");
  test_mesh = load_mesh("assets/test_mesh.obj");

  material.material_data = test_texture;

  return SDL_APP_CONTINUE;
}

void draw_test() {
  tpsrla_clear_color(ctx);
  tpsrla_clear_depth(ctx);

  int posa[2] = {0, 0};
  int posb[2] = {1000, 0};
  tpsrla_Color color = {255, 0, 0, 255};
  tpsrla_draw_line(ctx, posa, posb, &color);

  posb[1] = 1000;
  color.r = 0;
  color.g = 255;
  tpsrla_draw_line(ctx, posa, posb, &color);

  posb[0] = 0;
  color.g = 0;
  color.b = 255;
  tpsrla_draw_line(ctx, posa, posb, &color);

  color.r = 255;
  color.g = 255;
  color.b = 255;
  color.a = 200;
  posa[0] = 100;
  posa[1] = 100;
  posb[0] = 200;
  posb[1] = 200;
  tpsrla_draw_box(ctx, posa, posb, &color);

  posa[0] = 300;
  posa[1] = 100;
  posb[0] = 400;
  posb[1] = 200;
  tpsrla_draw_box(ctx, posa, posb, &color);

  posa[0] = 450;
  posa[1] = 100;
  posb[0] = 550;
  posb[1] = 200;
  tpsrla_draw_box(ctx, posa, posb, &color);

  posa[0] = 200;
  posa[1] = 200;
  int rect[4] = {200, 250, 300, 350};
  tpsrla_draw_texture(ctx, posa, rect, test_texture);

  color.r = 200;
  color.g = 255;
  color.b = 255;
  color.a = 150;
  posa[0] = 300;
  posa[1] = 300;
  tpsrla_draw_texture_with_color(ctx, posa, rect, test_texture, &color);

  mat4 transform_camera;
  glm_mat4_identity(transform_camera);

  mat4 view;
  glm_mat4_inv_fast(transform_camera, view);
  tpsrla_set_view_matrix(ctx, &view[0][0]);

  //glm_look((vec3){0.0,0.0,0.0}, (vec3){1.0,0.0,0.0}, (vec3){0.0,0.0,0.0}, view);

  mat4 projection;
  glm_perspective(glm_rad(90.0), (float)window_size[0] / (float)window_size[1],
                  0.01, 100.0, projection);
  tpsrla_set_projection_matrix(ctx, &projection[0][0]);

  mat4 transform;
  glm_mat4_identity(transform);
  vec3 pos = {0, sin(TIME * 2) * 0.1, -2};
  glm_translate(transform, pos);
  glm_rotate_y(transform, sin(TIME) + 3.14, transform);
  tpsrla_set_transform_matrix(ctx, &transform[0][0]);

  tpsrla_set_depth_mode(ctx, LESS);

  tpsrla_set_cull_mode(ctx, FRONT);

  tpsrla_set_material(ctx, &material);

  tpsrla_draw_mesh(ctx, test_mesh);
}

SDL_AppResult SDL_AppIterate(void *appstate) {

  // printf("A\n");

  SDL_RenderClear(sdl_render);

  // printf("B\n");

  draw_test();

  // printf("C\n");

  SDL_UpdateTexture(texture_output, NULL, tpsrla_get_color_buffer(ctx)->data,
                    pich);
  SDL_RenderTexture(sdl_render, texture_output, NULL, NULL);

  // printf("D\n");

  draw_fps();

  SDL_RenderPresent(sdl_render);

  // printf("E\n");

  return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event) {
  if (event->type == SDL_EVENT_QUIT) {
    return SDL_APP_FAILURE;
  }

  return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result) {
  SDL_DestroyWindow(window);

  TTF_DestroyRendererTextEngine(text_engine);
  SDL_DestroyRenderer(sdl_render);
  TTF_CloseFont(font);

  tpsrla_delete_context(ctx);
  tpsrla_delete_texture(test_texture);

  tpsrla_delete_mesh(test_mesh);

  SDL_Quit();
}
