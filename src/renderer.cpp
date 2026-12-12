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
#include "renderer.hpp"

#include <cassert>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <utility>
#include <vulkan/vulkan.hpp>

#include "device.hpp"
#include "swap_chain.hpp"
#include "window.hpp"

namespace aglea {

Renderer::Renderer(Window& window, Device& device) : window(&window), device(&device) {
    create_swap_chain();
    create_command_buffers();
}

Renderer::~Renderer() { device->get_logical_device()->waitIdle(); }

void Renderer::create_swap_chain() { swap_chain = SwapChain(*device, window->get_extent()); }

void Renderer::create_command_buffers() {
    command_buffers = device->create_command_buffers(SwapChain::MAX_FRAMES_IN_FLIGHT);
}

void Renderer::recreate_swap_chain() {
    auto extent = window->get_extent();
    while (extent.width == 0 || extent.height == 0) {
        extent = window->get_extent();
        window->wait_events();
    }
    device->get_logical_device()->waitIdle();

    SwapChain old_swap_chain = std::move(swap_chain);
    swap_chain = SwapChain(*device, extent, &old_swap_chain);
    if (!old_swap_chain.cmpeq_swap_formats(swap_chain)) {
        // create_descriptor_pool();
        // create_command_buffers();
        throw std::runtime_error("swap chain format has changed");
    }
}

void Renderer::acquire_next_frame() {
    assert(!current_image_index.has_value());
    while (!current_image_index.has_value()) {
        try {
            current_image_index = swap_chain.acquire_next_image();
        } catch (const vk::OutOfDateKHRError&) {
            window->reset_window_resized_flag();
            recreate_swap_chain();
        }
    }
}

void Renderer::submit_frame() {
    assert(current_image_index.has_value());
    try {
        auto res = swap_chain.submit_command_buffer(
            command_buffers.at(swap_chain.current_frame_index()), current_image_index.value());
        if (res == vk::Result::eSuboptimalKHR || window->was_window_resized()) {
            window->reset_window_resized_flag();
            recreate_swap_chain();
        }
    } catch (const vk::OutOfDateKHRError&) {
        window->reset_window_resized_flag();
        recreate_swap_chain();
    }
    current_image_index = std::nullopt;
}

const vk::UniqueCommandBuffer& Renderer::current_command_buffer() const {
    assert(current_image_index.has_value());
    return command_buffers.at(current_frame_index());
}

std::uint32_t Renderer::current_frame_index() const {
    assert(current_image_index.has_value());
    return swap_chain.current_frame_index();
}

void Renderer::begin_frame() {
    assert(!current_image_index.has_value());
    acquire_next_frame();
    current_command_buffer()->begin(vk::CommandBufferBeginInfo());
}

void Renderer::end_frame() {
    assert(current_image_index.has_value());
    current_command_buffer()->end();
    submit_frame();
}

void Renderer::begin_render_pass() {
    assert(current_image_index.has_value());

    vk::ClearValue clear_values[2];
    clear_values[0].color = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 0.0f);
    clear_values[1].depthStencil = vk::ClearDepthStencilValue(1.0f, 0);

    current_command_buffer()->beginRenderPass(
        vk::RenderPassBeginInfo(*swap_chain.get_render_pass(),
                                *swap_chain.get_frame_buffer(current_image_index.value()),
                                vk::Rect2D({ 0, 0 }, swap_chain.get_swap_chain_extent()),
                                clear_values),
        vk::SubpassContents::eInline);

    if (aspect_ratio.has_value()) {
        letterbox(current_command_buffer());
    } else {
        auto extent = swap_chain.get_swap_chain_extent();
        vk::Viewport viewport(0.0f, 0.0f, static_cast<float>(extent.width),
                              static_cast<float>(extent.height), 0.0f, 1.0f);
        vk::Rect2D scissor(vk::Offset2D(0, 0), extent);
        current_command_buffer()->setViewport(0, viewport);
        current_command_buffer()->setScissor(0, scissor);
    }
}

void Renderer::end_render_pass() {
    assert(current_image_index.has_value());
    current_command_buffer()->endRenderPass();
}

float Renderer::get_aspect_ratio() const {
    if (aspect_ratio.has_value()) return aspect_ratio.value();
    else return static_cast<float>(swap_chain.width()) / static_cast<float>(swap_chain.height());
}

void Renderer::letterbox(const vk::UniqueCommandBuffer& cmd) const {
    const auto w = static_cast<float>(swap_chain.width());
    const auto h = static_cast<float>(swap_chain.height());

    const auto vpW = std::round(std::min(w, h * aspect_ratio.value()));
    const auto vpH = std::round(std::min(h, w / aspect_ratio.value()));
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