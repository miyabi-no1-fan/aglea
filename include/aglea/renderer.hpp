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
#include <optional>
#include <vector>
#include <vulkan/vulkan.hpp>

#include "device.hpp"
#include "swap_chain.hpp"
#include "window.hpp"

namespace aglea {

class Renderer {
    Window* window = nullptr;  // static lifetime
    Device* device = nullptr;  // static lifetime
    SwapChain swap_chain;
    std::vector<vk::UniqueCommandBuffer> command_buffers;

    std::optional<float> aspect_ratio = 1.0f;

    std::optional<std::uint32_t> current_image_index;

   public:
    Renderer() = default;
    Renderer(Window& window, Device& device);
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer(Renderer&&) = default;
    Renderer& operator=(Renderer&&) = default;

    const vk::UniqueRenderPass& render_pass() const { return swap_chain.get_render_pass(); }
    float get_aspect_ratio() const;
    void set_letterbox(std::optional<float> aspect_ratio) { this->aspect_ratio = aspect_ratio; }
    const vk::UniqueCommandBuffer& current_command_buffer() const;
    std::uint32_t current_frame_index() const;

    void begin_frame();
    void end_frame();
    void begin_render_pass();
    void end_render_pass();

   private:
    void acquire_next_frame();
    void submit_frame();
    void recreate_swap_chain();

    void create_swap_chain();
    void create_command_buffers();
    void letterbox(const vk::UniqueCommandBuffer& cmd) const;
};

}  // namespace aglea
