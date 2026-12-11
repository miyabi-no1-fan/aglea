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
#include "controller.hpp"

#include <aglea/matrix.hpp>
#include <aglea/object.hpp>
#include <aglea/window.hpp>
#include <cmath>
#include <limits>
#include <numbers>

namespace aglea {

void Controller::handle_user_movement_input(const Window& window, float dt, Object& user) {
    double xpos{}, ypos{};
    glfwGetCursorPos(window.get_window(), &xpos, &ypos);

    float dx = 0.0f, dy = 0.0f;
    if (prev_cursor_xpos.has_value() && prev_cursor_ypos.has_value()) {
        dx = xpos - prev_cursor_xpos.value();
        dy = ypos - prev_cursor_ypos.value();
    }
    prev_cursor_xpos = xpos;
    prev_cursor_ypos = ypos;

    user.rotation[1] += cursor_speed * dt * dx;
    user.rotation[0] -= cursor_speed * dt * dy;

    user.rotation = {
        std::fmodf(user.rotation[0], std::numbers::pi * 2.f),
        std::fmodf(user.rotation[1], std::numbers::pi * 2.f),
        std::fmodf(user.rotation[2], std::numbers::pi * 2.f),
    };

    float pitch = user.rotation[0];
    float yaw = user.rotation[1];

    const vec3 right = { std::cos(yaw), 0.f, -std::sin(yaw) };
    const vec3 foward = { std::sin(yaw) * std::cos(pitch), -std::sin(pitch),
                          std::cos(yaw) * std::cos(pitch) };
    const vec3 up = { 0.f, -1.f, 0.f };

    vec3 move = {};
    if (glfwGetKey(window.get_window(), GLFW_KEY_D) == GLFW_PRESS) move += right;
    if (glfwGetKey(window.get_window(), GLFW_KEY_A) == GLFW_PRESS) move -= right;
    if (glfwGetKey(window.get_window(), GLFW_KEY_W) == GLFW_PRESS) move += foward;
    if (glfwGetKey(window.get_window(), GLFW_KEY_S) == GLFW_PRESS) move -= foward;
    if (glfwGetKey(window.get_window(), GLFW_KEY_SPACE) == GLFW_PRESS) move += up;
    if (glfwGetKey(window.get_window(), GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) move -= up;

    if (move.length() > std::numeric_limits<float>::epsilon()) {
        user.translation += move_speed * dt * vec3::normalize(move);
    }

    if (glfwGetKey(window.get_window(), GLFW_KEY_LEFT_ALT) == GLFW_PRESS)
        glfwSetInputMode(window.get_window(), GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    else glfwSetInputMode(window.get_window(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

}  // namespace aglea