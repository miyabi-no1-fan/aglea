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

#include "descriptors.hpp"
#include "device.hpp"
#include "swap_chain.hpp"
#include "window.hpp"

namespace aglea {

class Renderer {
    Window* window = nullptr;  // static lifetime
    Device* device = nullptr;  // static lifetime
    SwapChain swap_chain;
    std::vector<vk::UniqueCommandBuffer> command_buffers;
    DescriptorPool descriptor_pool;

    float _aspect_ratio = 1.0f;

    std::optional<std::uint32_t> current_image_index;

   public:
    Renderer() = default;
    Renderer(Window& window, Device& device, float aspect_ratio = 1.0f);
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer(Renderer&&) = default;
    Renderer& operator=(Renderer&&) = default;

    const SwapChain& get_swap_chain() const { return swap_chain; }
    const DescriptorPool& get_descriptor_pool() const { return descriptor_pool; }
    float& aspect_ratio() { return _aspect_ratio; }
    const float& aspect_ratio() const { return _aspect_ratio; }
    const vk::UniqueCommandBuffer& get_current_command_buffer() const;
    std::uint32_t get_current_frame_index() const;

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
    void create_descriptor_pool();
    void letterbox(const vk::UniqueCommandBuffer& cmd) const;
};

}  // namespace aglea
