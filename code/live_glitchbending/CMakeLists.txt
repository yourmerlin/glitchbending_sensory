# Built and launched by run.bat. Pick the file with -DMAIN=<name>.c++
cmake_minimum_required(VERSION 3.20)
cmake_policy(SET CMP0091 NEW)
project(glitchbending CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(SFML_STATIC_LIBRARIES TRUE)

set(MAIN "geometryShader_practice.c++" CACHE STRING "Source file to build")
get_filename_component(APP ${MAIN} NAME_WE)

find_package(SFML 2 COMPONENTS window system CONFIG REQUIRED)
find_package(GLEW REQUIRED)
find_package(OpenGL REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)

set_source_files_properties(${MAIN} PROPERTIES LANGUAGE CXX)
add_executable(${APP} ${MAIN})
target_compile_options(${APP} PRIVATE /TP)
target_include_directories(${APP} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(${APP} PRIVATE
    sfml-window sfml-system GLEW::GLEW OpenGL::GL
    glad::glad glfw glm::glm assimp::assimp)
