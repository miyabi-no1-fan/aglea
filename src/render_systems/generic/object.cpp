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
#include "render_systems/generic/object.hpp"

#include <vulkan/vulkan.hpp>

#include "matrix.hpp"

namespace aglea {

static RenderSystemGenericObject::Id global_id = 0;
RenderSystemGenericObject::RenderSystemGenericObject() { id = ++global_id; }

void RenderSystemGenericObject::draw(const vk::UniqueCommandBuffer& cmd) {
    model->bind(cmd);
    model->draw(cmd);
}

// Matrix corrsponds to Offset * Ry * Rx * Rz * Scalar
// Rotations correspond to Tait-bryan angles of Y(1), X(2), Z(3)
// https://en.wikipedia.org/wiki/Euler_angles#Rotation_matrix
mat4x4 RenderSystemGenericObject::model_matrix() {
    const float c3 = cos(rotation[2]);
    const float s3 = sin(rotation[2]);
    const float c2 = cos(rotation[0]);
    const float s2 = sin(rotation[0]);
    const float c1 = cos(rotation[1]);
    const float s1 = sin(rotation[1]);
    return mat4x4(
        {
            scale[0] * (c1 * c3 + s1 * s2 * s3),
            scale[1] * (c3 * s1 * s2 - c1 * s3),
            scale[2] * (c2 * s1),
            translation[0],
        },
        {
            scale[0] * (c2 * s3),
            scale[1] * (c2 * c3),
            scale[2] * (-s2),
            translation[1],
        },
        {
            scale[0] * (c1 * s2 * s3 - c3 * s1),
            scale[1] * (c1 * c3 * s2 + s1 * s3),
            scale[2] * (c1 * c2),
            translation[2],
        },
        { 0.f, 0.f, 0.f, 1.f });
}

// Matrix corrsponds to Offset * Ry * Rx * Rz * Scalar
// Rotations correspond to Tait-bryan angles of Y(1), X(2), Z(3)
// https://en.wikipedia.org/wiki/Euler_angles#Rotation_matrix
mat4x4 RenderSystemGenericObject::normal_matrix() {
    const float c3 = cos(rotation[2]);
    const float s3 = sin(rotation[2]);
    const float c2 = cos(rotation[0]);
    const float s2 = sin(rotation[0]);
    const float c1 = cos(rotation[1]);
    const float s1 = sin(rotation[1]);
    const vec3 invScale = vec3(1.f / scale[0], 1.f / scale[1], 1.f / scale[2]);
    return mat4x4(
        {
            invScale[0] * (c1 * c3 + s1 * s2 * s3),
            invScale[1] * (c3 * s1 * s2 - c1 * s3),
            invScale[2] * (c2 * s1),
            0.f,
        },
        {
            invScale[0] * (c2 * s3),
            invScale[1] * (c2 * c3),
            invScale[2] * (-s2),
            0.f,
        },
        {
            invScale[0] * (c1 * s2 * s3 - c3 * s1),
            invScale[1] * (c1 * c3 * s2 + s1 * s3),
            invScale[2] * (c1 * c2),
            0.f,

        },
        { 0.f, 0.f, 0.f, 1.f });
}

}  // namespace aglea