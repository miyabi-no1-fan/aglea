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
#include "game.hpp"

namespace aglea {

Game::Game()
    : window(DEFAULT_WIDTH, DEFAULT_HEIGHT, GAME_NAME, 1.0 / static_cast<double>(DEFAULT_FPS)),
      renderer(window, GAME_ASPECT_RATIO) {}

void Game::play() {
    while (!window.should_close()) {
        window.poll_events();
        auto i = renderer.acquire_next_frame();
        renderer.record_command_buffer(i);
        renderer.submit_frame(i);
    }
}

}  // namespace aglea
