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
#include "camera.hpp"

#include <cassert>
#include <cmath>
#include <cstdlib>
#include <limits>

#include "matrix.hpp"

namespace aglea {

void Camera::set_orthographic_projection(float left, float right, float top, float bottom,
                                         float near, float far) {
    projection = mat4x4::identity();
    projection[0][0] = 2.f / (right - left);
    projection[1][1] = 2.f / (bottom - top);
    projection[2][2] = 1.f / (far - near);
    projection[0][3] = -(right + left) / (right - left);
    projection[1][3] = -(bottom + top) / (bottom - top);
    projection[2][3] = -near / (far - near);
}

void Camera::set_perspective_projection(float fovy, float aspect, float near, float far) {
    assert(std::abs(aspect - std::numeric_limits<float>::epsilon()) > 0.0f);
    const float tanHalfFovy = std::tan(fovy / 2.f);
    projection = mat4x4::zeros();
    projection[0][0] = 1.f / (aspect * tanHalfFovy);
    projection[1][1] = 1.f / (tanHalfFovy);
    projection[2][2] = far / (far - near);
    projection[3][2] = 1.f;
    projection[2][3] = -(far * near) / (far - near);
}

void Camera::set_view_direction(vec3 position, vec3 direction, View option) {
    vec3 up;
    switch (option) {
        case View::Default: up = { 0.f, -1.f, 0.f }; break;
    }

    const vec3 w = vec3::normalize(direction);
    const vec3 u = vec3::normalize(vec3::cross(w, up));
    const vec3 v = vec3::cross(w, u);

    view = mat4x4::identity();
    view[0][0] = u[0];
    view[0][1] = u[1];
    view[0][2] = u[2];
    view[1][0] = v[0];
    view[1][1] = v[1];
    view[1][2] = v[2];
    view[2][0] = w[0];
    view[2][1] = w[1];
    view[2][2] = w[2];
    view[0][3] = -vec3::dot(u, position);
    view[1][3] = -vec3::dot(v, position);
    view[2][3] = -vec3::dot(w, position);
}

void Camera::set_view_target(vec3 position, vec3 target, View option) {
    set_view_direction(position, target - position, option);
}

void Camera::set_view_yxz(vec3 position, vec3 rotation) {
    const float c3 = cos(rotation[2]);
    const float s3 = sin(rotation[2]);
    const float c2 = cos(rotation[0]);
    const float s2 = sin(rotation[0]);
    const float c1 = cos(rotation[1]);
    const float s1 = sin(rotation[1]);
    const vec3 u{ (c1 * c3 + s1 * s2 * s3), (c2 * s3), (c1 * s2 * s3 - c3 * s1) };
    const vec3 v{ (c3 * s1 * s2 - c1 * s3), (c2 * c3), (c1 * c3 * s2 + s1 * s3) };
    const vec3 w{ (c2 * s1), (-s2), (c1 * c2) };
    view = mat4x4::identity();
    view[0][0] = u[0];
    view[0][1] = u[1];
    view[0][2] = u[2];
    view[1][0] = v[0];
    view[1][1] = v[1];
    view[1][2] = v[2];
    view[2][0] = w[0];
    view[2][1] = w[1];
    view[2][2] = w[2];
    view[0][3] = -vec3::dot(u, position);
    view[1][3] = -vec3::dot(v, position);
    view[2][3] = -vec3::dot(w, position);
}

}  // namespace aglea