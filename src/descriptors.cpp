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
#include <memory>
#include <mutex>
#include <ranges>
#include <span>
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

DescriptorPool DescriptorPool::Builder::build(const Device* device) const {
    return DescriptorPool(device, pool_sizes, max_sets, pool_flags);
}

// *************** Descriptor Pool *********************

DescriptorPool::DescriptorPool(const Device* device, std::vector<vk::DescriptorPoolSize> pool_sizes,
                               std::uint32_t max_sets, vk::DescriptorPoolCreateFlags pool_flags)
    : device(device),
      pool_sizes(pool_sizes),
      max_sets(max_sets),
      pool_flags(pool_flags),
      mutex(std::make_unique<std::mutex>()) {
    descriptor_pools.emplace_back(device->get_logical_device()->createDescriptorPoolUnique(
        vk::DescriptorPoolCreateInfo(pool_flags, max_sets, pool_sizes)));
}

std::vector<vk::UniqueDescriptorSet> DescriptorPool::allocate_descriptor_sets_unique(
    std::span<const vk::DescriptorSetLayout> descriptor_set_layouts) {
    if (descriptor_set_layouts.empty()) return {};

    // large-batch
    if (descriptor_set_layouts.size() >= max_sets) {
        std::vector<vk::UniqueDescriptorSet> sets;
        sets.reserve(descriptor_set_layouts.size());
        descriptor_pools.reserve(descriptor_pools.size() +
                                 descriptor_set_layouts.size() / max_sets);

        for (const auto& layouts : descriptor_set_layouts | std::ranges::views::chunk(max_sets)) {
            if (layouts.size() == max_sets) {
                // each chunk got its own pool
                auto new_pool = device->get_logical_device()->createDescriptorPoolUnique(
                    vk::DescriptorPoolCreateInfo(pool_flags, max_sets, pool_sizes));

                for (auto&& v : device->get_logical_device()->allocateDescriptorSetsUnique(
                         vk::DescriptorSetAllocateInfo(*new_pool, layouts))) {
                    sets.emplace_back(std::move(v));
                }

                descriptor_pools.insert(descriptor_pools.end() - 1, std::move(new_pool));
            } else {
                // remainder
                for (auto&& v : allocate_descriptor_sets_unique(layouts)) {
                    sets.emplace_back(std::move(v));
                }
            }
        }

        return sets;
    }

    vk::DescriptorSetAllocateInfo info({}, descriptor_set_layouts);

    // unique descriptor sets can be freed individually, so we have to try all pools
    for (const auto& pool : descriptor_pools | std::ranges::views::reverse) {
        info.descriptorPool = *pool;
        try {
            return device->get_logical_device()->allocateDescriptorSetsUnique(info);
        } catch (const vk::OutOfPoolMemoryError&) {
        } catch (const vk::FragmentedPoolError&) {
        }
    }

    if (descriptor_set_layouts.size() == 1) {
        auto new_pool = device->get_logical_device()->createDescriptorPoolUnique(
            vk::DescriptorPoolCreateInfo(pool_flags, max_sets, pool_sizes));
        info.descriptorPool = *new_pool;
        auto sets = device->get_logical_device()->allocateDescriptorSetsUnique(info);
        descriptor_pools.emplace_back(std::move(new_pool));
        return sets;
    }

    std::vector<vk::UniqueDescriptorSet> sets;
    sets.reserve(descriptor_set_layouts.size());
    for (const auto& layouts :
         descriptor_set_layouts |
             std::ranges::views::chunk((descriptor_set_layouts.size() + 1) / 2)) {
        for (auto&& v : allocate_descriptor_sets_unique(layouts)) {
            sets.emplace_back(std::move(v));
        }
    }
    return sets;
}

std::vector<vk::DescriptorSet> DescriptorPool::allocate_descriptor_sets(
    std::span<const vk::DescriptorSetLayout> descriptor_set_layouts) {
    std::lock_guard lock(*mutex);
    return allocate_descriptor_sets_locked(descriptor_set_layouts);
}

std::vector<vk::DescriptorSet> DescriptorPool::allocate_descriptor_sets_locked(
    std::span<const vk::DescriptorSetLayout> descriptor_set_layouts) {
    if (descriptor_set_layouts.empty()) return {};

    // large-batch
    if (descriptor_set_layouts.size() >= max_sets) {
        std::vector<vk::DescriptorSet> sets;
        sets.reserve(descriptor_set_layouts.size());
        descriptor_pools.reserve(descriptor_pools.size() +
                                 descriptor_set_layouts.size() / max_sets);

        for (const auto& layouts : descriptor_set_layouts | std::ranges::views::chunk(max_sets)) {
            if (layouts.size() == max_sets) {
                // each chunk got its own pool
                auto new_pool = device->get_logical_device()->createDescriptorPoolUnique(
                    vk::DescriptorPoolCreateInfo(pool_flags, max_sets, pool_sizes));

                sets.append_range(device->get_logical_device()->allocateDescriptorSets(
                    vk::DescriptorSetAllocateInfo(*new_pool, layouts)));

                descriptor_pools.insert(descriptor_pools.end() - 1, std::move(new_pool));
            } else {
                // remainder
                sets.append_range(allocate_descriptor_sets_locked(layouts));
            }
        }

        return sets;
    }

    vk::DescriptorSetAllocateInfo info({}, descriptor_set_layouts);

    try {
        info.descriptorPool = *descriptor_pools.back();
        return device->get_logical_device()->allocateDescriptorSets(info);
    } catch (const vk::OutOfPoolMemoryError&) {
    } catch (const vk::FragmentedPoolError&) {
    }

    if (descriptor_set_layouts.size() == 1) {
        auto new_pool = device->get_logical_device()->createDescriptorPoolUnique(
            vk::DescriptorPoolCreateInfo(pool_flags, max_sets, pool_sizes));
        info.descriptorPool = *new_pool;
        auto sets = device->get_logical_device()->allocateDescriptorSets(info);
        descriptor_pools.emplace_back(std::move(new_pool));
        return sets;
    }

    std::vector<vk::DescriptorSet> sets;
    sets.reserve(descriptor_set_layouts.size());
    for (const auto& layouts :
         descriptor_set_layouts |
             std::ranges::views::chunk((descriptor_set_layouts.size() + 1) / 2)) {
        sets.append_range(allocate_descriptor_sets_locked(layouts));
    }
    return sets;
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

void DescriptorWriter::overwrite(const Device& device, const DescriptorSetLayout& set_layout,
                                 vk::DescriptorSet set) const {
    std::vector<vk::WriteDescriptorSet> writes;
    for (auto&& [binding, descriptor_info] : write_infos) {
        if (auto* bufferInfo = std::get_if<0>(&descriptor_info)) {
            const vk::BufferView* buffer_view =
                (bufferInfo->second) ? (&*bufferInfo->second) : nullptr;
            writes.push_back(vk::WriteDescriptorSet(set, binding, {}, 1,
                                                    set_layout.bindings.at(binding).descriptorType,
                                                    nullptr, &bufferInfo->first, buffer_view));
        } else if (auto* imageInfo = std::get_if<1>(&descriptor_info)) {
            writes.push_back(vk::WriteDescriptorSet(set, binding, {}, 1,
                                                    set_layout.bindings.at(binding).descriptorType,
                                                    imageInfo, nullptr, nullptr));
        }
    }
    device.get_logical_device()->updateDescriptorSets(writes, {});
}
};  // namespace aglea