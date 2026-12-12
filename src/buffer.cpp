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
#include "buffer.hpp"

#include <cstdint>
#include <cstring>
#include <functional>
#include <optional>
#include <vulkan/vulkan.hpp>

namespace aglea {

vk::DeviceSize Buffer::get_alignment(vk::DeviceSize instance_size,
                                     vk::DeviceSize min_offset_alignment) {
    if (min_offset_alignment > 0) {
        return (instance_size + min_offset_alignment - 1) & ~(min_offset_alignment - 1);
    }
    return instance_size;
}

Buffer::Buffer(const Device& device, vk::DeviceSize instance_size, std::uint32_t instance_count,
               vk::BufferUsageFlags usage_flags, vk::MemoryPropertyFlags memory_property_flags,
               vk::DeviceSize min_offset_alignment)
    : device{ &device },
      instance_count{ instance_count },
      instance_size{ instance_size },
      usage_flags{ usage_flags },
      memory_property_flags{ memory_property_flags } {
    alignment_size = get_alignment(instance_size, min_offset_alignment);
    buffer_size = alignment_size * instance_count;
    auto family_index = device.get_graphics_family_index();
    buffer = device.get_logical_device()->createBufferUnique(vk::BufferCreateInfo(
        {}, buffer_size, usage_flags, vk::SharingMode::eExclusive, 1, &family_index));
    vk::MemoryRequirements memRequirements =
        device.get_logical_device()->getBufferMemoryRequirements(*buffer);
    memory = device.get_logical_device()->allocateMemoryUnique(vk::MemoryAllocateInfo(
        memRequirements.size,
        device.find_memory_type(memRequirements.memoryTypeBits, memory_property_flags)));
    device.get_logical_device()->bindBufferMemory(*buffer, *memory, 0);
}

Buffer::~Buffer() { unmap(); }

Buffer Buffer::staging_buffer(const Device& device, vk::DeviceSize instance_size,
                              std::uint32_t instance_count, vk::BufferUsageFlags usage_flags,
                              vk::MemoryPropertyFlags memory_property_flags,
                              const std::function<void(void* mapped_memory)>& write_callback) {
    Buffer staged(
        device, instance_size, instance_count, vk::BufferUsageFlagBits::eTransferSrc,
        vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
    staged.map();
    write_callback(staged.get_mapped_memory());
    staged.unmap();
    Buffer buffer(device, instance_size, instance_count,
                  usage_flags | vk::BufferUsageFlagBits::eTransferDst, memory_property_flags);
    device.single_time_commands([&staged, &buffer](vk::UniqueCommandBuffer& cmd) {
        cmd->copyBuffer(*staged.get_buffer(), *buffer.get_buffer(),
                        vk::BufferCopy(0, 0, buffer.get_buffer_size()));
    });
    return buffer;
}

/**
 * Map a memory range of this buffer. If successful, mapped points to the specified buffer range.
 *
 * @param size (Optional) Size of the memory range to map. Pass vk::WholeSize to map the complete
 * buffer range.
 * @param offset (Optional) Byte offset from beginning
 */
void Buffer::map(vk::DeviceSize size, vk::DeviceSize offset) {
    if (mapped.has_value()) return;
    mapped = static_cast<void*>(device->get_logical_device()->mapMemory(*memory, offset, size));
}

void Buffer::unmap() {
    if (mapped.has_value()) {
        device->get_logical_device()->unmapMemory(*memory);
        mapped = std::nullopt;
    }
}

void Buffer::write_to_buffer(const void* data, vk::DeviceSize size, vk::DeviceSize offset) {
    if (size == vk::WholeSize) {
        memcpy(mapped.value(), data, buffer_size);
    } else {
        char* memOffset = static_cast<char*>(mapped.value());
        memOffset += offset;
        memcpy(memOffset, data, size);
    }
}

/**
 * Flush a memory range of the buffer to make it visible to the device
 *
 * @note Only required for non-coherent memory
 */
void Buffer::flush(vk::DeviceSize size, vk::DeviceSize offset) {
    device->get_logical_device()->flushMappedMemoryRanges(
        vk::MappedMemoryRange(*memory, offset, size));
}

/**
 * Invalidate a memory range of the buffer to make it visible to the host
 *
 * @note Only required for non-coherent memory
 */
void Buffer::invalidate(vk::DeviceSize size, vk::DeviceSize offset) {
    device->get_logical_device()->invalidateMappedMemoryRanges(
        vk::MappedMemoryRange(*memory, offset, size));
}

/**
 * Create a buffer info descriptor
 */
vk::DescriptorBufferInfo Buffer::descriptor_info(vk::DeviceSize size, vk::DeviceSize offset) const {
    return vk::DescriptorBufferInfo(*buffer, offset, size);
}

/**
 * Copies "instanceSize" bytes of data to the mapped buffer at an offset of index * alignmentSize
 */
void Buffer::write_to_index(const void* data, int index) {
    write_to_buffer(data, instance_size, index * alignment_size);
}

/**
 *  Flush the memory range at index * alignmentSize of the buffer to make it visible to the device
 */
void Buffer::flush_index(int index) { return flush(alignment_size, index * alignment_size); }

/**
 * Create a buffer info descriptor
 */
vk::DescriptorBufferInfo Buffer::index_descriptor_info(int index) const {
    return descriptor_info(alignment_size, index * alignment_size);
}

/**
 * Invalidate a memory range of the buffer to make it visible to the host
 *
 * @note Only required for non-coherent memory
 */
void Buffer::invalidate_index(int index) {
    return invalidate(alignment_size, index * alignment_size);
}

};  // namespace aglea