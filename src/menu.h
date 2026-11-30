#pragma once

#include <filesystem>
#include <string>
#include <vector>
#include <SDL3/SDL.h>

class Menu {
	/*
	* Menu prints a list of directories and files in given dir.
	* It implements navigation for that dir:
	*   - Arrow Up/Down pick an item
	*   - Enter or Arrow Right selects an item
	*   - ESC or Arrow Left goes up a dir
	* If selected item is a dir, it instantiates new Menu instance for that dir
	* If selected item is a file, returns the path to it
	*/


public:
	enum MenuOptionType { DIR, FILE, MORE, EMPTY };
	struct MenuOptions {
		MenuOptionType type;
		bool selected;
		std::string name;
		std::filesystem::path path;
	};

	Menu(std::filesystem::path dir, SDL_Renderer* renderer);

	void calculate_current_options();

	std::filesystem::path options_menu();

	static std::filesystem::path rom_picker(SDL_Renderer* renderer);

private:
	std::vector<SDL_FRect> logo_rects;

	std::vector<MenuOptions> options;

	std::vector<MenuOptions> current_options;

	size_t start = 0;
	size_t range = 15;
	size_t selected = 0;

	std::filesystem::path dir;

	void print_options();

	std::vector<SDL_FRect> calc_logo_rects(float start_x, float start_y, float size_w, float size_h);

	void draw_logo();

	SDL_Renderer* renderer;
};