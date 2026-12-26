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
#include <aglea.hpp>
#include <cstddef>
#include <memory>
#include <set>

static constexpr float GAME_ASPECT_RATIO = 16.0f / 9.0f;  // w / h
static constexpr std::size_t DEFAULT_WIDTH = 1280;
static constexpr std::size_t DEFAULT_HEIGHT = 720;
static constexpr std::size_t DEFAULT_FPS = 60;
static constexpr const char* GAME_NAME = "aglea";

class Game {
    aglea::Window window;
    aglea::Device device;
    aglea::Renderer renderer;
    aglea::DescriptorPool descriptor_pool;
    std::shared_ptr<aglea::Model> square_model;
    std::shared_ptr<aglea::Model> smooth_vase_model;
    std::shared_ptr<aglea::Model> floor_model;
    aglea::Texture test_texture;
    std::set<aglea::Object> objects;

   public:
    Game();
    void play();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
    Game(Game&&) noexcept = delete;
    Game& operator=(Game&&) noexcept = delete;

   private:
    void load_models();
    void load_textures();
    void load_objects();
};