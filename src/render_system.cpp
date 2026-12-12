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
#include "render_system.hpp"

#include <cassert>
#include <cstdint>
#include <span>
#include <vulkan/vulkan.hpp>

#include "device.hpp"
#include "matrix.hpp"
#include "pipeline.hpp"

namespace aglea {

struct PushConstant {
    mat4 model_matrix;
    mat4 normal_matrix;
};
static_assert(sizeof(PushConstant) <= 128,
              "The Vulkan spec only guaranteed 128 bytes of push constant");

RenderSystem::RenderSystem(const Device& device,
                           const std::vector<vk::DescriptorSetLayout>& descriptor_set_layouts,
                           const vk::UniqueRenderPass& render_pass,
                           std::span<const char> vertex_shader_code,
                           std::span<const char> fragment_shader_code,
                           GraphicsPipelineConfigInfo pipeline_config) {
    create_pipeline_layout(device, descriptor_set_layouts);
    create_pipeline(device, render_pass, vertex_shader_code, fragment_shader_code, pipeline_config);
}

void RenderSystem::render(const FrameInfo& frame) {
    const auto& cmd = frame.command_buffer;
    if (frame.objects.empty()) return;
    pipeline.bind(cmd);
    cmd->bindDescriptorSets(vk::PipelineBindPoint::eGraphics, *pipeline_layout, 0,
                            frame.descriptor_sets, {});
    for (auto&& [id, obj] : frame.objects) {
        PushConstant push_constant{
            .model_matrix = obj.model_matrix(),
            .normal_matrix = obj.normal_matrix(),
        };
        cmd->pushConstants(*pipeline_layout, vk::ShaderStageFlagBits::eAllGraphics, 0,
                           sizeof(push_constant), &push_constant);

        obj.model->bind(cmd);
        obj.model->draw(cmd);
    }
}

void RenderSystem::create_pipeline_layout(
    const Device& device, const std::vector<vk::DescriptorSetLayout>& descriptor_set_layouts) {
    vk::PushConstantRange push_constant_range(vk::ShaderStageFlagBits::eAllGraphics, 0,
                                              sizeof(PushConstant));

    pipeline_layout =
        device.get_logical_device()->createPipelineLayoutUnique(vk::PipelineLayoutCreateInfo(
            vk::PipelineLayoutCreateFlags(), descriptor_set_layouts, push_constant_range));
}

void RenderSystem::create_pipeline(const Device& device, const vk::UniqueRenderPass& render_pass,
                                   std::span<const char> vertex_shader_code,
                                   std::span<const char> fragment_shader_code,
                                   GraphicsPipelineConfigInfo pipeline_config) {
    assert(vertex_shader_code.size_bytes() % sizeof(std::uint32_t) == 0);
    assert(fragment_shader_code.size_bytes() % sizeof(std::uint32_t) == 0);
    pipeline =
        GraphicsPipeline(device, pipeline_layout, render_pass, 0,
                         std::span<const std::uint32_t>(
                             reinterpret_cast<const std::uint32_t*>(vertex_shader_code.data()),
                             vertex_shader_code.size_bytes() / sizeof(std::uint32_t)),
                         std::span<const std::uint32_t>(
                             reinterpret_cast<const std::uint32_t*>(fragment_shader_code.data()),
                             fragment_shader_code.size_bytes() / sizeof(std::uint32_t)),
                         pipeline_config);
}

}  // namespace aglea
