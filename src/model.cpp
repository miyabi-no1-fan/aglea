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
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include <vulkan/vulkan.hpp>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>
#pragma GCC diagnostic pop

#include "buffer.hpp"
#include "device.hpp"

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
    tinyobj::attrib_t attrib{};
    std::vector<tinyobj::shape_t> shapes{};
    std::vector<tinyobj::material_t> materials{};
    std::string warn{}, err{};

    if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, &obj_file)) {
        throw std::runtime_error(warn + err);
    }

    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;

    // TODO: use hash map
    std::map<Vertex, std::uint32_t> unique_vertices{};
    for (const auto& shape : shapes) {
        for (const auto& index : shape.mesh.indices) {
            Vertex vertex{};

            if (index.vertex_index >= 0) {
                vertex.position = {
                    attrib.vertices.at(3 * index.vertex_index + 0),
                    attrib.vertices.at(3 * index.vertex_index + 1),
                    attrib.vertices.at(3 * index.vertex_index + 2),
                };

                vertex.color = {
                    attrib.colors.at(3 * index.vertex_index + 0),
                    attrib.colors.at(3 * index.vertex_index + 1),
                    attrib.colors.at(3 * index.vertex_index + 2),
                };
            }

            if (index.normal_index >= 0) {
                vertex.normal = {
                    attrib.normals.at(3 * index.normal_index + 0),
                    attrib.normals.at(3 * index.normal_index + 1),
                    attrib.normals.at(3 * index.normal_index + 2),
                };
            }

            if (index.texcoord_index >= 0) {
                vertex.texcoord = {
                    attrib.texcoords.at(2 * index.texcoord_index + 0),
                    1.0f - attrib.texcoords.at(2 * index.texcoord_index + 1),
                };
            }

            if (unique_vertices.count(vertex) == 0) {
                unique_vertices.emplace(vertex, static_cast<std::uint32_t>(vertices.size()));
                vertices.push_back(vertex);
            }

            indices.push_back(unique_vertices.at(vertex));
        }
    }

    return std::make_shared<Model>(device, vertices, indices);
}

}  // namespace aglea