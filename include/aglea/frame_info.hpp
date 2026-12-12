#pragma once
#include <cstdint>
#include <vector>
#include <vulkan/vulkan.hpp>

#include "object.hpp"

namespace aglea {

struct FrameInfo {
    std::vector<vk::DescriptorSet> descriptor_sets;
    const vk::UniqueCommandBuffer& command_buffer;
    Object::Map& objects;
    std::uint32_t index;
};

}  // namespace aglea