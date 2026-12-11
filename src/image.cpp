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

#include <cstring>
#include <optional>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_format_traits.hpp>

namespace aglea {

Image::Image(const Device& device, vk::ImageType type, vk::Format format, vk::Extent3D extent,
             vk::ImageUsageFlags usage_flags, vk::MemoryPropertyFlags memory_property_flags)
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
        {}, *image, vk::ImageViewType(type), format, {},
        vk::ImageSubresourceRange(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1)));
}

Image::~Image() { unmap(); }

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

void Image::write_to_image(void* data, vk::DeviceSize size, vk::DeviceSize offset) {
    std::memcpy(static_cast<char*>(mapped.value()) + offset, data, size);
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
                                               const vk::UniqueSampler& sampler) {
    return vk::DescriptorImageInfo(*sampler, *view, layout);
}

template <typename A, typename B = A, typename C = A>
static inline constexpr C div_ceil(const A& a, const B& b) {
    return (a / b) + (a % b != 0);
}

vk::DeviceSize Image::get_image_size(vk::Format format, vk::Extent3D extent) {
    auto be = vk::blockExtent(format);
    return vk::DeviceSize(vk::blockSize(format)) * div_ceil(extent.width, be[0]) *
           div_ceil(extent.height, be[1]) * div_ceil(extent.depth, be[2]);
}

};  // namespace aglea