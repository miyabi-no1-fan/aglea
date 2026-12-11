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
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vulkan/vulkan.hpp>

#include "matrix.hpp"
#include "model.hpp"
#include "texture.hpp"

namespace aglea {

struct Object {
    using Id = std::uint64_t;
    using Map = std::unordered_map<Id, Object>;

    Object(const Object&) = delete;
    Object& operator=(const Object&) = delete;
    Object(Object&&) noexcept = default;
    Object& operator=(Object&&) noexcept = default;

    static Object create_object();

    std::shared_ptr<Model> model;
    std::shared_ptr<Texture> texture;
    vec3 rotation;
    vec3 translation;
    vec3 scalar = { 1.f, 1.f, 1.f };

    mat4 model_matrix() const;
    mat4 normal_matrix() const;

    Id get_id() const { return id; }

   private:
    Object() = default;
    Id id;
};

}  // namespace aglea