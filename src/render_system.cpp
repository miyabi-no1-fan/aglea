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

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vulkan/vulkan.hpp>

#include "buffer.hpp"
#include "descriptors.hpp"
#include "object.hpp"
#include "swap_chain.hpp"

namespace aglea {

static constexpr std::uint8_t vertex_shader[] = {
#embed "../../shaders/dist/shader.vert.spv"
};
static constexpr std::uint8_t fragment_shader[] = {
#embed "../../shaders/dist/shader.frag.spv"
};
static_assert(sizeof(vertex_shader) % sizeof(std::uint32_t) == 0);
static_assert(sizeof(fragment_shader) % sizeof(std::uint32_t) == 0);

struct PushConstant {
    mat4x4 model_matrix;
    mat4x4 normal_matrix;
};
static_assert(sizeof(PushConstant) <= 128,
              "The Vulkan spec only guaranteed 128 bytes of push constant");

RenderSystem::RenderSystem(const Device& device, const Renderer& renderer) {
    create_uniform_buffers(device);
    create_descriptors(device, renderer);
    create_pipeline(device, renderer);
}

void RenderSystem::render(const Renderer& renderer, const Object::Map& objects) {
    auto frame_index = renderer.get_current_frame_index();
    *static_cast<UniformBuffer*>(uniform_buffers[frame_index].get_mapped_memory()) = ubo;

    if (objects.empty()) return;

    const auto& cmd = renderer.get_current_command_buffer();

    pipeline.bind(cmd);
    cmd->bindDescriptorSets(vk::PipelineBindPoint::eGraphics, *pipeline_layout, 0,
                            *descriptor_sets[frame_index], {});

    for (auto&& kv : objects) {
        auto&& obj = kv.second;

        PushConstant push_constant{
            .model_matrix = obj->model_matrix(),
            .normal_matrix = obj->normal_matrix(),
        };

        cmd->pushConstants(*pipeline_layout, vk::ShaderStageFlagBits::eAllGraphics, 0,
                           sizeof(push_constant), &push_constant);

        obj->draw(cmd);
    }
}

void RenderSystem::create_uniform_buffers(const Device& device) {
    uniform_buffers.clear();
    uniform_buffers.resize(SwapChain::MAX_FRAMES_IN_FLIGHT);
    for (auto&& uniform_buffer : uniform_buffers) {
        uniform_buffer = Buffer(
            device, sizeof(UniformBuffer), 1, vk::BufferUsageFlagBits::eUniformBuffer,
            vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent |
                vk::MemoryPropertyFlagBits::eHostCached);
        uniform_buffer.map();
        *static_cast<UniformBuffer*>(uniform_buffer.get_mapped_memory()) = ubo;
    }
}

void RenderSystem::create_descriptors(const Device& device, const Renderer& renderer) {
    descriptor_set_layout = DescriptorSetLayout::Builder()
                                .add_binding(0, vk::DescriptorType::eUniformBuffer,
                                             vk::ShaderStageFlagBits::eAllGraphics)
                                .build(device);

    descriptor_sets.clear();
    descriptor_sets.resize(SwapChain::MAX_FRAMES_IN_FLIGHT);
    for (std::size_t i = 0; i < SwapChain::MAX_FRAMES_IN_FLIGHT; i++) {
        descriptor_sets[i] =
            DescriptorWriter()
                .write_buffer(0, uniform_buffers[i].descriptor_info())
                .build(device, renderer.get_descriptor_pool(), descriptor_set_layout);
    }
}

void RenderSystem::create_pipeline(const Device& device, const Renderer& renderer) {
    vk::PushConstantRange push_constant_range(vk::ShaderStageFlagBits::eAllGraphics, 0,
                                              sizeof(PushConstant));

    pipeline_layout =
        device.get_logical_device()->createPipelineLayoutUnique(vk::PipelineLayoutCreateInfo(
            vk::PipelineLayoutCreateFlags(), *descriptor_set_layout.get_descriptor_set_layout(),
            push_constant_range));

    pipeline = GraphicsPipeline(
        device, pipeline_layout, renderer.get_swap_chain().get_render_pass(), 0,
        std::span<const std::uint32_t>(reinterpret_cast<const std::uint32_t*>(vertex_shader),
                                       sizeof(vertex_shader) / sizeof(std::uint32_t)),
        std::span<const std::uint32_t>(reinterpret_cast<const std::uint32_t*>(fragment_shader),
                                       sizeof(fragment_shader) / sizeof(std::uint32_t)),
        pipeline_config);
}

}  // namespace aglea
