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

#include <cassert>
#include <cstddef>
#include <cstring>
#include <memory>
#include <utility>
#include <vulkan/vulkan.hpp>

#include "descriptors.hpp"
#include "device.hpp"
#include "image.hpp"
#include "swap_chain.hpp"

namespace aglea {

Texture::Builder& Texture::Builder::add_binding(const Device& device, std::uint32_t binding,
                                                const BuildInfo& info) {
    if (!sampler) {
        sampler = vk::UniqueSampler(
            device.get_logical_device()->createSamplerUnique(vk::SamplerCreateInfo(
                {}, vk::Filter::eLinear, vk::Filter::eLinear, vk::SamplerMipmapMode::eNearest,
                vk::SamplerAddressMode::eClampToEdge, vk::SamplerAddressMode::eClampToEdge,
                vk::SamplerAddressMode::eClampToEdge, 0, vk::False, 0, vk::False,
                vk::CompareOp::eNever, 0, 0, vk::BorderColor::eFloatOpaqueBlack, vk::False)));
    }

    std::vector<Image> image;
    image.reserve(SwapChain::MAX_FRAMES_IN_FLIGHT);
    for (std::size_t i = 0; i < SwapChain::MAX_FRAMES_IN_FLIGHT; i++) {
        image.emplace_back(Image::staging_image(
            device, info.type, info.format, info.extent,
            vk::ImageUsageFlagBits::eSampled | info.extra_usage_flags, info.memory_property_flags,
            info.image_layout, info.write_callback));
    }

    descriptor_set_layout_builder.add_binding(
        binding, vk::DescriptorType::eCombinedImageSampler, info.shader_stage_flags,
        &*sampler);  // variable `sampler` must outlive `descriptor_set_layout_builder.build`

    descriptor_writer.resize(SwapChain::MAX_FRAMES_IN_FLIGHT);
    for (std::size_t i = 0; i < SwapChain::MAX_FRAMES_IN_FLIGHT; i++) {
        descriptor_writer[i].write_image(binding, image[i].descriptor_info(info.image_layout));
    }

    images.emplace(binding, std::move(image));
    return *this;
}

std::shared_ptr<Texture> Texture::Builder::build(const Device& device, const DescriptorPool& pool) {
    auto tex = std::make_shared<Texture>();
    tex->images = std::move(images);
    tex->descriptor_set_layout = descriptor_set_layout_builder.build(device);
    tex->sampler = std::move(sampler);  // already outlive descriptor_set_layout_builder.build here
    tex->descriptor_set.reserve(SwapChain::MAX_FRAMES_IN_FLIGHT);
    for (std::size_t i = 0; i < SwapChain::MAX_FRAMES_IN_FLIGHT; i++) {
        tex->descriptor_set.emplace_back(
            descriptor_writer[i].build(device, pool, tex->descriptor_set_layout));
    }
    return tex;
}

const Image& Texture::get_image(std::uint32_t frame_index, std::uint32_t binding) const {
    assert(images.contains(binding));
    return images.find(binding)->second[frame_index];
}

const vk::DescriptorSet Texture::get_descriptor_set(std::uint32_t frame_index) const {
    return *descriptor_set[frame_index];
}

}  // namespace aglea
