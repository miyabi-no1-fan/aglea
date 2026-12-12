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

    const vk::UniqueDescriptorSetLayout& get_descriptor_set_layout() const {
        return descriptor_set_layout;
    }

   private:
    friend class DescriptorWriter;
};

class DescriptorPool {
    const Device* device = nullptr;  // static lifetime
    vk::UniqueDescriptorPool descriptor_pool;

   public:
    class Builder {
        std::vector<vk::DescriptorPoolSize> pool_sizes;
        std::uint32_t max_sets = 1000;
        vk::DescriptorPoolCreateFlags pool_flags = {};

       public:
        Builder& add_pool_size(vk::DescriptorType descriptor_type, std::uint32_t count);
        Builder& set_pool_flags(vk::DescriptorPoolCreateFlags flags);
        Builder& set_max_sets(std::uint32_t count);
        DescriptorPool build(const Device& device) const;
    };

    DescriptorPool() = default;
    DescriptorPool(const Device& device, std::uint32_t max_sets,
                   vk::DescriptorPoolCreateFlags pool_flags,
                   const std::vector<vk::DescriptorPoolSize>& pool_sizes);

    DescriptorPool(const DescriptorPool&) = delete;
    DescriptorPool& operator=(const DescriptorPool&) = delete;
    DescriptorPool(DescriptorPool&&) noexcept = default;
    DescriptorPool& operator=(DescriptorPool&&) noexcept = default;

    vk::UniqueDescriptorSet allocate_descriptor_set(
        const vk::UniqueDescriptorSetLayout& descriptor_set_layout) const;
    void free_descriptor_set(const std::vector<vk::DescriptorSet>& descriptors) const;
    void reset_pool() const;

   private:
    friend class DescriptorWriter;
};

class DescriptorWriter {
    struct WriteInfo {
        std::uint32_t binding;
        std::variant<std::pair<vk::DescriptorBufferInfo, std::optional<vk::BufferView>>,
                     vk::DescriptorImageInfo>
            descriptor_info;
    };
    std::vector<WriteInfo> write_infos;

   public:
    DescriptorWriter& write_buffer(std::uint32_t binding, vk::DescriptorBufferInfo buffer_info,
                                   std::optional<vk::BufferView> buffer_view = {});
    DescriptorWriter& write_image(std::uint32_t binding, vk::DescriptorImageInfo image_info);
    vk::UniqueDescriptorSet build(const Device& device, const DescriptorPool& pool,
                                  const DescriptorSetLayout& set_layout) const;
    void overwrite(const Device& device, const vk::UniqueDescriptorSet& set,
                   const DescriptorSetLayout& set_layout) const;
};

};  // namespace aglea