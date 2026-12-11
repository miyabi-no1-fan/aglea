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
#include "assets.hpp"

#include <span>

namespace assets {

namespace shaders {
std::span<const char> vertex() {
    static constexpr const char vertex_shader[] = {
        #embed "../shaders/dist/shader.vert.spv"
    };
    return vertex_shader;
}

std::span<const char> fragment() {
    static constexpr const char fragment_shader[] = {
        #embed "../shaders/dist/shader.frag.spv"
    };
    return fragment_shader;
}
}  // namespace shaders

namespace models {
std::span<const char> smooth_vase() {
    static constexpr const char smooth_vase[] = {
        #embed "../assets/models/smooth_vase.obj"
    };
    return smooth_vase;
}

std::span<const char> floor() {
    static constexpr const char floor[] = {
        #embed "../assets/models/floor.obj"
    };
    return floor;
}

std::span<const char> square() {
    static constexpr const char square[] = {
        #embed "../assets/models/square.obj"
    };
    return square;
}
}  // namespace models

namespace textures {
std::span<const char> test_image() {
    static constexpr const char image[] = {
        #embed "../assets/textures/leia.jpg"
    };
    return image;
}
}  // namespace textures

}  // namespace assets