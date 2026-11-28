cmake_minimum_required(VERSION 3.16)
project(onyx-demo)

add_executable(onyx-hello-world hello_world.cpp)
tkit_default_configure(onyx-hello-world)
target_link_libraries(onyx-hello-world PRIVATE onyx)

add_executable(onyx-layout layout.cpp)
tkit_default_configure(onyx-layout)
target_link_libraries(onyx-layout PRIVATE onyx)

add_executable(onyx-overlay overlay.cpp)
tkit_default_configure(onyx-overlay)
target_link_libraries(onyx-overlay PRIVATE onyx)

add_executable(onyx-lights lights.cpp)
tkit_default_configure(onyx-lights)
target_link_libraries(onyx-lights PRIVATE onyx)

add_executable(onyx-transparency transparency.cpp)
tkit_default_configure(onyx-transparency)
target_link_libraries(onyx-transparency PRIVATE onyx)

add_executable(onyx-render-texture render_texture.cpp)
tkit_default_configure(onyx-render-texture)
target_link_libraries(onyx-render-texture PRIVATE onyx)

if(ONYX_ENABLE_HOOKS)
  add_executable(onyx-hooks hooks.cpp)
  tkit_default_configure(onyx-hooks)
  target_link_libraries(onyx-hooks PRIVATE onyx)
endif()

if(ONYX_INCLUDE_DEFAULT_FONT)
  add_executable(onyx-text text.cpp)
  tkit_default_configure(onyx-text)
  target_link_libraries(onyx-text PRIVATE onyx)

  add_executable(onyx-control-center control_center.cpp)
  tkit_default_configure(onyx-control-center)
  target_link_libraries(onyx-control-center PRIVATE onyx)
  # the Shaders panel's file dialog opens on the sample hooks, and compiled
  # hooks are cached in the build tree
  target_compile_definitions(
    onyx-control-center
    PRIVATE ONYX_DEMO_SHADER_HOOKS_PATH="${CMAKE_CURRENT_SOURCE_DIR}/shader_hooks"
            ONYX_DEMO_HOOK_CACHE_PATH="${CMAKE_CURRENT_BINARY_DIR}/hook-cache")

  # the control center runs the automated tests through the onyx-tests
  # executable, when it is built
  if(TARGET onyx-tests)
    target_compile_definitions(
      onyx-control-center
      PRIVATE ONYX_TESTS_EXECUTABLE="$<TARGET_FILE:onyx-tests>")
    add_dependencies(onyx-control-center onyx-tests)
  endif()
endif()
if(ONYX_ENABLE_IMGUI)
  add_executable(onyx-imgui imgui.cpp)

  tkit_default_configure(onyx-imgui)
  target_link_libraries(onyx-imgui PRIVATE onyx)
endif()
