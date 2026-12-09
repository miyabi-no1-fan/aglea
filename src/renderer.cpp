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
#include "renderer.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vulkan/vulkan.hpp>

#include "descriptors.hpp"
#include "swap_chain.hpp"
#include "window.hpp"

namespace aglea {

Renderer::Renderer(Window& window, float aspect_ratio)
    : window(window), device(window), aspect_ratio(aspect_ratio) {
    create_swap_chain();
    create_descriptor_pool();
    create_command_buffers();
}

Renderer::~Renderer() { device.logical_device->waitIdle(); }

void Renderer::create_swap_chain() {
    auto extent = window.get_extent();
    while (extent.width == 0 || extent.height == 0) {
        extent = window.get_extent();
        window.wait_events();
    }
    device.logical_device->waitIdle();

    std::unique_ptr<SwapChain> old_swap_chain = std::move(swap_chain);
    swap_chain = std::make_unique<SwapChain>(device, extent, old_swap_chain.get());
    if (old_swap_chain && !old_swap_chain->cmpeq_swap_formats(*swap_chain)) {
        create_descriptor_pool();
        create_command_buffers();
        for (auto* render_system : render_systems) {
            render_system->init();
        }
    }
    old_swap_chain = nullptr;
}

void Renderer::create_descriptor_pool() {
    descriptor_pool =
        DescriptorPool::Builder(device)
            .set_max_sets(SwapChain::MAX_FRAMES_IN_FLIGHT)
            .add_pool_size(vk::DescriptorType::eUniformBuffer, SwapChain::MAX_FRAMES_IN_FLIGHT)
            .build();
}

void Renderer::create_command_buffers() {
    command_buffers.resize(SwapChain::MAX_FRAMES_IN_FLIGHT);
    auto cmd = device.create_command_buffers(command_buffers.size());
    for (std::size_t i = 0; i < command_buffers.size(); i++) {
        command_buffers[i].first = false;
        command_buffers[i].second = std::move(cmd[i]);
    }
}

void Renderer::invalidate_command_buffers() {
    for (auto&& p : command_buffers) p.first = false;
}

std::uint32_t Renderer::acquire_next_frame() {
    try {
        std::uint32_t i = swap_chain->acquire_next_image();
        return i;
    } catch (const vk::OutOfDateKHRError&) {
        window.reset_window_resized_flag();
        create_swap_chain();
        invalidate_command_buffers();
        return acquire_next_frame();
    }
}

void Renderer::submit_frame(std::uint32_t i) {
    try {
        auto frame_index = swap_chain->current_frame_index();
        auto res = swap_chain->submit_command_buffer(command_buffers[frame_index].second, i);
        if (res == vk::Result::eSuboptimalKHR || window.was_window_resized()) {
            window.reset_window_resized_flag();
            create_swap_chain();
            invalidate_command_buffers();
        }
    } catch (const vk::OutOfDateKHRError&) {
        window.reset_window_resized_flag();
        create_swap_chain();
        invalidate_command_buffers();
    }
}

void Renderer::record_command_buffer(std::uint32_t image_index) {
    auto frame_index = swap_chain->current_frame_index();

    command_buffers[frame_index].first = false;  // disable pre-record command buffers
    if (!command_buffers[frame_index].first) {
        auto& cmd = command_buffers[frame_index].second;
        cmd->begin(vk::CommandBufferBeginInfo());

        for (auto* render_system : render_systems) {
            render_system->pre(cmd);
        }

        vk::ClearValue clear_values[2];
        clear_values[0].color = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 0.0f);
        clear_values[1].depthStencil = vk::ClearDepthStencilValue(1.0f, 0);

        cmd->beginRenderPass(
            vk::RenderPassBeginInfo(
                *swap_chain->get_render_pass(), *swap_chain->get_frame_buffer(image_index),
                vk::Rect2D({ 0, 0 }, swap_chain->get_swap_chain_extent()), clear_values),
            vk::SubpassContents::eInline);

        letterbox(cmd);

        for (auto* render_system : render_systems) {
            render_system->draw(cmd);
        }

        cmd->endRenderPass();
        cmd->end();
        command_buffers[frame_index].first = true;
    }
}

void Renderer::letterbox(const vk::UniqueCommandBuffer& cmd) const {
    const auto w = static_cast<float>(swap_chain->width());
    const auto h = static_cast<float>(swap_chain->height());

    const auto vpW = std::round(std::min(w, h * aspect_ratio));
    const auto vpH = std::round(std::min(h, w / aspect_ratio));
    const auto vpX = std::round((w - vpW) * 0.5f);
    const auto vpY = std::round((h - vpH) * 0.5f);

    const vk::Viewport viewport(vpX, vpY, vpW, vpH, 0.0f, 1.0f);
    const vk::Rect2D scissor(
        vk::Offset2D(static_cast<std::int32_t>(vpX), static_cast<std::int32_t>(vpY)),
        vk::Extent2D(static_cast<std::uint32_t>(vpW), static_cast<std::uint32_t>(vpH)));

    cmd->setViewport(0, viewport);
    cmd->setScissor(0, scissor);
}

}  // namespace aglea