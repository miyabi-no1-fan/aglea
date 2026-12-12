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
#include "descriptors.hpp"

#include <cassert>
#include <cstdint>
#include <utility>
#include <variant>
#include <vector>
#include <vulkan/vulkan.hpp>

namespace aglea {

// *************** Descriptor Set Layout Builder *********************

DescriptorSetLayout::Builder& DescriptorSetLayout::Builder::add_binding(
    std::uint32_t binding, vk::DescriptorType descriptor_type, vk::ShaderStageFlags stage_flags,
    const vk::Sampler* immutable_sampler) {
    assert(bindings.count(binding) == 0 && "Binding already in use");
    bindings.emplace(binding, vk::DescriptorSetLayoutBinding(binding, descriptor_type, 1,
                                                             stage_flags, immutable_sampler));
    return *this;
}

DescriptorSetLayout DescriptorSetLayout::Builder::build(const Device& device) const {
    return DescriptorSetLayout(device, bindings);
}

// *************** Descriptor Set Layout *********************

DescriptorSetLayout::DescriptorSetLayout(
    const Device& device,
    const std::unordered_map<std::uint32_t, vk::DescriptorSetLayoutBinding>& bindings)
    : bindings{ bindings } {
    std::vector<vk::DescriptorSetLayoutBinding> set_layout_bindings{};
    set_layout_bindings.reserve(bindings.bucket_count());
    for (auto&& kv : bindings) set_layout_bindings.push_back(kv.second);
    descriptor_set_layout = device.get_logical_device()->createDescriptorSetLayoutUnique(
        vk::DescriptorSetLayoutCreateInfo({}, set_layout_bindings));
}

// *************** Descriptor Pool Builder *********************

DescriptorPool::Builder& DescriptorPool::Builder::add_pool_size(vk::DescriptorType descriptor_type,
                                                                std::uint32_t count) {
    pool_sizes.push_back({ descriptor_type, count });
    return *this;
}

DescriptorPool::Builder& DescriptorPool::Builder::set_pool_flags(
    vk::DescriptorPoolCreateFlags flags) {
    pool_flags = flags;
    return *this;
}
DescriptorPool::Builder& DescriptorPool::Builder::set_max_sets(std::uint32_t count) {
    max_sets = count;
    return *this;
}

DescriptorPool DescriptorPool::Builder::build(const Device& device) const {
    return DescriptorPool(device, max_sets, pool_flags, pool_sizes);
}

// *************** Descriptor Pool *********************

DescriptorPool::DescriptorPool(const Device& device, std::uint32_t max_sets,
                               vk::DescriptorPoolCreateFlags pool_flags,
                               const std::vector<vk::DescriptorPoolSize>& pool_sizes)
    : device(&device) {
    descriptor_pool =
        device.get_logical_device()->createDescriptorPoolUnique(vk::DescriptorPoolCreateInfo(
            pool_flags | vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet, max_sets,
            static_cast<std::uint32_t>(pool_sizes.size()), pool_sizes.data()));
}

vk::UniqueDescriptorSet DescriptorPool::allocate_descriptor_set(
    const vk::UniqueDescriptorSetLayout& descriptor_set_layout) const {
    return std::move(device->get_logical_device()
                         ->allocateDescriptorSetsUnique(vk::DescriptorSetAllocateInfo(
                             *descriptor_pool, *descriptor_set_layout))
                         .at(0));
}

void DescriptorPool::free_descriptor_set(const std::vector<vk::DescriptorSet>& descriptors) const {
    device->get_logical_device()->freeDescriptorSets(*descriptor_pool, descriptors);
}

void DescriptorPool::reset_pool() const {
    device->get_logical_device()->resetDescriptorPool(*descriptor_pool);
}

// *************** Descriptor Writer *********************

DescriptorWriter& DescriptorWriter::write_buffer(std::uint32_t binding,
                                                 vk::DescriptorBufferInfo buffer_info,
                                                 std::optional<vk::BufferView> buffer_view) {
    // assert(set_layout.bindings.count(binding) == 1 && "Layout does not contain specified
    // binding"); assert(set_layout.bindings.find(binding)->second.descriptorCount == 1 &&
    //        "Binding single descriptor info, but binding expects multiple");
    write_infos.insert_or_assign(binding, std::pair(buffer_info, buffer_view));
    return *this;
}

DescriptorWriter& DescriptorWriter::write_image(std::uint32_t binding,
                                                vk::DescriptorImageInfo image_info) {
    // assert(set_layout.bindings.count(binding) == 1 && "Layout does not contain specified
    // binding"); assert(set_layout.bindings.find(binding)->second.descriptorCount == 1 &&
    //        "Binding single descriptor info, but binding expects multiple");
    write_infos.insert_or_assign(binding, image_info);
    return *this;
}

vk::UniqueDescriptorSet DescriptorWriter::build(const Device& device, const DescriptorPool& pool,
                                                const DescriptorSetLayout& set_layout) const {
    vk::UniqueDescriptorSet set =
        pool.allocate_descriptor_set(set_layout.get_descriptor_set_layout());
    overwrite(device, set, set_layout);
    return set;
}

void DescriptorWriter::overwrite(const Device& device, const vk::UniqueDescriptorSet& set,
                                 const DescriptorSetLayout& set_layout) const {
    std::vector<vk::WriteDescriptorSet> writes;
    for (auto&& [binding, descriptor_info] : write_infos) {
        if (auto* bufferInfo = std::get_if<0>(&descriptor_info)) {
            const vk::BufferView* buffer_view =
                (bufferInfo->second) ? (&*bufferInfo->second) : nullptr;
            writes.push_back(vk::WriteDescriptorSet(*set, binding, {}, 1,
                                                    set_layout.bindings.at(binding).descriptorType,
                                                    nullptr, &bufferInfo->first, buffer_view));
        } else if (auto* imageInfo = std::get_if<1>(&descriptor_info)) {
            writes.push_back(vk::WriteDescriptorSet(*set, binding, {}, 1,
                                                    set_layout.bindings.at(binding).descriptorType,
                                                    imageInfo, nullptr, nullptr));
        }
    }
    device.get_logical_device()->updateDescriptorSets(writes, {});
}

};  // namespace aglea