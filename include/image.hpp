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
#include <optional>
#include <vulkan/vulkan.hpp>

#include "buffer.hpp"
#include "device.hpp"

namespace aglea {

class Image {
    const Device* device = nullptr;  // static lifetime
    std::optional<void*> mapped = std::nullopt;
    vk::UniqueImage image;
    vk::UniqueImageView view;
    vk::UniqueDeviceMemory memory;
    vk::ImageType type;
    vk::Format format;
    vk::Extent3D extent;
    vk::ImageUsageFlags usage_flags;
    vk::MemoryPropertyFlags memory_property_flags;

   public:
    Image() = default;
    Image(const Device& device, vk::ImageType type, vk::Format format, vk::Extent3D extent,
          vk::ImageUsageFlags usage_flags, vk::MemoryPropertyFlags memory_property_flags);
    ~Image();

    Image(const Image&) = delete;
    Image& operator=(const Image&) = delete;
    Image(Image&&) noexcept = default;
    Image& operator=(Image&&) noexcept = default;

    void map(vk::DeviceSize size = vk::WholeSize, vk::DeviceSize offset = 0);
    void unmap();

    void write_to_image(void* data, vk::DeviceSize size, vk::DeviceSize offset);
    void flush(vk::DeviceSize size = vk::WholeSize, vk::DeviceSize offset = 0);
    vk::DescriptorImageInfo descriptor_info(vk::ImageLayout layout = {},
                                            const vk::UniqueSampler& sampler = {});
    void invalidate(vk::DeviceSize size = vk::WholeSize, vk::DeviceSize offset = 0);

    const vk::UniqueImage& get_image() const { return image; }
    const vk::UniqueImageView& get_image_view() const { return view; }
    void* get_mapped_memory() const { return mapped.value(); }

    vk::ImageType get_type() const { return type; }
    vk::Format get_format() const { return format; }
    vk::Extent3D get_extent() const { return extent; }
    vk::ImageUsageFlags get_usage_flags() const { return usage_flags; }
    vk::MemoryPropertyFlags get_memory_property_flags() const { return memory_property_flags; }

    // the tightly packed size of the image data
    static vk::DeviceSize get_image_size(vk::Format format, vk::Extent3D extent);
};

// F(void*)
template <typename F>
static Image staging_image(const Device& device, vk::ImageType type, vk::Format format,
                           vk::Extent3D extent, vk::ImageUsageFlags usage_flags,
                           vk::MemoryPropertyFlags memory_property_flags,
                           std::optional<vk::ImageLayout> layout, F&& f) {
    Buffer staged(
        device, 1, Image::get_image_size(format, extent), vk::BufferUsageFlagBits::eTransferSrc,
        vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
    staged.map();
    f(staged.get_mapped_memory());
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

};  // namespace aglea