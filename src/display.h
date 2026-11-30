#pragma once
#include "emulator.h"
#include <SDL3/SDL.h>

class SDLDisplay {
public:
	SDLDisplay();
	~SDLDisplay();
	void set_menu_mode();
	void refresh_screen(const FrameBuffer& frame_buffer);
	SDL_Renderer* get_renderer() const;
	void set_emulator_mode();
private:
	SDL_Window* window = nullptr;
	SDL_Renderer* renderer = nullptr;

	SDL_Texture* screen = nullptr;
	void create_screen();
};