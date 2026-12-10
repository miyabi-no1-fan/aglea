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
#include <vector>
#include <vulkan/vulkan.hpp>

#include "buffer.hpp"
#include "descriptors.hpp"
#include "matrix.hpp"
#include "object.hpp"
#include "pipeline.hpp"
#include "renderer.hpp"

namespace aglea {

class RenderSystem {
    GraphicsPipeline pipeline;
    vk::UniquePipelineLayout pipeline_layout;
    GraphicsPipelineConfigInfo pipeline_config = GraphicsPipeline::default_config();
    DescriptorSetLayout descriptor_set_layout;

    std::vector<vk::UniqueDescriptorSet> descriptor_sets;
    std::vector<Buffer> uniform_buffers;

    struct UniformBuffer {
        mat4x4 projection_view = mat4x4::identity();

        // ignore w
        vec4 light_position = { 0.0f, 0.0f, 0.0f, 0.0f };

        // w is light intensity
        vec4 light_color = { 0.0f, 0.0f, 0.0f, 0.0f };
        vec4 light_ambient_color = { 0.0f, 0.0f, 0.0f, 0.0f };
    };

    UniformBuffer ubo;

   public:
    RenderSystem(const Device& device, const Renderer& renderer);

    RenderSystem(const RenderSystem&) = delete;
    RenderSystem& operator=(const Renderer&) = delete;
    RenderSystem(RenderSystem&&) noexcept = default;
    RenderSystem& operator=(RenderSystem&&) noexcept = default;

    void render(const Renderer& renderer, const Object::Map& objects);

    GraphicsPipelineConfigInfo& get_pipeline_config() { return pipeline_config; }
    void set_projection_view(mat4x4 projection_view) { ubo.projection_view = projection_view; }
    void set_light_position(vec3 light_position) { ubo.light_position = light_position; }
    void set_light_color(vec4 light_color) { ubo.light_color = light_color; }
    void set_light_ambient_color(vec4 light_ambient_color) {
        ubo.light_ambient_color = light_ambient_color;
    }

   private:
    void create_uniform_buffers(const Device& device);
    void create_descriptors(const Device& device, const Renderer& renderer);
    void create_pipeline(const Device& device, const Renderer& renderer);
};

}  // namespace aglea