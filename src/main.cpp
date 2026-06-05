#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image.h>
#include <stb_image_write.h>

#include <cstdint>
#include <iostream>
#include <vector>

#include "glad/gl.h"

#include "GLFW/glfw3.h"

#define GLM_ENABLE_EXPERIMENTAL

#include <filesystem>
#include <glm/glm.hpp>
#include <glm/gtx/matrix_transform_2d.hpp>
#include <mutex>
#include <queue>
#include <ranges>
#include <string>
#include <string_view>
#include <thread>

#include "glm/ext/scalar_constants.hpp"

#include "lazycsv.hpp"

// Shaders
const char* vsh = R"(#version 450 core

layout(location = 0) in vec2 posIn;
layout(location = 1) in vec2 uvIn;

out vec2 fUV;

void main() {
    gl_Position = posIn;
    fUV = uvIn;
}
)";

const char* fsh = R"(#version 450 core

in vec2 fUV;

uniform sampler2D uTextureAtlas;

out vec4 colorOut;

void main() {
    colorOut = texture(uTextureAtlas, fUV);
}
)";

// Configuration
uint32_t    atlas_grid_size = 89;
const char* images_dir      = "source_images/";
const char* output_image    = "output.png";
const char* image_positions = "positions.csv";
uint32_t    tile_size       = 2048;
// x,y,rotation

struct Vertex {
    glm::vec2 position, uv;
};

struct InputRow {
    glm::uvec2 position;
    float      rotation;
};

struct Tile {
    std::vector<InputRow> input_data;
    std::vector<Vertex>   vertices;
    std::vector<uint32_t> indices;
};

constexpr uint32_t tile_index(uint16_t tx, uint16_t ty) { return tx | (ty << 16); }

constexpr glm::uvec2 tile_pos(uint32_t ti) { return {ti & 0xFFFF, (ti >> 16) & 0xFFFF}; }

std::unordered_map<uint32_t, Tile*> tiles;

std::queue<std::filesystem::path> load_queue;
std::mutex                        lq_mutex;
std::atomic_uint32_t              num_in_queue           = 0;
std::atomic_uint32_t              num_pending_after_load = 0;
uint32_t                          MAX_PENDING            = 32;
std::atomic_flag                  lqflag, liflag;
std::atomic_bool                  queue_done = false;

struct ImageData {
    unsigned char* data;
    int            w, h;
};

std::queue<ImageData> loaded_images;
std::mutex            li_mutex;

std::vector<std::jthread> loader_threads;
std::atomic_int mut_waits = 0;
std::atomic_int mut_waits2 = 0;

void image_loader(std::stop_token stop_token) {
    while (!stop_token.stop_requested()) {
        if (queue_done && num_in_queue <= 0) {
            break; // nothing to load
        }

        // wait until we can start one so we don't run out of memory
        while (num_pending_after_load > MAX_PENDING) {
            // std::cout << "NPAL-Wait: <Max" << "\n";
            ++mut_waits;
            num_pending_after_load.wait(MAX_PENDING + 1);
            --mut_waits;

            if (stop_token.stop_requested()) {
                break;
            }
        }

        if (stop_token.stop_requested()) {
            break;
        }

        if (num_in_queue > 0) {
            // std::cout << "mutw\n";
            ++mut_waits;
            lq_mutex.lock();
            if (load_queue.empty()) {
                --mut_waits;
                lq_mutex.unlock();
                continue; // empty, we should just reset the loop and try again.
            }
            --num_in_queue;
            std::filesystem::path ipath = load_queue.front();
            // std::cout << "Load-1 " << ipath << "\n";
            load_queue.pop();
            lq_mutex.unlock();
            --mut_waits;


            int            w, h, c;
            unsigned char* data = stbi_load(ipath.string().c_str(), &w, &h, &c, 4);
            ++mut_waits;
            li_mutex.lock();
            loaded_images.emplace(data, w, h);
            num_pending_after_load.fetch_add(1);
            li_mutex.unlock();
            --mut_waits;
        }
        else {
            ++mut_waits2;
            num_in_queue.wait(0);
            --mut_waits2;
        }
    }
}

// queues paths to load
void load_queuer(std::stop_token stop_token) {
    auto dir_it = std::filesystem::recursive_directory_iterator(images_dir);
    while (!stop_token.stop_requested() && dir_it != std::filesystem::recursive_directory_iterator{}) {
        std::filesystem::directory_entry entry;
        do {
            entry = *dir_it;
            ++dir_it;
        }
        while (entry.is_directory() || entry.path().extension() != ".png");
        // std::cout << "Queue-about-Acq-lock" << "\n";
        ++mut_waits;
        lq_mutex.lock();
        load_queue.emplace(entry.path());
        // std::cout << "Queue " << entry.path() << " | " << load_queue.size() << "\n";
        num_in_queue.fetch_add(1);
        num_in_queue.notify_one(); // wake up there's a new image.
        lq_mutex.unlock();
        --mut_waits;
    }

    queue_done = true;
    num_in_queue.notify_all();
    std::cout << "Done queueing\n";
}

void push_quad(Tile* tile, glm::vec2 pos, float rotation) {
    glm::vec2 tr = glm::vec2{glm::cos(rotation + 1.0 * glm::pi<float>() / 2.0) / 2.0,
                             glm::sin(rotation + 1.0 * glm::pi<float>() / 2.0) / 2.0} +
                   pos;
    glm::vec2 tl = glm::vec2{glm::cos(rotation + 3.0 * glm::pi<float>() / 2.0) / 2.0,
                             glm::sin(rotation + 3.0 * glm::pi<float>() / 2.0) / 2.0} +
                   pos;
    glm::vec2 bl = glm::vec2{glm::cos(rotation + 5.0 * glm::pi<float>() / 2.0) / 2.0,
                             glm::sin(rotation + 5.0 * glm::pi<float>() / 2.0) / 2.0} +
                   pos;
    glm::vec2 br = glm::vec2{glm::cos(rotation + 7.0 * glm::pi<float>() / 2.0) / 2.0,
                             glm::sin(rotation + 7.0 * glm::pi<float>() / 2.0) / 2.0} +
                   pos;

    uint32_t is = tile->vertices.size();
    tile->vertices.push_back({tl, {0.0, 1.0}});
    tile->vertices.push_back({tr, {1.0, 0.0}});
    tile->vertices.push_back({bl, {0.0, 0.0}});
    tile->vertices.push_back({br, {1.0, 0.0}});

    tile->indices.push_back(is + 2);
    tile->indices.push_back(is + 3);
    tile->indices.push_back(is + 1);

    tile->indices.push_back(is + 2);
    tile->indices.push_back(is + 1);
    tile->indices.push_back(is);
}

void read_input() {
    lazycsv::parser parser{image_positions};
    for (const auto row : parser) {
        const auto [x, y, r] = row.cells(0, 1, 2);
        const auto apos      = glm::uvec2{std::atoi(x.trimmed().data()), std::atoi(y.trimmed().data())};
        const auto tpos      = apos / tile_size;
        const auto lpos      = apos - tpos * tile_size;
        const auto ti        = tile_index((uint16_t)apos.x, (uint16_t)apos.y);
        if (const auto& tile = tiles.find(ti); tile != tiles.end()) {
            Tile* t = tile->second;
            t->input_data.emplace_back(apos, static_cast<float>(std::atof(r.trimmed().data())));
        }
        else {
            Tile* t       = new Tile;
            t->vertices   = {};
            t->indices    = {};
            t->input_data = {};
            t->input_data.emplace_back(lpos, static_cast<float>(std::atof(r.trimmed().data())));
            tiles[ti] = t;
        }
    }
}

GLFWwindow* window;

size_t cursor = 0;

unsigned int input_tex, input_fb;

glm::ivec2 load_image_final(ImageData data) {
    glBindTexture(GL_TEXTURE_2D, input_tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, data.w, data.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data.data);

    stbi_image_free(data.data);
    return {data.w, data.h};
}

void build_atlas(const std::filesystem::recursive_directory_iterator& end, unsigned int fb, size_t atlas_size) {
    size_t images_per_atlas_side = atlas_size / atlas_grid_size;

    for (size_t i = 0; i < images_per_atlas_side; i++) {
        for (size_t j = 0; j < images_per_atlas_side; j++) {
            // std::cout << "E " << i << " " << j << "\n";

            while (num_pending_after_load <= 0) {
                if (queue_done && num_in_queue <= 0) {
                    return;
                }

                std::this_thread::yield(); // kinda shitty wait but don't want to dig through more atomic ops to
                                           // configure thread wakeup more properly rn.
            }

            ++mut_waits;
            li_mutex.lock();
            num_pending_after_load.fetch_sub(1);
            num_pending_after_load.notify_one(); // couldn't notify self because self is waiting for 1 to exist

            ImageData entry = loaded_images.front();
            loaded_images.pop();
            li_mutex.unlock();
            --mut_waits;

            glm::ivec2 s = load_image_final(entry);

            glBlitNamedFramebuffer(input_fb, fb, 0, 0, s.x, s.y, atlas_grid_size * j, atlas_grid_size * i,
                                   atlas_grid_size * (j + 1), atlas_grid_size * (i + 1), GL_COLOR_BUFFER_BIT,
                                   GL_LINEAR);
        }
    }
}

int main() {
    stbi_set_flip_vertically_on_load(true);

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window = glfwCreateWindow(800, 800, "Window", nullptr, nullptr);
    glfwMakeContextCurrent(window);
    glfwHideWindow(window);
    gladLoadGL(glfwGetProcAddress);

    read_input();

    size_t atlas_size = 2048;
    size_t c = atlas_size / atlas_grid_size;
    atlas_size = c * atlas_grid_size;

    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, atlas_size, atlas_size, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    unsigned int atlas_fb;
    glCreateFramebuffers(1, &atlas_fb);
    glBindFramebuffer(GL_FRAMEBUFFER, atlas_fb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);

    glGenTextures(1, &input_tex);
    glBindTexture(GL_TEXTURE_2D, input_tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 512, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    glCreateFramebuffers(1, &input_fb);
    glBindFramebuffer(GL_FRAMEBUFFER, input_fb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, input_tex, 0);

    glEnable(GL_BLEND);

    using clock             = std::chrono::high_resolution_clock;
    clock::time_point start = clock::now();
    clock::time_point all_start = start;

    std::jthread load_queuer_thread = std::jthread(load_queuer);
    for (uint32_t i = 0; i < std::thread::hardware_concurrency(); i++) {
        loader_threads.push_back(std::jthread(image_loader));
    }

    using duration = std::chrono::duration<double>;

    uint32_t n = 0;

    unsigned char *atlas_px = (unsigned char*)malloc(atlas_size * atlas_size * 4);


    while (!queue_done || num_in_queue > 0 || num_pending_after_load > 0) {
        glClearTexImage(texture, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

        build_atlas(std::filesystem::recursive_directory_iterator{}, atlas_fb, atlas_size);

        std::string afn = "atlases/atlas_" + std::to_string(n++) + ".png";
        glBindFramebuffer(GL_READ_FRAMEBUFFER, atlas_fb);
        glGetTextureImage(texture, 0, GL_RGBA, GL_UNSIGNED_BYTE, atlas_size * atlas_size * 4, atlas_px);
        stbi_flip_vertically_on_write(true);
        stbi_write_png(afn.c_str(), atlas_size, atlas_size, 4, (const void*)atlas_px, 0);

        clock::time_point end = clock::now();
        std::cout << "Atlas build took " << std::chrono::duration_cast<duration>(end - start).count() * 1000.0 << " ms\n";
        start = clock::now();

        // Now continue drawing tiles.


    }

    free(atlas_px);

    clock::time_point end = clock::now();
    std::cout << "All atlas build took " << std::chrono::duration_cast<duration>(end - all_start).count() * 1000.0 << " ms\n";

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    glBlitNamedFramebuffer(atlas_fb, 0, 0, 0, atlas_size, atlas_size, 0, 0, 800, 800, GL_COLOR_BUFFER_BIT, GL_LINEAR);
    glfwShowWindow(window);
    glfwSwapBuffers(window);

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
    }

    for (auto& loader_thread : loader_threads) {
        loader_thread.request_stop();
    }

    load_queuer_thread.request_stop();

    // really broken stuff because I multithreaded stuff but I haven't fixed the race conditions for when everything needs to stop.
    num_pending_after_load = 0;
    num_pending_after_load.notify_all();
    num_in_queue.notify_all();
    num_in_queue = 1;
    num_in_queue.notify_all();

    std::cout << "Requested stops\n";
    std::cout << mut_waits << " waits causing problems\n";
    std::cout << mut_waits2 << " waits causing problems\n";

    for (auto& loader_thread : loader_threads) {
        loader_thread.join();
    }

    load_queuer_thread.join();

    glfwTerminate();
    return 0;
}
