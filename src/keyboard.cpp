#include "keyboard.h"


static const SDL_Scancode KEY_MAP[16] = {
	SDL_SCANCODE_X, SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3,
	SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E, SDL_SCANCODE_A,
	SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_Z, SDL_SCANCODE_C,
	SDL_SCANCODE_4, SDL_SCANCODE_R, SDL_SCANCODE_F, SDL_SCANCODE_V
};

static bool held[16] = {};

void keyboard_handle_event(const SDL_Event& e) {
	if (e.type != SDL_EVENT_KEY_DOWN && e.type != SDL_EVENT_KEY_UP)
		return;
	for (int k = 0; k < 16; ++k) {
		if (KEY_MAP[k] == e.key.scancode) {
			held[k] = (e.type == SDL_EVENT_KEY_DOWN);
			return;
		}
	}
}

bool is_key_pressed(uint8_t key) { return held[key & 0x0F]; }

static bool keys_pressed[16] = { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 };
uint8_t key_up() 
{
	for (uint8_t i = 0; i < 16; ++i) {
		if (!is_key_pressed(i)) {
			if (keys_pressed[i]) { // key not down now but was
				for (uint8_t j = 0; j < 16; ++j) keys_pressed[j] = false;
				return i;
			}
		}
		else {
			keys_pressed[i] = true;
		}
	}

	return 0xFF; // No key up
}