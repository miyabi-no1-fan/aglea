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

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <numbers>
#include <span>
#include <spanstream>

#include "camera.hpp"
#include "controller.hpp"
#include "device.hpp"
#include "frame_info.hpp"
#include "matrix.hpp"
#include "model.hpp"
#include "object.hpp"
#include "render_system.hpp"
#include "renderer.hpp"

namespace aglea {

Game::Game()
    : window(DEFAULT_WIDTH, DEFAULT_HEIGHT, GAME_NAME, 1.0 / static_cast<double>(DEFAULT_FPS)),
      device(window),
      renderer(window, device, GAME_ASPECT_RATIO) {
    load_models();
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

    descriptor_pool =
        DescriptorPool::Builder()
            .set_max_sets(SwapChain::MAX_FRAMES_IN_FLIGHT)
            .add_pool_size(vk::DescriptorType::eUniformBuffer, SwapChain::MAX_FRAMES_IN_FLIGHT)
            .build(device);

    DescriptorSetLayout global_descriptor_set_layout =
        DescriptorSetLayout::Builder()
            .add_binding(0, vk::DescriptorType::eUniformBuffer,
                         vk::ShaderStageFlagBits::eAllGraphics)
            .build(device);

    std::vector<vk::UniqueDescriptorSet> global_descriptor_set(SwapChain::MAX_FRAMES_IN_FLIGHT);
    for (std::size_t i = 0; i < SwapChain::MAX_FRAMES_IN_FLIGHT; i++) {
        global_descriptor_set[i] =
            DescriptorWriter()
                .write_buffer(0, global_uniform_buffer[i].descriptor_info())
                .build(device, descriptor_pool, global_descriptor_set_layout);
    }

    RenderSystem render_system(device,
                               { *global_descriptor_set_layout.get_descriptor_set_layout() },
                               renderer.render_pass());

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
            camera.set_perspective_projection(50.f * std::numbers::pi / 180.f,
                                              renderer.aspect_ratio(), 0.1f, 100.f);
        }

        {  // render
            renderer.begin_frame();

            FrameInfo frame{ { *global_descriptor_set[renderer.current_frame_index()] },
                             renderer.current_command_buffer(),
                             renderer.current_frame_index(),
                             objects,
                             dt };

            {
                auto* ubo = static_cast<GlobalUniformBuffer*>(
                    global_uniform_buffer[frame.index].get_mapped_memory());
                ubo->set_light_position({ 0.f, -1.f, 0.f });
                ubo->set_light_color({ 1.f, 1.f, 1.f, 1.f });
                ubo->set_light_ambient_color({ 1.f, 1.f, 1.f, .02f });
                ubo->set_projection_view(camera.get_projection() * camera.get_view());
            }

            renderer.begin_render_pass();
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
        obj.model = smooth_vase_model;
        obj.translation = { 1.f, .0f, .0f };
        objects.emplace(obj.get_id(), std::move(obj));
    }
    {
        auto obj = Object::create_object();
        obj.model = smooth_vase_model;
        obj.translation = { -1.f, .0f, .0f };
        objects.emplace(obj.get_id(), std::move(obj));
    }
    {
        auto obj = Object::create_object();
        obj.model = floor_model;
        obj.translation = { .0f, .0f, .0f };
        obj.scalar = { 5.f, 5.f, 5.f };
        objects.emplace(obj.get_id(), std::move(obj));
    }
}

static constexpr char smooth_vase_obj[] = {
#embed "../assets/models/smooth_vase.obj"
};

static constexpr char floor_obj[] = {
#embed "../assets/models/floor.obj"
};

void Game::load_models() {
    auto smooth_vase_obj_strm = std::ispanstream(std::span(smooth_vase_obj));
    smooth_vase_model = Model::create_model_from_file(device, smooth_vase_obj_strm);

    auto floor_obj_strm = std::ispanstream(std::span(floor_obj));
    floor_model = Model::create_model_from_file(device, floor_obj_strm);
}

}  // namespace aglea