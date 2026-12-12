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
#include "image.hpp"

#include <optional>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_format_traits.hpp>

#include "buffer.hpp"

namespace aglea {

Image::Image(const Device& device, vk::ImageType type, vk::Format format, vk::Extent3D extent,
             vk::ImageUsageFlags usage_flags, vk::MemoryPropertyFlags memory_property_flags,
             vk::ImageLayout layout)
    : device(&device),
      type(type),
      format(format),
      extent(extent),
      usage_flags(usage_flags),
      memory_property_flags(memory_property_flags) {
    auto family_index = device.get_graphics_family_index();

    image = device.get_logical_device()->createImageUnique(vk::ImageCreateInfo(
        {}, type, format, extent, 1, 1, vk::SampleCountFlagBits::e1, vk::ImageTiling::eOptimal,
        usage_flags, vk::SharingMode::eExclusive, family_index, vk::ImageLayout::eUndefined));

    vk::MemoryRequirements memRequirements =
        device.get_logical_device()->getImageMemoryRequirements(*image);

    memory = device.get_logical_device()->allocateMemoryUnique(vk::MemoryAllocateInfo(
        memRequirements.size,
        device.find_memory_type(memRequirements.memoryTypeBits, memory_property_flags)));

    device.get_logical_device()->bindImageMemory(*image, *memory, 0);

    view = device.get_logical_device()->createImageViewUnique(vk::ImageViewCreateInfo(
        {}, image.get(), vk::ImageViewType(type), format, {},
        vk::ImageSubresourceRange(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1)));

    if (layout != vk::ImageLayout::eUndefined) {
        device.single_time_commands([layout, fi = device.get_graphics_family_index(),
                                     img = image.get()](const vk::UniqueCommandBuffer& cmd) {
            vk::ImageMemoryBarrier barrier(
                vk::AccessFlagBits::eNone, vk::AccessFlagBits::eNone, vk::ImageLayout::eUndefined,
                layout, fi, fi, img,
                vk::ImageSubresourceRange(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1));
            cmd->pipelineBarrier(vk::PipelineStageFlagBits::eTopOfPipe,
                                 vk::PipelineStageFlagBits::eBottomOfPipe, {}, {}, {}, barrier);
        });
    }
}

Image::~Image() { unmap(); }

Image Image::staging_image(const Device& device, vk::ImageType type, vk::Format format,
                           vk::Extent3D extent, vk::ImageUsageFlags usage_flags,
                           vk::MemoryPropertyFlags memory_property_flags,
                           std::optional<vk::ImageLayout> layout,
                           const std::function<void(void* mapped_memory)>& write_callback) {
    Buffer staged(
        device, 1, Image::get_image_size(format, extent), vk::BufferUsageFlagBits::eTransferSrc,
        vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
    staged.map();
    write_callback(staged.get_mapped_memory());
    staged.unmap();
    Image image(device, type, format, extent, usage_flags | vk::ImageUsageFlagBits::eTransferDst,
                memory_property_flags);
    device.single_time_commands([&](vk::UniqueCommandBuffer& cmd) {
        vk::ImageMemoryBarrier image_before(
            vk::AccessFlagBits::eNone, vk::AccessFlagBits::eTransferWrite,
            vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal,
            device.get_graphics_family_index(), device.get_graphics_family_index(),
            *image.get_image(),
            vk::ImageSubresourceRange(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1));

        cmd->pipelineBarrier(vk::PipelineStageFlagBits::eTopOfPipe,
                             vk::PipelineStageFlagBits::eTransfer, {}, {}, {}, image_before);

        cmd->copyBufferToImage(
            *staged.get_buffer(), *image.get_image(), vk::ImageLayout::eTransferDstOptimal,
            vk::BufferImageCopy(
                0, 0, 0, vk::ImageSubresourceLayers(vk::ImageAspectFlagBits::eColor, 0, 0, 1),
                vk::Offset3D(0, 0, 0), image.get_extent()));

        if (layout.has_value()) {
            vk::ImageMemoryBarrier image_after(
                vk::AccessFlagBits::eTransferWrite, vk::AccessFlagBits::eNone,
                vk::ImageLayout::eTransferDstOptimal, layout.value(),
                device.get_graphics_family_index(), device.get_graphics_family_index(),
                *image.get_image(),
                vk::ImageSubresourceRange(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1));

            cmd->pipelineBarrier(vk::PipelineStageFlagBits::eTransfer,
                                 vk::PipelineStageFlagBits::eBottomOfPipe, {}, {}, {}, image_after);
        }
    });
    return image;
}

void Image::map(vk::DeviceSize size, vk::DeviceSize offset) {
    if (mapped.has_value()) return;
    mapped = static_cast<void*>(device->get_logical_device()->mapMemory(*memory, offset, size));
}

void Image::unmap() {
    if (mapped.has_value()) {
        device->get_logical_device()->unmapMemory(*memory);
        mapped = std::nullopt;
    }
}

/**
 * Flush a memory range of the image to make it visible to the device
 *
 * @note Only required for non-coherent memory
 */
void Image::flush(vk::DeviceSize size, vk::DeviceSize offset) {
    device->get_logical_device()->flushMappedMemoryRanges(
        vk::MappedMemoryRange(*memory, offset, size));
}

/**
 * Invalidate a memory range of the image to make it visible to the host
 *
 * @note Only required for non-coherent memory
 */
void Image::invalidate(vk::DeviceSize size, vk::DeviceSize offset) {
    device->get_logical_device()->invalidateMappedMemoryRanges(
        vk::MappedMemoryRange(*memory, offset, size));
}

/**
 * Create a image info descriptor
 */
vk::DescriptorImageInfo Image::descriptor_info(vk::ImageLayout layout,
                                               const vk::UniqueSampler& sampler) const {
    return vk::DescriptorImageInfo(*sampler, *view, layout);
}

template <typename A, typename B = A, typename C = A>
static inline constexpr C div_ceil(const A& a, const B& b) {
    return (a / b) + (a % b != 0);
}

vk::DeviceSize Image::get_image_size(vk::Format format, vk::Extent3D extent) {
    auto be = vk::blockExtent(format);
    return vk::DeviceSize(vk::blockSize(format)) * div_ceil(extent.width, be.at(0)) *
           div_ceil(extent.height, be.at(1)) * div_ceil(extent.depth, be.at(2));
}

};  // namespace aglea