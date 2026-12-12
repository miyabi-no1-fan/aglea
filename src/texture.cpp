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
#include "texture.hpp"

#include <map>
#include <utility>
#include <vulkan/vulkan.hpp>

#include "descriptors.hpp"
#include "device.hpp"
#include "image.hpp"

namespace aglea {

Texture::Builder& Texture::Builder::add_binding(const Device& device, std::uint32_t binding,
                                                vk::ShaderStageFlags shader_stage_flags) {
    if (!sampler) {
        sampler = vk::UniqueSampler(
            device.get_logical_device()->createSamplerUnique(vk::SamplerCreateInfo(
                {}, vk::Filter::eLinear, vk::Filter::eLinear, vk::SamplerMipmapMode::eNearest,
                vk::SamplerAddressMode::eClampToEdge, vk::SamplerAddressMode::eClampToEdge,
                vk::SamplerAddressMode::eClampToEdge, 0, vk::False, 0, vk::False,
                vk::CompareOp::eNever, 0, 0, vk::BorderColor::eFloatOpaqueBlack, vk::False)));
    }

    descriptor_set_layout_builder.add_binding(
        binding, vk::DescriptorType::eCombinedImageSampler, shader_stage_flags,
        &*sampler);  // variable `sampler` must outlive `descriptor_set_layout_builder.build`

    for (auto& image : images) {
        image[binding] = {};
    }

    return *this;
}

Texture Texture::Builder::build(const Device& device, const DescriptorPool& pool) {
    Texture tex;
    tex.descriptor_set_layout = descriptor_set_layout_builder.build(device);
    tex.sampler = std::move(sampler);  // already outlive descriptor_set_layout_builder.build here
    for (auto& set : tex.descriptor_set) {
        set = pool.allocate_descriptor_set(tex.descriptor_set_layout.get_descriptor_set_layout());
    }
    tex.images = std::move(images);
    return tex;
}

void Texture::create_image(const Device& device, const std::uint32_t frame_index,
                           const std::map<std::uint32_t, CreateImageInfo>& create_image_infos) {
    for (const auto& [binding, info] : create_image_infos) {
        auto& image = images.at(frame_index).at(binding);
        {  // destroy old image before create a new one
            auto _ = std::move(image);
        }
        if (info.write_callback.has_value()) {
            image = Image::staging_image(device, info.type, info.format, info.extent,
                                         vk::ImageUsageFlagBits::eSampled | info.extra_usage_flags,
                                         info.memory_property_flags, info.image_layout,
                                         info.write_callback.value());
        } else {
            image = Image(device, info.type, info.format, info.extent,
                          vk::ImageUsageFlagBits::eSampled | info.extra_usage_flags,
                          info.memory_property_flags, info.image_layout);
        }
        descriptor_writer.at(frame_index)
            .write_image(binding, image.descriptor_info(info.image_layout));
    }
    descriptor_writer.at(frame_index)
        .overwrite(device, descriptor_set.at(frame_index), descriptor_set_layout);
}

const Image& Texture::get_image(std::uint32_t frame_index, std::uint32_t binding) const {
    return images.at(binding).at(frame_index);
}

const vk::UniqueDescriptorSet& Texture::get_descriptor_set(std::uint32_t frame_index) const {
    return descriptor_set.at(frame_index);
}

}  // namespace aglea
