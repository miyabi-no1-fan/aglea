#pragma once
#include <cstdint>
#include <vector>
#include <vulkan/vulkan.hpp>

#include "object.hpp"

namespace aglea {

struct FrameInfo {
    const std::vector<vk::DescriptorSet>& descriptor_sets;
    const vk::UniqueCommandBuffer& command_buffer;
    std::uint32_t index;
    Object::Map& objects;
    float dt;
};

}  // namespace aglea