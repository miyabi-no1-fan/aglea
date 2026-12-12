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
#include "swap_chain.hpp"

#include <cassert>
#include <cstdint>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <vulkan/vulkan.hpp>

namespace aglea {

SwapChain::SwapChain(const Device& device, vk::Extent2D extent, const SwapChain* old_swap_chain)
    : device(&device), window_extent(extent) {
    assert(this != old_swap_chain && "recreate swap chain in place is UB");
    create_swap_chain(old_swap_chain);
    create_image_views();
    create_render_pass();
    create_depth_resources();
    create_framebuffers();
    create_sync_objects();
}

std::uint32_t SwapChain::acquire_next_image() {
    auto res = device->get_logical_device()->waitForFences(
        *in_flight_fences.at(current_frame), vk::True, std::numeric_limits<std::uint64_t>::max());
    if (res != vk::Result::eSuccess)
        throw std::runtime_error(
            "SwapChain::acquire_next_image: waitForFences failed. Vulkan Error code: " +
            std::to_string((int)res));

    return device->get_logical_device()
        ->acquireNextImageKHR(*swap_chain, std::numeric_limits<std::uint64_t>::max(),
                              *image_available_semaphores.at(current_frame), nullptr)
        .value;
}

vk::Result SwapChain::submit_command_buffer(const vk::UniqueCommandBuffer& buffer,
                                            std::uint32_t image_index) {
    if (images_in_flight.at(image_index)) {
        auto res = device->get_logical_device()->waitForFences(
            images_in_flight.at(image_index), vk::True, std::numeric_limits<std::uint64_t>::max());
        if (res != vk::Result::eSuccess)
            throw std::runtime_error(
                "SwapChain::submint_command_buffer: waitForFences failed. Vulkan Error code: " +
                std::to_string((int)res));
    }
    images_in_flight.at(image_index) = *in_flight_fences.at(current_frame);

    vk::PipelineStageFlags waitStages[] = { vk::PipelineStageFlagBits::eColorAttachmentOutput };

    device->get_logical_device()->resetFences(*in_flight_fences.at(current_frame));
    device->get_graphics_queue()->submit(
        vk::SubmitInfo(*image_available_semaphores.at(current_frame), waitStages, *buffer,
                       *render_finished_semaphores.at(image_index)),
        *in_flight_fences.at(current_frame));
    auto res = device->get_present_queue()->presentKHR(vk::PresentInfoKHR(
        *render_finished_semaphores.at(image_index), *swap_chain, image_index, {}));

    current_frame = (current_frame + 1) % MAX_FRAMES_IN_FLIGHT;

    return res;
}

void SwapChain::create_swap_chain(const SwapChain* old_swap_chain) {
    SwapChainSupportDetails swap_chain_support = device->get_swap_chain_support();

    vk::SurfaceFormatKHR surface_format = choose_swap_surface_format(swap_chain_support.formats);
    vk::PresentModeKHR present_mode = choose_swap_present_mode(swap_chain_support.present_modes);
    vk::Extent2D extent = choose_swap_extent(swap_chain_support.capabilities);

    std::uint32_t image_count = swap_chain_support.capabilities.minImageCount + 1;
    if (swap_chain_support.capabilities.maxImageCount > 0 &&
        image_count > swap_chain_support.capabilities.maxImageCount) {
        image_count = swap_chain_support.capabilities.maxImageCount;
    }

    vk::SwapchainCreateInfoKHR create_info({}, *device->get_surface(), image_count,
                                           surface_format.format, surface_format.colorSpace, extent,
                                           1, vk::ImageUsageFlagBits::eColorAttachment);

    if (device->get_graphics_family_index() != device->get_present_family_index()) {
        std::uint32_t queue_family_indices[] = { device->get_graphics_family_index(),
                                                 device->get_present_family_index() };
        create_info.setImageSharingMode(vk::SharingMode::eConcurrent);
        create_info.setQueueFamilyIndices(queue_family_indices);
    } else {
        create_info.setImageSharingMode(vk::SharingMode::eExclusive);
        create_info.setQueueFamilyIndices({});  // optional
    }

    create_info.setPreTransform(swap_chain_support.capabilities.currentTransform);
    create_info.setCompositeAlpha(vk::CompositeAlphaFlagBitsKHR::eOpaque);
    create_info.setPresentMode(present_mode);
    create_info.setClipped(vk::True);

    if (old_swap_chain) create_info.setOldSwapchain(*old_swap_chain->swap_chain);

    swap_chain = device->get_logical_device()->createSwapchainKHRUnique(create_info);

    swap_chain_images = device->get_logical_device()->getSwapchainImagesKHR(*swap_chain);

    swap_chain_image_format = surface_format.format;
    swap_chain_extent = extent;
}

void SwapChain::create_image_views() {
    swap_chain_image_views.resize(swap_chain_images.size());
    for (std::size_t i = 0; i < swap_chain_images.size(); i++) {
        swap_chain_image_views.at(i) =
            device->get_logical_device()->createImageViewUnique(vk::ImageViewCreateInfo(
                {}, swap_chain_images.at(i), vk::ImageViewType::e2D, swap_chain_image_format, {},
                vk::ImageSubresourceRange(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1)));
    }
}

void SwapChain::create_render_pass() {
    vk::AttachmentDescription depth_attachment(
        {}, device->find_depth_format(), vk::SampleCountFlagBits::e1, vk::AttachmentLoadOp::eClear,
        vk::AttachmentStoreOp::eDontCare, vk::AttachmentLoadOp::eDontCare,
        vk::AttachmentStoreOp::eDontCare, vk::ImageLayout::eUndefined,
        vk::ImageLayout::eDepthStencilAttachmentOptimal);

    vk::AttachmentReference depth_attachment_ref(1,
                                                 vk::ImageLayout::eDepthStencilAttachmentOptimal);

    vk::AttachmentDescription color_attachment(
        {}, get_swap_chain_image_format(), vk::SampleCountFlagBits::e1,
        vk::AttachmentLoadOp::eClear, vk::AttachmentStoreOp::eStore,
        vk::AttachmentLoadOp::eDontCare, vk::AttachmentStoreOp::eDontCare,
        vk::ImageLayout::eUndefined, vk::ImageLayout::ePresentSrcKHR);

    vk::AttachmentReference color_attachment_ref(0, vk::ImageLayout::eColorAttachmentOptimal);

    vk::SubpassDescription subpass({}, vk::PipelineBindPoint::eGraphics, {}, color_attachment_ref,
                                   {}, &depth_attachment_ref, {});

    vk::SubpassDependency dependency(vk::SubpassExternal, 0,
                                     vk::PipelineStageFlagBits::eColorAttachmentOutput |
                                         vk::PipelineStageFlagBits::eEarlyFragmentTests,
                                     vk::PipelineStageFlagBits::eColorAttachmentOutput |
                                         vk::PipelineStageFlagBits::eEarlyFragmentTests,
                                     vk::AccessFlagBits::eNone,
                                     vk::AccessFlagBits::eColorAttachmentWrite |
                                         vk::AccessFlagBits::eDepthStencilAttachmentWrite,
                                     {});

    vk::AttachmentDescription attachments[] = { color_attachment, depth_attachment };

    render_pass = device->get_logical_device()->createRenderPassUnique(
        vk::RenderPassCreateInfo({}, attachments, subpass, dependency));
}

void SwapChain::create_framebuffers() {
    frame_buffers.resize(image_count());
    for (size_t i = 0; i < image_count(); i++) {
        vk::ImageView attachments[] = { *swap_chain_image_views.at(i), *depth_image_views.at(i) };
        frame_buffers.at(i) = device->get_logical_device()->createFramebufferUnique(
            vk::FramebufferCreateInfo({}, *render_pass, attachments, width(), height(), 1));
    }
}

void SwapChain::create_depth_resources() {
    swap_chain_depth_format = device->find_depth_format();

    depth_images.resize(image_count());
    depth_image_memorys.resize(image_count());
    depth_image_views.resize(image_count());

    for (size_t i = 0; i < depth_images.size(); i++) {
        depth_images.at(i) = device->get_logical_device()->createImageUnique(vk::ImageCreateInfo(
            {}, vk::ImageType::e2D, swap_chain_depth_format, vk::Extent3D(width(), height(), 1), 1,
            1, vk::SampleCountFlagBits::e1, vk::ImageTiling::eOptimal,
            vk::ImageUsageFlagBits::eDepthStencilAttachment, vk::SharingMode::eExclusive, {},
            vk::ImageLayout::eUndefined));
        vk::MemoryRequirements mem_requirements =
            device->get_logical_device()->getImageMemoryRequirements(*depth_images.at(i));
        depth_image_memorys.at(i) =
            device->get_logical_device()->allocateMemoryUnique(vk::MemoryAllocateInfo(
                mem_requirements.size,
                device->find_memory_type(mem_requirements.memoryTypeBits,
                                         vk::MemoryPropertyFlagBits::eDeviceLocal)));
        device->get_logical_device()->bindImageMemory(*depth_images.at(i),
                                                      *depth_image_memorys.at(i), 0);
        depth_image_views.at(i) =
            device->get_logical_device()->createImageViewUnique(vk::ImageViewCreateInfo(
                {}, *depth_images.at(i), vk::ImageViewType::e2D, swap_chain_depth_format, {},
                vk::ImageSubresourceRange(vk::ImageAspectFlagBits::eDepth, 0, 1, 0, 1)));
    }
}

void SwapChain::create_sync_objects() {
    in_flight_fences.resize(MAX_FRAMES_IN_FLIGHT);
    image_available_semaphores.resize(MAX_FRAMES_IN_FLIGHT);
    render_finished_semaphores.resize(image_count());
    images_in_flight.resize(image_count());

    for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
        image_available_semaphores.at(i) =
            device->get_logical_device()->createSemaphoreUnique(vk::SemaphoreCreateInfo());
        in_flight_fences.at(i) = device->get_logical_device()->createFenceUnique(
            vk::FenceCreateInfo(vk::FenceCreateFlagBits::eSignaled));
    }
    for (size_t i = 0; i < image_count(); i++) {
        render_finished_semaphores.at(i) =
            device->get_logical_device()->createSemaphoreUnique(vk::SemaphoreCreateInfo());
        images_in_flight.at(i) = nullptr;
    }
}

vk::SurfaceFormatKHR SwapChain::choose_swap_surface_format(
    const std::vector<vk::SurfaceFormatKHR>& _available_formats) {
    std::set<vk::SurfaceFormatKHR> available_formats(_available_formats.begin(),
                                                     _available_formats.end());
    constexpr vk::SurfaceFormatKHR preffered_surface_formats[] = {
        { vk::Format::eB8G8R8Unorm, vk::ColorSpaceKHR::eSrgbNonlinear },
        { vk::Format::eR8G8B8Unorm, vk::ColorSpaceKHR::eSrgbNonlinear },
        { vk::Format::eB8G8R8A8Unorm, vk::ColorSpaceKHR::eSrgbNonlinear },
        { vk::Format::eR8G8B8A8Unorm, vk::ColorSpaceKHR::eSrgbNonlinear },
    };
    for (const auto& format : preffered_surface_formats)
        if (available_formats.contains(format)) return format;
    return _available_formats.at(0);
}

vk::PresentModeKHR SwapChain::choose_swap_present_mode(
    const std::vector<vk::PresentModeKHR>& available_present_modes) {
    for (const auto& present_mode : available_present_modes) {
        if (present_mode == vk::PresentModeKHR::eMailbox) {
            return present_mode;
        }
    }

    // for (const auto& present_mode : available_present_modes) {
    //     if (present_mode == vk::PresentModeKHR::eImmediate) {
    //         return present_mode;
    //     }
    // }

    // V-Sync
    return vk::PresentModeKHR::eFifo;
}

vk::Extent2D SwapChain::choose_swap_extent(const vk::SurfaceCapabilitiesKHR& capabilities) {
    if (capabilities.currentExtent.width != std::numeric_limits<std::uint32_t>::max()) {
        return capabilities.currentExtent;
    } else {
        vk::Extent2D actual_extent = window_extent;
        actual_extent.width =
            std::max(capabilities.minImageExtent.width,
                     std::min(capabilities.maxImageExtent.width, actual_extent.width));
        actual_extent.height =
            std::max(capabilities.minImageExtent.height,
                     std::min(capabilities.maxImageExtent.height, actual_extent.height));
        return actual_extent;
    }
}

}  // namespace aglea
