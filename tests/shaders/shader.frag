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
#version 450

layout(location = 0) out vec4 out_color;

layout(location = 0) in vec3 color;
layout(location = 1) in vec3 position;
layout(location = 2) in vec3 normal;
layout(location = 3) in vec3 texcoord;

layout(set = 0, binding = 0, std140, row_major) uniform UniformBuffer {
    mat4 projection_view;
    vec4 light_position;
    vec4 light_color;
    vec4 ambient_light_color;
};

layout(set = 1, binding = 0) uniform sampler2D tex;

layout(push_constant, std140, row_major) uniform PushConstant {
    mat4 model_matrix;
    mat4 normal_matrix;
};

void main() {
    vec3 light_direction = vec3(light_position) - position;
    float attenuation = 1.0 / dot(light_direction, light_direction);  // 1.0 / distance_to_light^2
    float diffuse_lighting = max(dot(normalize(normal), normalize(light_direction)), 0.0);

    vec3 ambient = ambient_light_color.xyz * ambient_light_color.w;
    vec3 light = light_color.xyz * light_color.w * diffuse_lighting * attenuation;

    out_color = vec4((ambient + light) * vec3(texture(tex, vec2(texcoord))), 1.0);
}
