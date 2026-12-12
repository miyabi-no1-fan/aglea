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
#include <functional>
#include <map>
#include <utility>
#include <vector>
#include <vulkan/vulkan.hpp>

#include "descriptors.hpp"
#include "device.hpp"
#include "image.hpp"

namespace aglea {

class Texture {
    DescriptorSetLayout descriptor_set_layout;
    std::vector<vk::UniqueDescriptorSet> descriptor_set;
    std::vector<DescriptorWriter> descriptor_writer;
    std::map<std::uint32_t, std::vector<Image>> images;
    vk::UniqueSampler sampler;

   public:
    class Builder {
       public:
        struct BuildInfo {
            vk::ImageType type;
            vk::Format format;
            vk::Extent3D extent;
            vk::ShaderStageFlags shader_stage_flags;
            std::function<void(void* mapped_memory)> write_callback;

            // by default, the image always have TransferDst and Sampled
            vk::ImageUsageFlags extra_usage_flags;
            vk::MemoryPropertyFlags memory_property_flags =
                vk::MemoryPropertyFlagBits::eDeviceLocal;
            vk::ImageLayout image_layout = vk::ImageLayout::eShaderReadOnlyOptimal;

            BuildInfo(vk::ImageType type_, vk::Format format_, vk::Extent3D extent_,
                      vk::ShaderStageFlags shader_stage_flags_,
                      std::function<void(void* mapped_memory)> write_callback_)
                : type(type_),
                  format(format_),
                  extent(extent_),
                  shader_stage_flags(shader_stage_flags_),
                  write_callback(std::move(write_callback_)) {}

            BuildInfo& add_usage_flags(vk::ImageUsageFlags v) {
                extra_usage_flags |= v;
                return *this;
            }
            BuildInfo& set_memory_property_flags(vk::MemoryPropertyFlags v) {
                memory_property_flags = v;
                return *this;
            }
            BuildInfo& set_image_layout(vk::ImageLayout v) {
                image_layout = v;
                return *this;
            }
        };

       private:
        std::map<std::uint32_t, std::vector<Image>> images;
        DescriptorSetLayout::Builder descriptor_set_layout_builder;
        std::vector<DescriptorWriter> descriptor_writer;
        vk::UniqueSampler sampler;

       public:
        Builder& add_binding(const Device& device, std::uint32_t binding, const BuildInfo& info);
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

    // info.shader_stage_flags will be ignore
    void recreate_image(const Device& device, std::uint32_t bindings,
                        const Builder::BuildInfo& infos) {
        recreate_image(device, std::vector{ bindings }, std::vector{ infos });
    }

    // info.shader_stage_flags will be ignore
    // binding.size() must equal to infos.size()
    void recreate_image(const Device& device, const std::vector<std::uint32_t>& bindings,
                        const std::vector<Builder::BuildInfo>& infos);
};

}  // namespace aglea