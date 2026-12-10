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
#pragma once
#include <chrono>
#include <cstddef>
#include <memory>

#include "camera.hpp"
#include "controller.hpp"
#include "model.hpp"
#include "object.hpp"
#include "render_system.hpp"
#include "renderer.hpp"
#include "window.hpp"

namespace aglea {

static constexpr float GAME_ASPECT_RATIO = 16.0f / 9.0f;  // w / h
static constexpr std::size_t DEFAULT_WIDTH = 1280;
static constexpr std::size_t DEFAULT_HEIGHT = 720;
static constexpr std::size_t DEFAULT_FPS = 60;
static constexpr const char* GAME_NAME = "aglea";

class Game {
    Window window;
    Device device;
    Renderer renderer;
    RenderSystem render_system;

    Object user;
    Camera camera;
    Controller controller;

    // clock
    std::chrono::time_point<std::chrono::steady_clock> previous_time_point;

    std::shared_ptr<Model> smooth_vase_model;
    std::shared_ptr<Model> floor_model;
    Object::Map objects;

   public:
    Game();
    ~Game() { device.get_logical_device()->waitIdle(); }
    void play();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
    Game(Game&&) noexcept = delete;
    Game& operator=(Game&&) noexcept = delete;

   private:
    void load_models();
    void load_objects();

    // return dt
    float clock_step();
    void clock_start();
};

}  // namespace aglea