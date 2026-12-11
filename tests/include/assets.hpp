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
#include <span>

namespace assets {

namespace shaders {
std::span<const char> vertex();
std::span<const char> fragment();
}  // namespace shaders

namespace models {
std::span<const char> smooth_vase();
std::span<const char> floor();
std::span<const char> square();
}  // namespace models

namespace textures {
std::span<const char> test_image();
}

}  // namespace assets