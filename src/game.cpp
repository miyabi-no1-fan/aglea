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
#include <memory>
#include <numbers>
#include <span>
#include <spanstream>

#include "model.hpp"
#include "object.hpp"

namespace aglea {

Game::Game()
    : window(DEFAULT_WIDTH, DEFAULT_HEIGHT, GAME_NAME, 1.0 / static_cast<double>(DEFAULT_FPS)),
      renderer(window, GAME_ASPECT_RATIO),
      simple_render_system(renderer) {
    load_render_systems();
    load_models();
    load_objects();
}

void Game::play() {
    clock_start();

    while (!window.should_close()) {
        window.poll_events();

        float dt = clock_step();

        // camera view stuff
        controller.handle_user_movement_input(renderer.window, dt, user);
        camera.set_view_yxz(user.translation, user.rotation);
        camera.set_perspective_projection(50.f * std::numbers::pi / 180.f, renderer.aspect_ratio,
                                          0.1f, 100.f);
        simple_render_system.set_projection_view(camera.get_projection() * camera.get_view());

        // render
        auto image_index = renderer.acquire_next_frame();
        simple_render_system.update();
        renderer.record_command_buffer(image_index);
        renderer.submit_frame(image_index);
    }
}

void Game::load_render_systems() {
    simple_render_system.init();
    simple_render_system.set_light_position({ 0.f, -1.f, 0.f });
    simple_render_system.set_light_color({ 1.f, 1.f, 1.f, 1.f });
    simple_render_system.set_light_ambient_color({ 1.f, 1.f, 1.f, .02f });
    renderer.render_systems.push_back(&simple_render_system);
}

void Game::load_objects() {
    {
        auto obj = std::make_unique<Object>();
        obj->model = smooth_vase_model;
        obj->translation = { 1.f, .0f, .0f };
        simple_render_system.objects[obj->get_id()] = std::move(obj);
    }
    {
        auto obj = std::make_unique<Object>();
        obj->model = smooth_vase_model;
        obj->translation = { -1.f, .0f, .0f };
        simple_render_system.objects[obj->get_id()] = std::move(obj);
    }
    {
        auto obj = std::make_unique<Object>();
        obj->model = floor_model;
        obj->translation = { .0f, .0f, .0f };
        obj->scale = { 5.f, 5.f, 5.f };
        simple_render_system.objects[obj->get_id()] = std::move(obj);
    }
}

void Game::clock_start() { previous_time_point = std::chrono::steady_clock::now(); }
float Game::clock_step() {
    auto now = std::chrono::steady_clock::now();
    float dt = std::min(std::chrono::duration<float>(now - previous_time_point).count(),
                        1.0f / static_cast<float>(DEFAULT_FPS));
    previous_time_point = now;
    return dt;
}

static constexpr char smooth_vase_obj[] = {
#embed "../models/smooth_vase.obj"
};

static constexpr char floor_obj[] = {
#embed "../models/floor.obj"
};

void Game::load_models() {
    auto smooth_vase_obj_strm = std::ispanstream(std::span(smooth_vase_obj));
    smooth_vase_model = Model::create_model_from_file(renderer.device, smooth_vase_obj_strm);

    auto floor_obj_strm = std::ispanstream(std::span(floor_obj));
    floor_model = Model::create_model_from_file(renderer.device, floor_obj_strm);
}

}  // namespace aglea
