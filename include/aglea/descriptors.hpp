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
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>
#include <vulkan/vulkan.hpp>

#include "device.hpp"

namespace aglea {

class DescriptorSetLayout {
    vk::UniqueDescriptorSetLayout descriptor_set_layout;
    std::unordered_map<std::uint32_t, vk::DescriptorSetLayoutBinding> bindings;

   public:
    class Builder {
        std::unordered_map<std::uint32_t, vk::DescriptorSetLayoutBinding> bindings;

       public:
        // if you use immutable_sampler,
        // the _pointer_ point to vk::Sampler must live until build() finished
        Builder& add_binding(std::uint32_t binding, vk::DescriptorType descriptor_type,
                             vk::ShaderStageFlags stage_flags,
                             const vk::Sampler* immutable_sampler = nullptr);
        DescriptorSetLayout build(const Device& device) const;
    };

    DescriptorSetLayout() = default;
    DescriptorSetLayout(
        const Device& device,
        const std::unordered_map<std::uint32_t, vk::DescriptorSetLayoutBinding>& bindings);

    DescriptorSetLayout(const DescriptorSetLayout&) = delete;
    DescriptorSetLayout& operator=(const DescriptorSetLayout&) = delete;
    DescriptorSetLayout(DescriptorSetLayout&&) noexcept = default;
    DescriptorSetLayout& operator=(DescriptorSetLayout&&) noexcept = default;

    vk::DescriptorSetLayout get() const noexcept { return descriptor_set_layout.get(); }
    vk::DescriptorSetLayout operator*() const noexcept { return get(); }

   private:
    friend class DescriptorWriter;
};

class DescriptorPool {
    const Device* device = nullptr;  // static lifetime

    std::vector<vk::UniqueDescriptorPool> descriptor_pools;

    std::vector<vk::DescriptorPoolSize> pool_sizes;
    std::uint32_t max_sets;
    vk::DescriptorPoolCreateFlags pool_flags;

    std::unique_ptr<std::mutex> mutex;

   public:
    class Builder {
        std::vector<vk::DescriptorPoolSize> pool_sizes;
        std::uint32_t max_sets = 1000;
        vk::DescriptorPoolCreateFlags pool_flags = {};

       public:
        Builder& add_pool_size(vk::DescriptorType descriptor_type, std::uint32_t count);
        Builder& set_max_sets(std::uint32_t count);
        Builder& set_pool_flags(vk::DescriptorPoolCreateFlags flags);
        DescriptorPool build(const Device* device) const;
    };

    DescriptorPool() = default;
    DescriptorPool(const Device* device, std::vector<vk::DescriptorPoolSize> pool_sizes,
                   std::uint32_t max_sets, vk::DescriptorPoolCreateFlags pool_flags);

    DescriptorPool(const DescriptorPool&) = delete;
    DescriptorPool& operator=(const DescriptorPool&) = delete;
    DescriptorPool(DescriptorPool&&) noexcept = default;
    DescriptorPool& operator=(DescriptorPool&&) noexcept = default;

    // Require vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet.
    // Is not thread-safe.
    // If you use allocate_descriptor_sets_unique,
    // do not use allocate_descriptor_sets.
    std::vector<vk::UniqueDescriptorSet> allocate_descriptor_sets_unique(
        std::span<const vk::DescriptorSetLayout> descriptor_set_layouts);

    // Descriptor sets lifetime will tied to this descriptor pool.
    // Is thread-safe.
    std::vector<vk::DescriptorSet> allocate_descriptor_sets(
        std::span<const vk::DescriptorSetLayout> descriptor_set_layouts);

   private:
    std::vector<vk::DescriptorSet> allocate_descriptor_sets_locked(
        std::span<const vk::DescriptorSetLayout> descriptor_set_layouts);
};

class DescriptorWriter {
    std::map<std::uint32_t,
             std::variant<std::pair<vk::DescriptorBufferInfo, std::optional<vk::BufferView>>,
                          vk::DescriptorImageInfo>>
        write_infos;

   public:
    DescriptorWriter& write_buffer(std::uint32_t binding, vk::DescriptorBufferInfo buffer_info,
                                   std::optional<vk::BufferView> buffer_view = {});
    DescriptorWriter& write_image(std::uint32_t binding, vk::DescriptorImageInfo image_info);
    // this take set_layout just for the binding
    // updateDescriptorSets does not depends on descriptor set layout
    void overwrite(const Device& device, const DescriptorSetLayout& set_layout,
                   vk::DescriptorSet set) const;
};

};  // namespace aglea