#pragma once
#include <cstdint>
#include <SDL3/SDL.h>

void keyboard_handle_event(const SDL_Event& e);

bool is_key_pressed(uint8_t key);
uint8_t key_up();