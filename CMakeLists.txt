cmake_minimum_required(VERSION 4.0)
project(rendermany)

include(FetchContent)
FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.4)
FetchContent_Declare(glm GIT_REPOSITORY https://github.com/g-truc/glm.git GIT_TAG 1.0.3)
FetchContent_MakeAvailable(glfw glm)

set(CMAKE_CXX_STANDARD 23)

add_executable(rendermany src/main.cpp src/gl.c
        include/stb_image.h
        include/lazycsv.hpp)
target_include_directories(rendermany PRIVATE src/ include/)
target_link_libraries(rendermany glfw glm::glm)