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
#include <vector>
#include <vulkan/vulkan.hpp>

#include "buffer.hpp"
#include "descriptors.hpp"
#include "matrix.hpp"
#include "pipeline.hpp"
#include "render_system.hpp"
#include "renderer.hpp"
#include "simple_render_system/object.hpp"

namespace aglea {

class SimpleRenderSystem : public RenderSystem {
    Renderer& renderer;

    std::unique_ptr<GraphicsPipeline> pipeline;
    vk::UniquePipelineLayout pipeline_layout;
    GraphicsPipelineConfigInfo pipeline_config = GraphicsPipeline::default_config();
    std::unique_ptr<DescriptorSetLayout> descriptor_set_layout;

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
    // remember to call renderer.invalidate_command_buffers()
    SimpleRenderSystemObject::Map objects;

    SimpleRenderSystem(Renderer& renderer) : renderer(renderer) {}

    void init() override;
    void pre(const vk::UniqueCommandBuffer& cmd, std::uint32_t i) override;
    void draw(const vk::UniqueCommandBuffer& cmd, std::uint32_t i) override;
    void update(std::uint32_t i);

    GraphicsPipelineConfigInfo& get_pipeline_config() { return pipeline_config; }

    void set_projection_view(const mat4x4& projection_view) {
        ubo.projection_view = projection_view;
    }
    void set_light_position(const vec3& light_position) { ubo.light_position = light_position; }
    void set_light_color(const vec4& light_color) { ubo.light_color = light_color; }
    void set_light_ambient_color(const vec4& light_ambient_color) {
        ubo.light_ambient_color = light_ambient_color;
    }

   private:
    void create_uniform_buffers();
    void create_descriptors();
    void create_pipeline();
};

}  // namespace aglea