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
#include "model.hpp"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <istream>
#include <memory>
#include <optional>
#include <rapidobj/rapidobj.hpp>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include <vulkan/vulkan.hpp>

#include "buffer.hpp"
#include "device.hpp"

// https://stackoverflow.com/a/57595105
template <typename T, typename... Rest>
void hashCombine(std::size_t& seed, const T& v, const Rest&... rest) {
    seed ^= std::hash<T>{}(v) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
    (hashCombine(seed, rest), ...);
};

namespace std {
template <>
struct hash<aglea::Model::Vertex> {
    size_t operator()(const aglea::Model::Vertex& v) const noexcept {
        size_t seed = 0;
        hashCombine(seed, v.position, v.color, v.normal, v.texcoord);
        return seed;
    }
};
}  // namespace std

namespace aglea {

Model::Model(const Device& device, const std::vector<Vertex>& vertices) {
    create_vertex_buffers(device, vertices);
}

Model::Model(const Device& device, const std::vector<Vertex>& vertices,
             const std::vector<std::uint32_t>& indices) {
    create_vertex_buffers(device, vertices);
    create_index_buffers(device, indices);
}

void Model::create_vertex_buffers(const Device& device, const std::vector<Vertex>& vertices) {
    assert(vertices.size() >= 3 && "Vertex count must be at least 3");

    vertex_buffer = Buffer::staging_buffer(
        device, sizeof(vertices.at(0)), vertices.size(), vk::BufferUsageFlagBits::eVertexBuffer,
        vk::MemoryPropertyFlagBits::eDeviceLocal, [&vertices](void* mapped) {
            std::memcpy(mapped, vertices.data(), vertices.size() * sizeof(vertices.at(0)));
        });
}

void Model::create_index_buffers(const Device& device, const std::vector<std::uint32_t>& indices) {
    if (indices.empty()) {
        index_buffer = std::nullopt;
        return;
    }

    index_buffer = Buffer::staging_buffer(
        device, sizeof(indices.at(0)), indices.size(), vk::BufferUsageFlagBits::eIndexBuffer,
        vk::MemoryPropertyFlagBits::eDeviceLocal, [&indices](void* mapped) {
            std::memcpy(mapped, indices.data(), indices.size() * sizeof(indices.at(0)));
        });
}

void Model::draw(const vk::UniqueCommandBuffer& cmd) const {
    if (index_buffer) cmd->drawIndexed(index_buffer->get_instance_count(), 1, 0, 0, 0);
    else cmd->draw(vertex_buffer.get_instance_count(), 1, 0, 0);
}

void Model::bind(const vk::UniqueCommandBuffer& cmd) const {
    cmd->bindVertexBuffers(0, *vertex_buffer.get_buffer(), { 0 });
    if (index_buffer) cmd->bindIndexBuffer(*index_buffer->get_buffer(), 0, vk::IndexType::eUint32);
}

std::vector<vk::VertexInputBindingDescription> Model::Vertex::get_binding_descriptions() {
    std::vector<vk::VertexInputBindingDescription> binding_descriptions(1);
    binding_descriptions.at(0) =
        vk::VertexInputBindingDescription(0, sizeof(Vertex), vk::VertexInputRate::eVertex);
    return binding_descriptions;
}

std::vector<vk::VertexInputAttributeDescription> Model::Vertex::get_attribute_descriptions() {
    return {
        // location, binding, format, offset
        { 0, 0, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, position) },
        { 1, 0, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, color) },
        { 2, 0, vk::Format::eR32G32B32Sfloat, offsetof(Vertex, normal) },
        { 3, 0, vk::Format::eR32G32Sfloat, offsetof(Vertex, texcoord) },
    };
}

std::shared_ptr<Model> Model::create_model_from_file(const Device& device, std::istream& obj_file) {
    auto res = rapidobj::ParseStream(obj_file);
    if (res.error) {
        throw std::runtime_error("Parse .obj error: " + res.error.code.message() +
                                 ", line: " + res.error.line +
                                 ", at line number: " + std::to_string(res.error.line_num));
    }

    if (!rapidobj::Triangulate(res)) {
        throw std::runtime_error("Failed to triangulate object");
    }

    const auto& attrib = res.attributes;
    const auto& shapes = res.shapes;
    // auto& materials = res.materials;

    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    std::unordered_map<Vertex, std::uint32_t> unique_vertices;

    for (const auto& shape : shapes) {
        for (const auto& index : shape.mesh.indices) {
            Vertex vertex{};

            if (!attrib.positions.empty() && index.position_index >= 0) {
                vertex.position = {
                    attrib.positions[3 * index.position_index + 0],
                    attrib.positions[3 * index.position_index + 1],
                    attrib.positions[3 * index.position_index + 2],
                };
            }

            if (!attrib.colors.empty() && index.position_index >= 0) {
                vertex.color = {
                    attrib.colors[3 * index.position_index + 0],
                    attrib.colors[3 * index.position_index + 1],
                    attrib.colors[3 * index.position_index + 2],
                };
            }

            if (!attrib.normals.empty() && index.normal_index >= 0) {
                vertex.normal = {
                    attrib.normals[3 * index.normal_index + 0],
                    attrib.normals[3 * index.normal_index + 1],
                    attrib.normals[3 * index.normal_index + 2],
                };
            }

            if (!attrib.texcoords.empty() && index.texcoord_index >= 0) {
                vertex.texcoord = {
                    attrib.texcoords[2 * index.texcoord_index + 0],
                    1.0f - attrib.texcoords[2 * index.texcoord_index + 1],
                };
            }

            auto [it, inserted] = unique_vertices.try_emplace(
                std::move(vertex), static_cast<std::uint32_t>(vertices.size()));

            if (inserted) vertices.push_back(it->first);
            indices.push_back(it->second);
        }
    }

    return std::make_shared<Model>(device, vertices, indices);
}

}  // namespace aglea