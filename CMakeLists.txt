cmake_minimum_required(VERSION 3.20)
project(BezierProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(glfw3 CONFIG REQUIRED)
find_package(GLEW REQUIRED)
find_package(OpenGL REQUIRED)

file(GLOB_RECURSE LIB_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)
list(REMOVE_ITEM LIB_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")

add_library(bezier_core ${LIB_SOURCES})
target_include_directories(bezier_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(bezier_core PUBLIC glfw GLEW::GLEW OpenGL::GL)

add_executable(BezierProject src/main.cpp)
target_link_libraries(BezierProject PRIVATE bezier_core)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
