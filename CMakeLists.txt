cmake_minimum_required(VERSION 3.20)
project(BezierProject)

set(CMAKE_CXX_STANDARD 17)

# Trouve les packages installés via vcpkg
find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW REQUIRED)
find_package(OpenGL REQUIRED)

# Compile automatiquement tous les .cpp de src/ (et sous-dossiers)
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(BezierProject ${SOURCES})

# Permet d'écrire #include "curves/BSpline.h"
target_include_directories(BezierProject PRIVATE src)

# Lie les bibliothèques à ton exécutable
target_link_libraries(BezierProject PRIVATE glfw GLEW::GLEW OpenGL::GL)