cmake_minimum_required(VERSION 3.10)
project(tpsrla C)
set(CMAKE_C_STANDARD 99)

option(TPSRLA_BUILD_TESTS "build tests" ON)

add_subdirectory(libs/cglm)

set(TPSRLA_SRCS "src/tpsrla.c" "libs/c_thread_pool/thpool.c")
add_library(tpsrla STATIC ${TPSRLA_SRCS})
target_compile_options(tpsrla PRIVATE -O3)

target_link_libraries(tpsrla PRIVATE cglm)
include_directories(src libs/c_thread_pool libs/cglm/include include)

if(TPSRLA_BUILD_TESTS)

  set(DCMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)

  file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/tests/assets DESTINATION ${CMAKE_CURRENT_BINARY_DIR})


  set(SDL_STATIC ON)
  set(BUILD_SHARED_LIBS OFF)
  set(SDLTTF_VENDORED OFF)
  set(SDLTTF_HARFBUZZ OFF)
  set(SDLIMAGE_BUILD_SHARED_LIBS OFF)

  add_subdirectory(tests/libs/sdl)
  add_subdirectory(tests/libs/sdl_image)
  add_subdirectory(tests/libs/sdl_ttf)

  include_directories(
  tests/libs/tinyobj_loader_c
  tests/libs/sdl/include
  tests/libs/sdl_image/include
  tests/libs/sdl_ttf/include
  libs/cglm/include
  include
  )

  set(BASE_EXAMPLE_LIBS tpsrla SDL3::SDL3-static SDL3_image::SDL3_image-static SDL3_ttf::SDL3_ttf-static cglm)


  add_executable(test_1 tests/test_1.c)
  target_link_libraries(test_1 PRIVATE ${BASE_EXAMPLE_LIBS})
  target_compile_options(test_1 PRIVATE -O3)

  if(WIN32)
    target_link_options(test_1 PRIVATE -static -lwinpthread -static-libgcc -static-libstdc++)
  else()
    target_link_options(test_1 PRIVATE -static-libgcc -static-libstdc++)
  endif()


endif()
