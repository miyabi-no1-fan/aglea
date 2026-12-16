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
#include <vector>
#include <vulkan/vulkan.hpp>

#include "window.hpp"

namespace aglea {

struct SwapChainSupportDetails {
    vk::SurfaceCapabilitiesKHR capabilities;
    std::vector<vk::SurfaceFormatKHR> formats;
    std::vector<vk::PresentModeKHR> present_modes;
};

class Device {
    #ifdef NDEBUG
    const std::vector<const char*> validation_layers = {};
    #else
    const std::vector<const char*> validation_layers = { "VK_LAYER_KHRONOS_validation" };
    #endif

    const std::vector<const char*> device_extensions = { vk::KHRSwapchainExtensionName };

    vk::ApplicationInfo app_info =
        vk::ApplicationInfo(nullptr, vk::makeApiVersion(0, 0, 0, 0), "aglea",
                            vk::makeApiVersion(0, 0, 0, 0), vk::ApiVersion10);
    vk::UniqueInstance instance;
    vk::UniquePhysicalDevice physical_device;
    vk::PhysicalDeviceProperties properties;
    std::uint32_t graphics_family_index;
    std::uint32_t present_family_index;
    vk::UniqueDevice logical_device;
    vk::UniqueQueue graphics_queue;
    vk::UniqueQueue present_queue;
    vk::UniqueCommandPool command_pool;
    vk::UniqueSurfaceKHR surface;

   public:
    Device(const Window& window);

    Device(const Device&) = delete;
    Device& operator=(const Device&) = delete;
    Device(Device&&) noexcept = delete;
    Device& operator=(Device&&) noexcept = delete;

    const vk::UniqueDevice& get_logical_device() const { return logical_device; }
    std::uint32_t get_graphics_family_index() const { return graphics_family_index; }
    std::uint32_t get_present_family_index() const { return present_family_index; }

    const vk::UniqueQueue& get_graphics_queue() const { return graphics_queue; }
    const vk::UniqueQueue& get_present_queue() const { return present_queue; }
    const vk::UniqueSurfaceKHR& get_surface() const { return surface; }

    SwapChainSupportDetails get_swap_chain_support() const {
        return query_swap_chain_support(*physical_device);
    }

    std::uint32_t find_memory_type(std::uint32_t typeFilter,
                                   vk::MemoryPropertyFlags properties) const;

    vk::Format find_depth_format() const;

    std::vector<vk::UniqueCommandBuffer> create_command_buffers(
        std::uint32_t count,
        vk::CommandBufferLevel level = vk::CommandBufferLevel::ePrimary) const {
        return logical_device->allocateCommandBuffersUnique(
            vk::CommandBufferAllocateInfo(*command_pool, level, count));
    }

    // void f(vk::UniqueCommandBuffer& cmd);
    template <typename F>
    void single_time_commands(F&& f) const {
        vk::UniqueCommandBuffer cmd =
            std::move(logical_device
                          ->allocateCommandBuffersUnique(vk::CommandBufferAllocateInfo(
                              *command_pool, vk::CommandBufferLevel::ePrimary, 1))
                          .at(0));

        cmd->begin(vk::CommandBufferBeginInfo(vk::CommandBufferUsageFlagBits::eOneTimeSubmit));
        (void)f(cmd);
        cmd->end();

        vk::UniqueFence fence = logical_device->createFenceUnique({});
        graphics_queue->submit(vk::SubmitInfo({}, {}, *cmd), *fence);
        if (logical_device->waitForFences(*fence, vk::True, UINT64_MAX) != vk::Result::eSuccess)
            throw std::runtime_error("logical_device->waitForFences failed.");
    }

   private:
    void create_instance();
    void create_surface(const Window& window);
    void pick_physical_device();
    void create_logical_device();
    void create_command_pool();

    struct QueueFamilyIndices {
        std::uint32_t graphics_family;
        std::uint32_t present_family;
        bool graphics_family_has_value = false;
        bool present_family_has_value = false;
        bool is_complete() { return graphics_family_has_value & present_family_has_value; }
    };

    bool is_device_suitable(const vk::PhysicalDevice& device);
    std::vector<const char*> get_required_extensions();
    QueueFamilyIndices find_queue_families(const vk::PhysicalDevice& device);
    bool check_device_extension_support(const vk::PhysicalDevice& device);
    SwapChainSupportDetails query_swap_chain_support(const vk::PhysicalDevice& device) const;
};

}  // namespace aglea
