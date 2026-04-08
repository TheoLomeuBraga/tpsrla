#include "tpsrla/tpsrla.h"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

#define FAST_OBJ_IMPLEMENTATION
#include "fast_obj.h"

#include <stdio.h>

tpsrla_Texture *load_texture(const char *str) {

  SDL_Surface *sdl_image = IMG_Load(str);
  tpsrla_Texture *ret = tpsrla_new_texture(sdl_image->w, sdl_image->h, NULL);

  SDL_Surface *new_image_data =
      SDL_ConvertSurface(sdl_image, SDL_PIXELFORMAT_RGBA32);
  Uint32 *pixels = (Uint32 *)new_image_data->pixels;

  tpsrla_Color color;
  for (int i = 0; i < sdl_image->w * sdl_image->h; i++) {
    int offset = i * 4;
    SDL_GetRGBA(
        pixels[i], SDL_GetPixelFormatDetails(SDL_PIXELFORMAT_RGBA32), NULL,
        (Uint8 *)&ret->data[offset], (Uint8 *)&ret->data[offset + 1],
        (Uint8 *)&ret->data[offset + 2], (Uint8 *)&ret->data[offset + 3]);
  }
  SDL_DestroySurface(sdl_image);
  return ret;
}

tpsrla_Mesh *load_mesh(const char *filename) {

  fastObjMesh *m = fast_obj_read(filename);



  int index_count = 0;

  for (int i = 0; i < m->object_count; i++) {

    for (unsigned int ii = 0; ii < m->group_count; ii++) {
      const fastObjGroup grp = m->groups[ii];

      int idx = 0;
      for (unsigned int jj = 0; jj < grp.face_count; jj++) {
        unsigned int fv = m->face_vertices[grp.face_offset + jj];

        for (unsigned int kk = 0; kk < fv; kk++) {
            index_count++;
        }
      }
    }
  }

    tpsrla_Mesh *ret = tpsrla_new_mesh(NULL, index_count, NULL, index_count);

    int vertex_offset = 0;

    for (int i = 0; i < m->object_count; i++) {

      for (unsigned int ii = 0; ii < m->group_count; ii++) {
        const fastObjGroup grp = m->groups[ii];

        int idx = 0;
        for (unsigned int jj = 0; jj < grp.face_count; jj++) {
          unsigned int fv = m->face_vertices[grp.face_offset + jj];

          for (unsigned int kk = 0; kk < fv; kk++) {
            fastObjIndex mi = m->indices[grp.index_offset + idx];

            tpsrla_Vertex *vert = &ret->vertex[grp.index_offset + idx];

            if (mi.p) {
              vert->position[0] = m->positions[3 * mi.p + 0];
              vert->position[1] = m->positions[3 * mi.p + 1];
              vert->position[2] = m->positions[3 * mi.p + 2];
            }

            if (mi.t) {
              vert->uv_1[0] = 1.0 - m->texcoords[2 * mi.t + 0];
              vert->uv_1[1] = 1.0 - m->texcoords[2 * mi.t + 1];
            }

            if (mi.n) {
              vert->normal[0] = m->normals[3 * mi.n + 0];
              vert->normal[1] = m->normals[3 * mi.n + 1];
              vert->normal[2] = m->normals[3 * mi.n + 2];
            }


            ret->index[vertex_offset] = vertex_offset;
            vertex_offset++;
            idx++;
          }
        }
      }
    }


    fast_obj_destroy(m);
    return ret;
  }
