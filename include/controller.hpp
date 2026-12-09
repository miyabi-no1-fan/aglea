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

#include "simple_render_system/object.hpp"
#include "window.hpp"

namespace aglea {

class Controller {
    double prev_cursor_xpos;
    double prev_cursor_ypos;

    float move_speed = 3.f;
    float cursor_speed = 1.0f;

   public:
    void handle_user_movement_input(const Window& window, float dt, SimpleRenderSystemObject& user);
};

}  // namespace aglea