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

#include "matrix.hpp"

namespace aglea {

class Camera {
    mat4x4 projection = mat4x4::identity();
    mat4x4 view = mat4x4::identity();

   public:
    enum class View {
        Default,
    };

    void set_perspective_projection(float fovy, float aspect, float near, float far);
    void set_orthographic_projection(float left, float right, float top, float bottom, float near,
                                     float far);

    void set_view_direction(vec3 position, vec3 direction, View option = View::Default);
    void set_view_target(vec3 position, vec3 target, View option = View::Default);
    void set_view_yxz(vec3 position, vec3 rotate);

    const mat4x4& get_projection() const { return projection; }
    const mat4x4& get_view() const { return view; }
};

}  // namespace aglea