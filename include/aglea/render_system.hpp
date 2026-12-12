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
#include <vector>
#include <vulkan/vulkan.hpp>

#include "device.hpp"
#include "frame_info.hpp"
#include "pipeline.hpp"

namespace aglea {

class RenderSystem {
    GraphicsPipeline pipeline;
    vk::UniquePipelineLayout pipeline_layout;

   public:
    RenderSystem() = default;
    RenderSystem(const Device& device,
                 const std::vector<vk::DescriptorSetLayout>& descriptor_set_layouts,
                 const vk::UniqueRenderPass& render_pass, std::span<const char> vertex_shader_code,
                 std::span<const char> fragment_shader_code,
                 GraphicsPipelineConfigInfo pipeline_config = GraphicsPipeline::default_config());

    RenderSystem(const RenderSystem&) = delete;
    RenderSystem& operator=(const RenderSystem&) = delete;
    RenderSystem(RenderSystem&&) noexcept = default;
    RenderSystem& operator=(RenderSystem&&) noexcept = default;

    void render(const FrameInfo& frame_info);

   private:
    void create_pipeline_layout(const Device& device,
                                const std::vector<vk::DescriptorSetLayout>& descriptor_set_layouts);
    void create_pipeline(
        const Device& device, const vk::UniqueRenderPass& render_pass,
        std::span<const char> vertex_shader_code, std::span<const char> fragment_shader_code,
        GraphicsPipelineConfigInfo pipeline_config = GraphicsPipeline::default_config());
};

}  // namespace aglea