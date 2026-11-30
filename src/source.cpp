#include <string>
#include <iomanip>
#include "menu.h"
#include "display.h"
#include "keyboard.h"
#include "emulator.h"
#include <SDL3/SDL_main.h>


int main(int argc, char* argv[]) {
	SDLDisplay display;
	Chip8 emulator(&display);
	bool ret = false;
	do {
		display.set_menu_mode();
		auto path = Menu::rom_picker(display.get_renderer());
		emulator.load(path);
		ret = emulator.emulator_loop();
	} while (ret);

	return 0;
}