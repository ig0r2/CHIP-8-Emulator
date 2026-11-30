#include "display.h"

SDLDisplay::SDLDisplay()
{
	if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
		SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
		exit(1);
	}
	if (!SDL_CreateWindowAndRenderer("CHIP-8", 800, 600, SDL_WINDOW_RESIZABLE, &window, &renderer)) {
		SDL_Log("Couldn't create window and renderer: %s", SDL_GetError());
		exit(1);
	}
}

SDLDisplay::~SDLDisplay()
{
	SDL_DestroyTexture(screen);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
}

void SDLDisplay::set_menu_mode() {
	SDL_SetRenderLogicalPresentation(renderer, 800, 600, SDL_LOGICAL_PRESENTATION_LETTERBOX);
}

void SDLDisplay::set_emulator_mode() {
	create_screen();
	SDL_SetRenderLogicalPresentation(renderer, SCREEN_W, SCREEN_H, SDL_LOGICAL_PRESENTATION_LETTERBOX);
}

void SDLDisplay::create_screen()
{
	if (screen) return;
	screen = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 64, 32);
	if (!screen) {
		SDL_Log("Couldn't create screen texture: %s", SDL_GetError());
		exit(1);
	}
	SDL_SetTextureScaleMode(screen, SDL_SCALEMODE_NEAREST);
}

void SDLDisplay::refresh_screen(const FrameBuffer& frame_buffer)
{
	void* pixels;
	int pitch;

	if (SDL_LockTexture(screen, nullptr, &pixels, &pitch)) {
		for (unsigned y = 0; y < SCREEN_H; ++y) {
			uint32_t* row = (uint32_t*)((uint8_t*)pixels + y * pitch);

			for (int x = 0; x < SCREEN_W; x++) {
				// 0xAARRGGBB
				row[x] = frame_buffer(x, y) ? 0xFFFFFFFF : 0xFF000000;
			}
		}
		SDL_UnlockTexture(screen);
	}

	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderClear(renderer);
	SDL_RenderTexture(renderer, screen, nullptr, nullptr);
	SDL_RenderPresent(renderer);
}

SDL_Renderer* SDLDisplay::get_renderer() const
{
	return renderer;
}