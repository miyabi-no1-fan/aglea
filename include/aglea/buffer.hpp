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
#include <optional>
#include <vulkan/vulkan.hpp>

#include "device.hpp"

namespace aglea {

class Buffer {
    const Device* device = nullptr;  // static lifetime
    std::optional<void*> mapped = std::nullopt;
    vk::UniqueBuffer buffer;
    vk::UniqueDeviceMemory memory;
    vk::DeviceSize buffer_size;
    std::uint32_t instance_count;
    vk::DeviceSize instance_size;
    vk::DeviceSize alignment_size;
    vk::BufferUsageFlags usage_flags;
    vk::MemoryPropertyFlags memory_property_flags;

   public:
    Buffer() = default;
    Buffer(const Device& device, vk::DeviceSize instance_size, std::uint32_t instance_count,
           vk::BufferUsageFlags usage_flags, vk::MemoryPropertyFlags memory_property_flags,
           vk::DeviceSize min_offset_alignment = 1);
    ~Buffer();

    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
    Buffer(Buffer&&) noexcept = default;
    Buffer& operator=(Buffer&&) noexcept = default;

    static Buffer staging_buffer(const Device& device, vk::DeviceSize instance_size,
                                 std::uint32_t instance_count, vk::BufferUsageFlags usage_flags,
                                 vk::MemoryPropertyFlags memory_property_flags,
                                 const std::function<void(void* mapped_memory)>& write_callback);

    void map(vk::DeviceSize size = vk::WholeSize, vk::DeviceSize offset = 0);
    void unmap();

    void write_to_buffer(const void* data, vk::DeviceSize size = vk::WholeSize,
                         vk::DeviceSize offset = 0);
    void flush(vk::DeviceSize size = vk::WholeSize, vk::DeviceSize offset = 0);
    vk::DescriptorBufferInfo descriptor_info(vk::DeviceSize size = vk::WholeSize,
                                             vk::DeviceSize offset = 0) const;
    void invalidate(vk::DeviceSize size = vk::WholeSize, vk::DeviceSize offset = 0);

    void write_to_index(const void* data, int index);
    void flush_index(int index);
    vk::DescriptorBufferInfo index_descriptor_info(int index) const;
    void invalidate_index(int index);

    const vk::UniqueBuffer& get_buffer() const { return buffer; }
    void* get_mapped_memory() const { return mapped.value(); }
    std::uint32_t get_instance_count() const { return instance_count; }
    vk::DeviceSize get_instance_size() const { return instance_size; }
    vk::DeviceSize get_alignment_size() const { return alignment_size; }
    vk::BufferUsageFlags get_usage_flags() const { return usage_flags; }
    vk::MemoryPropertyFlags get_memory_property_flags() const { return memory_property_flags; }
    vk::DeviceSize get_buffer_size() const { return buffer_size; }

   private:
    static vk::DeviceSize get_alignment(vk::DeviceSize instance_size,
                                        vk::DeviceSize min_offset_alignment);
};

};  // namespace aglea