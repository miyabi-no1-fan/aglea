/*
    aglea
    Copyright (C) 2026  miyabi-no1-fan

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/
#include "game.hpp"

#include <aglea.hpp>
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstring>
#include <numbers>
#include <spanstream>
#include <stdexcept>
#include <utility>

#include "assets.hpp"
#include "camera.hpp"
#include "controller.hpp"

using namespace aglea;

Game::Game()
    : window(DEFAULT_WIDTH, DEFAULT_HEIGHT, GAME_NAME, 1.0 / static_cast<double>(DEFAULT_FPS)),
      device(window),
      renderer(window, device) {
    descriptor_pool =
        DescriptorPool::Builder()
            .set_max_sets(SwapChain::MAX_FRAMES_IN_FLIGHT * 2)
            .add_pool_size(vk::DescriptorType::eUniformBuffer, SwapChain::MAX_FRAMES_IN_FLIGHT)
            .add_pool_size(vk::DescriptorType::eCombinedImageSampler,
                           SwapChain::MAX_FRAMES_IN_FLIGHT)
            .build(&device);
    load_models();
    load_textures();
    load_objects();
}

struct GlobalUniformBuffer {
    void set_projection_view(mat4 v) { projection_view = v; }
    void set_light_position(vec3 v) { light_position = v; }
    void set_light_color(vec4 v) { light_color = v; }
    void set_light_ambient_color(vec4 v) { light_ambient_color = v; }

   private:
    mat4 projection_view = mat4::identity();

    // ignore w
    vec4 light_position = {};

    // w is light intensity
    vec4 light_color = {};
    vec4 light_ambient_color = {};
};

void Game::play() {
    std::vector<Buffer> global_uniform_buffer(SwapChain::MAX_FRAMES_IN_FLIGHT);
    for (std::size_t i = 0; i < SwapChain::MAX_FRAMES_IN_FLIGHT; i++) {
        global_uniform_buffer[i] = Buffer(
            device, sizeof(GlobalUniformBuffer), 1, vk::BufferUsageFlagBits::eUniformBuffer,
            vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent |
                vk::MemoryPropertyFlagBits::eHostCached);
        global_uniform_buffer[i].map();
        *static_cast<GlobalUniformBuffer*>(global_uniform_buffer[i].get_mapped_memory()) = {};
    }

    DescriptorSetLayout global_descriptor_set_layout =
        DescriptorSetLayout::Builder()
            .add_binding(0, vk::DescriptorType::eUniformBuffer,
                         vk::ShaderStageFlagBits::eAllGraphics)
            .build(device);

    auto global_descriptor_set = descriptor_pool.allocate_descriptor_sets(
        std::vector(SwapChain::MAX_FRAMES_IN_FLIGHT, global_descriptor_set_layout.get()));

    for (std::size_t i = 0; i < SwapChain::MAX_FRAMES_IN_FLIGHT; i++) {
        DescriptorWriter()
            .write_buffer(0, global_uniform_buffer[i].descriptor_info())
            .overwrite(device, global_descriptor_set[i], global_descriptor_set_layout);
    }

    RenderSystem render_system(
        device, { global_descriptor_set_layout.get(), test_texture.get_descriptor_set_layout() },
        renderer.render_pass(), assets::shaders::vertex(), assets::shaders::fragment());

    auto user = Object::create_object();
    Camera camera;
    Controller controller;

    auto previous_time_point = std::chrono::steady_clock::now();

    while (!window.should_close()) {
        window.poll_events();

        auto current_time_point = std::chrono::steady_clock::now();
        float dt =
            std::min(std::chrono::duration<float>(current_time_point - previous_time_point).count(),
                     1.0f / static_cast<float>(DEFAULT_FPS));
        previous_time_point = current_time_point;

        {  // camera view stuff
            controller.handle_user_movement_input(window, dt, user);
            camera.set_view_yxz(user.translation, user.rotation);
            camera.set_perspective_projection(50.f * std::numbers::pi / 180.f, GAME_ASPECT_RATIO,
                                              0.1f, 100.f);
        }

        {  // render
            renderer.begin_frame();

            FrameInfo frame{
                { *global_descriptor_set[renderer.current_frame_index()],
                  *test_texture.get_descriptor_set(renderer.current_frame_index()) },
                renderer.current_command_buffer(),
                objects,
                renderer.current_frame_index(),
            };

            {
                auto* ubo = static_cast<GlobalUniformBuffer*>(
                    global_uniform_buffer[frame.index].get_mapped_memory());
                ubo->set_light_ambient_color({ 1.0f, 1.0f, 1.0f, 1.0f });
                ubo->set_projection_view(camera.get_projection() * camera.get_view());
            }

            renderer.begin_render_pass();
            renderer.letterbox(GAME_ASPECT_RATIO);
            render_system.render(frame);
            renderer.end_render_pass();
            renderer.end_frame();
        }
    }

    device.get_logical_device()->waitIdle();
}

void Game::load_objects() {
    {
        auto obj = Object::create_object();
        obj.model = square_model;
        obj.translation = { 0, 0, 1 };
        auto extent = test_texture.get_image(0, 0).get_extent();
        obj.scalar = { static_cast<float>(extent.width) / static_cast<float>(extent.height), 1, 0 };
        objects.emplace(obj.get_id(), std::move(obj));
    }
    {
        auto obj = Object::create_object();
        obj.model = smooth_vase_model;
        obj.translation = { 0, 0, 3 };
        obj.scalar *= 5;
        objects.emplace(obj.get_id(), std::move(obj));
    }
    {
        auto obj = Object::create_object();
        obj.model = floor_model;
        obj.translation = { 0, 3, 0 };
        obj.scalar *= 10;
        objects.emplace(obj.get_id(), std::move(obj));
    }
}

void Game::load_models() {
    {
        auto strm = std::ispanstream(assets::models::square());
        square_model = Model::create_model_from_file(device, strm);
    }
    {
        auto strm = std::ispanstream(assets::models::smooth_vase());
        smooth_vase_model = Model::create_model_from_file(device, strm);
    }
    {
        auto strm = std::ispanstream(assets::models::floor());
        floor_model = Model::create_model_from_file(device, strm);
    }
}

void Game::load_textures() {
    auto decoder = VideoDecoder::open_file(assets::textures::test_image(), AV_PIX_FMT_RGB24);
    if (!decoder.has_value()) throw std::runtime_error("Failed to load game assets");
    auto frame = [&] {
        auto frame = decoder->next_frame();
        if (!frame.has_value()) throw std::runtime_error("Failed to load game assets");
        return std::move(frame.value());
    }();

    auto write_frame = [&frame](void* dst) {
        std::size_t width = static_cast<std::size_t>(frame->width);
        std::size_t height = static_cast<std::size_t>(frame->height);
        for (std::size_t i = 0; i < height; i++) {
            std::memcpy(static_cast<char*>(dst) + i * width * 3,
                        frame->data[0] + i * frame->linesize[0], width * 3);
        }
    };

    test_texture = Texture(device, descriptor_pool, { { 0, vk::ShaderStageFlagBits::eFragment } });

    for (std::size_t i = 0; i < aglea::SwapChain::MAX_FRAMES_IN_FLIGHT; i++) {
        test_texture.create_image(
            device, i,
            { { 0, aglea::Texture::CreateImageInfo(vk::ImageType::e2D, vk::Format::eR8G8B8Unorm,
                                                   vk::Extent3D(frame->width, frame->height, 1),
                                                   write_frame) } });
    }
}