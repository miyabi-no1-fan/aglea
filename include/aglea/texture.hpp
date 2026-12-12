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
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <utility>
#include <vulkan/vulkan.hpp>

#include "descriptors.hpp"
#include "device.hpp"
#include "image.hpp"
#include "swap_chain.hpp"

namespace aglea {

class Texture {
    DescriptorSetLayout descriptor_set_layout;
    std::array<vk::UniqueDescriptorSet, SwapChain::MAX_FRAMES_IN_FLIGHT> descriptor_set;
    std::array<DescriptorWriter, SwapChain::MAX_FRAMES_IN_FLIGHT> descriptor_writer;
    std::array<std::map<std::uint32_t, Image>, SwapChain::MAX_FRAMES_IN_FLIGHT> images;
    vk::UniqueSampler sampler;

   public:
    class Builder {
        std::array<std::map<std::uint32_t, Image>, SwapChain::MAX_FRAMES_IN_FLIGHT> images;
        DescriptorSetLayout::Builder descriptor_set_layout_builder;
        vk::UniqueSampler sampler;

       public:
        Builder& add_binding(const Device& device, std::uint32_t binding,
                             vk::ShaderStageFlags shader_stage_flags);
        Texture build(const Device& device, const DescriptorPool& pool);
    };

    Texture() = default;

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&&) noexcept = default;
    Texture& operator=(Texture&&) noexcept = default;

    const Image& get_image(std::uint32_t frame_index, std::uint32_t binding) const;
    const vk::UniqueDescriptorSet& get_descriptor_set(std::uint32_t frame_index) const;
    const vk::UniqueDescriptorSetLayout& get_descriptor_set_layout() const {
        return descriptor_set_layout.get_descriptor_set_layout();
    }

    struct CreateImageInfo {
        vk::ImageType type;
        vk::Format format;
        vk::Extent3D extent;
        std::optional<std::function<void(void* mapped_memory)>> write_callback;

        // by default, the image always have TransferDst and Sampled
        vk::ImageUsageFlags extra_usage_flags;
        vk::MemoryPropertyFlags memory_property_flags = vk::MemoryPropertyFlagBits::eDeviceLocal;
        vk::ImageLayout image_layout = vk::ImageLayout::eShaderReadOnlyOptimal;

        CreateImageInfo(
            vk::ImageType type_, vk::Format format_, vk::Extent3D extent_,
            std::optional<std::function<void(void* mapped_memory)>> write_callback_ = std::nullopt)
            : type(type_),
              format(format_),
              extent(extent_),
              write_callback(std::move(write_callback_)) {}

        CreateImageInfo& add_usage_flags(vk::ImageUsageFlags v) {
            extra_usage_flags |= v;
            return *this;
        }
        CreateImageInfo& set_memory_property_flags(vk::MemoryPropertyFlags v) {
            memory_property_flags = v;
            return *this;
        }
        CreateImageInfo& set_image_layout(vk::ImageLayout v) {
            image_layout = v;
            return *this;
        }
    };

    // create_infos[binding]
    void create_image(const Device& device, const std::uint32_t frame_index,
                      const std::map<std::uint32_t, CreateImageInfo>& create_infos);
};

}  // namespace aglea