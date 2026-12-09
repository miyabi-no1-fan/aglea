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
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vulkan/vulkan.hpp>

#include "matrix.hpp"
#include "model.hpp"

namespace aglea {

class RenderSystemGenericObject {
   public:
    using Id = std::uint64_t;
    using Map = std::unordered_map<Id, std::unique_ptr<RenderSystemGenericObject>>;

    RenderSystemGenericObject();
    ~RenderSystemGenericObject() = default;

    RenderSystemGenericObject(const RenderSystemGenericObject&) = delete;
    RenderSystemGenericObject& operator=(const RenderSystemGenericObject&) = delete;
    RenderSystemGenericObject(RenderSystemGenericObject&&) = default;
    RenderSystemGenericObject& operator=(RenderSystemGenericObject&&) = default;

    std::shared_ptr<Model> model;
    vec3 rotation;
    vec3 translation;
    vec3 scale = { 1.f, 1.f, 1.f };

    mat4x4 model_matrix();
    mat4x4 normal_matrix();
    void draw(const vk::UniqueCommandBuffer& cmd);

    Id get_id() const { return this->id; }

   private:
    Id id;
};

}  // namespace aglea