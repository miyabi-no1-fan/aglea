/*
    snake_game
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
#include <cstddef>

#include "renderer.hpp"
#include "window.hpp"

namespace aglea {

static constexpr float GAME_ASPECT_RATIO = 1.0f / 1.0f;  // w / h
static constexpr std::size_t DEFAULT_WIDTH = 1280;
static constexpr std::size_t DEFAULT_HEIGHT = 720;
static constexpr std::size_t DEFAULT_FPS = 24;
static constexpr const char* GAME_NAME = "snake_game";

class Game {
    Window window;
    Renderer renderer;

   public:
    Game();
    ~Game() { renderer.device.logical_device->waitIdle(); }
    void play();
};

}  // namespace aglea