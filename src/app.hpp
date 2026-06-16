//
// Created by andy on 6/5/2026.
//

#pragma once
#include <filesystem>
#include <vector>

#include <CLI/CLI.hpp>

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <vulkan/vulkan_raii.hpp>

struct ScopedWindow {
    GLFWwindow *window;

    explicit inline ScopedWindow(nullptr_t) : window(nullptr) {};
    ScopedWindow(int width, int height, const char *title, GLFWmonitor *monitor, GLFWwindow *share);
    ~ScopedWindow();

    ScopedWindow(const ScopedWindow &other)                = delete;
    ScopedWindow(ScopedWindow &&other) noexcept            = default;
    ScopedWindow &operator=(const ScopedWindow &other)     = delete;
    ScopedWindow &operator=(ScopedWindow &&other) noexcept = default;

    inline GLFWwindow *operator*() const { return window; };
};

class App {
  public:
    App();
    ~App();

    App(const App &other)                = delete;
    App(App &&other) noexcept            = delete;
    App &operator=(const App &other)     = delete;
    App &operator=(App &&other) noexcept = delete;

    void build_atlases();

    void collect_texture_paths();
    void create_window();

    [[nodiscard]] std::filesystem::path get_texture_source_dir() const { return _texture_source_dir; }

    [[nodiscard]] std::vector<std::filesystem::path> get_texture_paths() const { return _texture_paths; }

    void set_texture_source_dir(const std::filesystem::path &texture_source_dir);

    [[nodiscard]] std::filesystem::path atlas_output_dir() const { return _atlas_output_dir; }

    void set_atlas_output_dir(const std::filesystem::path &atlas_output_dir) { _atlas_output_dir = atlas_output_dir; }

    [[nodiscard]] uint32_t atlas_max_size() const { return _atlas_max_size; }

    [[nodiscard]] uint32_t tile_size() const { return _tile_size; }

    [[nodiscard]] uint32_t real_atlas_size() const { return _real_atlas_size; }

    [[nodiscard]] uint32_t tiles_per_atlas_axis() const { return _tiles_per_atlas_axis; }

    [[nodiscard]] uint32_t num_atlases() const { return _num_atlases; }

    void set_atlas_max_size(const uint32_t atlas_max_size) { _atlas_max_size = atlas_max_size; }

    void set_tile_size(const uint32_t tile_size) { _tile_size = tile_size; }

  private:
    std::filesystem::path              _texture_source_dir = "source_images/";
    std::filesystem::path              _atlas_output_dir   = "atlases/";
    std::vector<std::filesystem::path> _texture_paths;

    uint32_t _atlas_max_size = 2048;
    uint32_t _tile_size      = 89;

    uint32_t _real_atlas_size;
    uint32_t _tiles_per_atlas_axis;
    uint32_t _num_atlases;

    ScopedWindow _window;

    vk::raii::Context _context{};
    vk::raii::Instance _instance{nullptr};
    vk::raii::PhysicalDevice _physical_device{nullptr};
    vk::raii::Device _device{nullptr};
    std::vector<vk::raii::Queue> _graphics_queues{};
    std::vector<vk::raii::Queue> _transfer_queues{};
    uint32_t _graphics_family, _transfer_family;

    void _setup_vulkan_context();

    /**
     * @brief Restrict limits based on what current hardware supports.
     *
     * Prevents the system from trying to create atlases larger than the systems max texture size (or
     */
    void _atlas_update_limits_by_hardware();
};
