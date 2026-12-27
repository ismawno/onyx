cmake_minimum_required(VERSION 3.16)
project(onyx-engine)

set(RUNTIME_SOURCES main.cpp runtime.cpp identity.cpp scene.cpp project.cpp
                    assets.cpp)
set(EDITOR_SOURCES
    main.cpp
    editor.cpp
    scene.cpp
    project.cpp
    identity.cpp
    assets.cpp
    editor_console.cpp
    editor_undo_redo.cpp
    editor_utils.cpp)

# add_executable(onyx-runtime ${RUNTIME_SOURCES})
add_executable(onyx-editor ${EDITOR_SOURCES})

# tkit_default_configure(onyx-runtime)
tkit_default_configure(onyx-editor)

target_compile_definitions(onyx-editor PRIVATE ONYX_IS_EDITOR)

tkit_register_for_yaml_serialization(onyx-editor SOURCES components.hpp
                                     project.hpp identity.hpp assets.hpp)

# target_link_libraries(onyx-runtime PRIVATE onyx)
target_link_libraries(onyx-editor PRIVATE onyx)
