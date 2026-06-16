//
// Created by andy on 6/5/2026.
//

#ifdef WIN32
#define NOMINMAX
#endif

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include "app.hpp"

#include <spdlog/spdlog.h>
#include "math.hpp"

template<typename A, typename... Ts> requires(std::three_way_comparable<A>)
constexpr const A& min(const A& a, const A& b, const Ts&... ts) {
    const A& m = a <= b ? a : b;
    if constexpr (std::tuple_size_v<std::tuple<Ts...>> >= 1) {
        return min(m, ts...);
    }
    return m;
}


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
    {
        vk::InstanceCreateInfo instance_create_info{};
        vk::ApplicationInfo app_info{};
        app_info.setApiVersion(vk::ApiVersion14);

        instance_create_info.setPApplicationInfo(&app_info);
        _instance = _context.createInstance(instance_create_info);
    }

    {
        _physical_device = _instance.enumeratePhysicalDevices()[0];
    }

    {
        std::vector<const char*> extensions_wanted = {
            VK_KHR_COPY_MEMORY_INDIRECT_EXTENSION_NAME,
            VK_KHR_DEVICE_ADDRESS_COMMANDS_EXTENSION_NAME,
            VK_EXT_MULTI_DRAW_EXTENSION_NAME,
        };
        std::vector<const char*> extensions;

        const auto extension_props = _physical_device.enumerateDeviceExtensionProperties();
        for (const auto& extension_want : extensions_wanted) {
            bool found = false;
            for (const auto& ext_prop : extension_props) {
                if (strcmp(ext_prop.extensionName.data(), extension_want) == 0) {
                    found = true;
                    break;
                }
            }

            if (!found) {
                spdlog::warn("Wanted extension '{}' is not available.", extension_want);
            } else {
                extensions.push_back(extension_want);
            }
        }

        // TODO: Queue selection/creation.

        vk::PhysicalDeviceFeatures2 f2{};
        // TODO: feature selection.

        vk::DeviceCreateInfo create_info{};
        create_info.setPEnabledExtensionNames(extensions);
        create_info.setPNext(&f2);

        _device = _physical_device.createDevice(create_info);
    }
}

void App::_atlas_update_limits_by_hardware() {
    const auto properties = _physical_device.getProperties();
    const auto& limits = properties.limits;
    if (_atlas_max_size == 0) {
        _atlas_max_size = min(limits.maxFramebufferWidth, limits.maxFramebufferWidth, limits.maxImageDimension2D);
    }
    _atlas_max_size = min(_atlas_max_size, limits.maxFramebufferWidth, limits.maxFramebufferHeight, limits.maxImageDimension2D);
}
