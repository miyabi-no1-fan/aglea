/*
    snake_game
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
#include <cstdint>
#include <istream>
#include <memory>
#include <vector>

#include "buffer.hpp"
#include "context.hpp"
#include "matrix.hpp"

namespace aglea {

class Model {
    Context& ctx;
    std::unique_ptr<Buffer> vertex_buffer;
    std::unique_ptr<Buffer> index_buffer;

   public:
    struct Vertex {
        vec3 position;
        vec3 color;
        vec3 normal;
        vec2 texcoord;

        static std::vector<vk::VertexInputBindingDescription> get_binding_descriptions();
        static std::vector<vk::VertexInputAttributeDescription> get_attribute_descriptions();

        constexpr bool operator==(const Vertex& o) const {
            return position == o.position && color == o.color && normal == o.normal &&
                   texcoord == o.texcoord;
        }

        constexpr bool operator<(const Vertex& o) const {
            return position < o.position || color < o.color || normal < o.normal ||
                   texcoord < o.texcoord;
        }
    };

    struct Builder {
        std::vector<Vertex> vertices;
        std::vector<std::uint32_t> indices;

        void load_models(std::istream& obj_file);
    };

    Model(Context& ctx, const Builder& builder);
    ~Model();

    Model(const Model&) = delete;
    Model& operator=(const Model&) = delete;

    static std::unique_ptr<Model> create_model_from_file(Context& device, std::istream& obj_file);

    void bind(const vk::UniqueCommandBuffer& cmd);
    void draw(const vk::UniqueCommandBuffer& cmd);

   private:
    void create_vertex_buffers(const std::vector<Vertex>& vertices);
    void create_index_buffers(const std::vector<std::uint32_t>& indices);
};

}  // namespace aglea