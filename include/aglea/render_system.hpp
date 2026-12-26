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
#include <initializer_list>
#include <ranges>
#include <span>
#include <type_traits>
#include <vector>
#include <vulkan/vulkan.hpp>

#include "device.hpp"
#include "matrix.hpp"
#include "pipeline.hpp"

namespace aglea {

class RenderSystem {
    GraphicsPipeline pipeline;
    vk::UniquePipelineLayout pipeline_layout;

    struct PushConstant {
        mat4 model_matrix;
        mat4 normal_matrix;
    };
    static_assert(sizeof(PushConstant) <= 128,
                  "The Vulkan spec only guaranteed 128 bytes of push constant");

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

    auto render(const vk::UniqueCommandBuffer& command_buffer,
                const std::vector<vk::DescriptorSet>& descriptor_sets,
                std::ranges::range auto&& objects) {
        return render_impl(command_buffer, descriptor_sets, objects);
    }
    template <class T>
    auto render(const vk::UniqueCommandBuffer& command_buffer,
                const std::vector<vk::DescriptorSet>& descriptor_sets,
                std::initializer_list<T> objects) {
        return render_impl(command_buffer, descriptor_sets, objects);
    }

   private:
    void create_pipeline_layout(const Device& device,
                                const std::vector<vk::DescriptorSetLayout>& descriptor_set_layouts);
    void create_pipeline(
        const Device& device, const vk::UniqueRenderPass& render_pass,
        std::span<const char> vertex_shader_code, std::span<const char> fragment_shader_code,
        GraphicsPipelineConfigInfo pipeline_config = GraphicsPipeline::default_config());

    void render_impl(const vk::UniqueCommandBuffer& cmd,
                     const std::vector<vk::DescriptorSet>& descriptor_sets,
                     std::ranges::range auto&& objects) {
        pipeline.bind(cmd);
        cmd->bindDescriptorSets(vk::PipelineBindPoint::eGraphics, *pipeline_layout, 0,
                                descriptor_sets, {});
        for (const auto& v : objects) {
            const auto& obj = [&]() -> const auto& {
                if constexpr (std::is_pointer_v<std::remove_cvref_t<decltype(v)>>) return *v;
                else return v;
            }();

            PushConstant push_constant{
                .model_matrix = obj.model_matrix(),
                .normal_matrix = obj.normal_matrix(),
            };
            cmd->pushConstants(*pipeline_layout, vk::ShaderStageFlagBits::eAllGraphics, 0,
                               sizeof(push_constant), &push_constant);

            obj.bind(cmd);
            obj.draw(cmd);
        }
    }
};

}  // namespace aglea