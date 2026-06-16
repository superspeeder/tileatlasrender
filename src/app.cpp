//
// Created by andy on 6/5/2026.
//

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include "app.hpp"

#include "../cmake-build-release/_deps/spdlog-src/include/spdlog/spdlog.h"
#include "math.hpp"

ScopedWindow::ScopedWindow(int width, int height, const char *title, GLFWmonitor *monitor, GLFWwindow *share) {
    window = glfwCreateWindow(width, height, title, monitor, share);
}

ScopedWindow::~ScopedWindow() {
    if (window)
        glfwDestroyWindow(window);
}

App::App() : _window(nullptr) {
    glfwInit();
}

App::~App() {}

void App::build_atlases() {
    collect_texture_paths();

    if (!std::filesystem::is_directory(_atlas_output_dir)) {
        std::filesystem::create_directory(_atlas_output_dir);
    }

    _setup_vulkan_context();
    _atlas_update_limits_by_hardware();

    _tiles_per_atlas_axis = (_atlas_max_size) / _tile_size;
    _real_atlas_size      = _tiles_per_atlas_axis * _tile_size;

    spdlog::debug("Using {}x{} tiles", _tile_size, _tile_size);
    spdlog::info("Atlases will be {}x{} ({}x{} tiles, total {} tiles)", _real_atlas_size, _real_atlas_size, _tiles_per_atlas_axis, _tiles_per_atlas_axis,
                 _tiles_per_atlas_axis * _tiles_per_atlas_axis);
    _num_atlases = ceildiv(static_cast<uint32_t>(_texture_paths.size()), _tiles_per_atlas_axis * _tiles_per_atlas_axis);
    spdlog::info("Will create {} atlases", _num_atlases);

}

void App::collect_texture_paths() {
    for (const auto &entry : std::filesystem::recursive_directory_iterator(_texture_source_dir)) {
        if (entry.path().extension() == ".png") {
            _texture_paths.push_back(entry.path());
        }
    }
    spdlog::info("Found {} textures to load", _texture_paths.size());
}

void App::create_window() {
    _window = ScopedWindow(800, 800, "Window", nullptr, nullptr);
}

void App::set_texture_source_dir(const std::filesystem::path &texture_source_dir) {
    _texture_source_dir = texture_source_dir;
}

void App::_setup_vulkan_context() {
}
