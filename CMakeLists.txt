cmake_minimum_required(VERSION 4.0)
project(rendermany)

set(CMAKE_CXX_STANDARD 23)

include(FetchContent)
FetchContent_Declare(glfw GIT_REPOSITORY https://github.com/glfw/glfw.git GIT_TAG 3.4)
FetchContent_Declare(glm GIT_REPOSITORY https://github.com/g-truc/glm.git GIT_TAG 1.0.3)
FetchContent_Declare(Vulkan GIT_REPOSITORY https://github.com/KhronosGroup/Vulkan-Headers.git GIT_TAG v1.4.353)
FetchContent_Declare(spdlog GIT_REPOSITORY https://github.com/gabime/spdlog.git GIT_TAG v1.17.0)
FetchContent_Declare(nlohmann_json GIT_REPOSITORY https://github.com/nlohmann/json.git GIT_TAG v3.12.0)
FetchContent_Declare(cli11 GIT_REPOSITORY https://github.com/cliutils/cli11.git GIT_TAG v2.6.2)
FetchContent_MakeAvailable(glfw glm Vulkan spdlog nlohmann_json cli11)

set(CMAKE_CXX_STANDARD 23)

add_executable(rendermany src/main.cpp
        include/stb_image.h
        include/lazycsv.hpp
        src/main.cpp
        src/app.cpp
        src/app.hpp
        src/math.hpp)
target_include_directories(rendermany PRIVATE src/ include/)
target_link_libraries(rendermany glfw glm::glm Vulkan::Headers spdlog::spdlog nlohmann_json::nlohmann_json CLI11::CLI11)
target_compile_definitions(rendermany PRIVATE GLM_ENABLE_EXPERIMENTAL GLFW_INCLUDE_NONE GLFW_INCLUDE_VULKAN VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1)