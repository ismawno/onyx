cmake_minimum_required(VERSION 3.16)
project(onyx-engine)

# set(ENGINE_SOURCES engine/engine.cpp)
set(EDITOR_SOURCES
    engine/main.cpp
    engine/editor.cpp
    engine/editor_console.cpp
    engine/editor_scene.cpp
    engine/editor_project.cpp
    engine/editor_undo_redo.cpp
    engine/editor_serialization.cpp
    engine/utils.cpp)

# add_library(onyx-engine STATIC ${ENGINE_SOURCES})
add_executable(onyx-editor ${EDITOR_SOURCES})

# tkit_default_configure(onyx-engine)
tkit_default_configure(onyx-editor)

# tkit_register_for_yaml_serialization(onyx-engine SOURCES engine/components.hpp
# engine/engine.hpp)
tkit_register_for_yaml_serialization(onyx-editor SOURCES engine/components.hpp
                                     engine/engine.hpp)

# target_link_libraries(onyx-engine PUBLIC onyx)
target_link_libraries(onyx-editor PRIVATE onyx)
