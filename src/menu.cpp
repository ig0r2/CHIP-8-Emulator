#include "menu.h"

#include <iostream>

Menu::Menu(std::filesystem::path dir, SDL_Renderer* renderer) : dir(dir), renderer(renderer) {
	for (auto const& dir_entry : std::filesystem::directory_iterator{ dir }) {
		if (dir_entry.is_regular_file()) {
			std::string ext = dir_entry.path().extension().string();
			if (ext != ".ch8" && ext != ".sc") {
				continue;
			}
		}

		options.push_back(MenuOptions{
			dir_entry.is_directory() ? DIR : FILE,
			false,
			dir_entry.path().stem().string(),
			dir_entry.path()
			});
	}

	logo_rects = calc_logo_rects(50, 50, 10, 18);
}

std::filesystem::path Menu::options_menu() {
	print_options();

	while (true) {
		SDL_Event event{};
		if (!SDL_WaitEvent(&event)) {
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "CHIP-8 Error", SDL_GetError(), nullptr);
			return "";
		}

		bool changed = false;
		bool esc = false;
		bool enter_child = false;

		while (true) {
			switch (event.type) {
			case SDL_EVENT_QUIT:
				exit(0);
			case SDL_EVENT_WINDOW_RESTORED:
			case SDL_EVENT_WINDOW_EXPOSED:
			case SDL_EVENT_WINDOW_SHOWN:
			case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
				changed = true;
				break;
			case SDL_EVENT_KEY_DOWN:
				switch (event.key.scancode) {
				case SDL_SCANCODE_RIGHT:
				case SDL_SCANCODE_KP_ENTER:
				case SDL_SCANCODE_RETURN:
					if (options.empty()) break;
					enter_child = true;
					changed = true;
					break;
				case SDL_SCANCODE_UP:
					if (options.empty()) break;
					if (selected > 0) --selected;
					changed = true;
					break;
				case SDL_SCANCODE_DOWN:
					if (options.empty()) break;
					if (selected < options.size() - 1) ++selected;
					changed = true;
					break;
				case SDL_SCANCODE_LEFT:
				case SDL_SCANCODE_ESCAPE:
					esc = true;
					break;
				}

			}
			if (!SDL_PollEvent(&event)) break;   // refill e with the next queued event
		}

		if (enter_child) {
			if (options[selected].type == FILE)
				return options[selected].path;

			Menu child_menu(options[selected].path, renderer);
			std::filesystem::path res = child_menu.options_menu();

			if (res != "") return res;
		}

		if (esc) return "";

		if (changed) print_options();
	}

	return "";
}

void Menu::calculate_current_options() {
	auto size = options.size();

	size_t end = start + range;

	if (selected >= end) {
		++start;
		++end;
	}
	else if ((selected < start) || (selected == start && selected != 0)) {
		--start;
		--end;
	}

	current_options.clear();

	for (size_t i = start; i <= end; ++i) {
		if (i == start && start > 0) {
			current_options.push_back(MenuOptions{ .type = MORE });
			continue;
		}

		if (i >= size) {
			current_options.push_back(MenuOptions{ .type = EMPTY });
			continue;
		}

		if (i == end && i < size - 1) {
			current_options.push_back(MenuOptions{ .type = MORE });
			break;
		}

		if (selected == i)
			options[i].selected = true;
		else
			options[i].selected = false;

		current_options.push_back(options[i]);
	}
}

void Menu::print_options() {
	calculate_current_options();

	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderClear(renderer);

	SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

	float text_scale = 2;
	float text_size = 8 * text_scale;

	for (size_t i = 0; i < current_options.size(); ++i) {
		float y = 200 + i * (text_size + 8);
		if (current_options[i].type == Menu::EMPTY) {
			continue;
		}
		else if (current_options[i].type == Menu::MORE) {
			SDL_SetRenderScale(renderer, text_scale, text_scale);
			SDL_RenderDebugText(renderer, 40.0f / text_scale, y / text_scale, "...");
			SDL_SetRenderScale(renderer, 1.0f, 1.0f);
		}
		else {
			if (current_options[i].selected) {
				SDL_SetRenderDrawColor(renderer, 20, 20, 180, 255);
				SDL_FRect bar{ 32, y - 4, 800 - 64, (text_size + 8) };
				SDL_RenderFillRect(renderer, &bar);
				SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
			}

			SDL_SetRenderScale(renderer, text_scale, text_scale);
			SDL_RenderDebugText(renderer, 40.0f / text_scale, y / text_scale, current_options[i].name.c_str());
			SDL_SetRenderScale(renderer, 1.0f, 1.0f);
		}
	}

	draw_logo();

	SDL_RenderPresent(renderer);
}

std::vector<SDL_FRect> Menu::calc_logo_rects(float start_x, float start_y, float size_w, float size_h) {
	std::vector<SDL_FRect> rects{};

	const std::string logo = R"(
 #######    ##     ##   ########   ########             #######
##     ##   ##     ##      ##      ##     ##           ##     ##
##          ##     ##      ##      ##     ##           ##     ##
##          #########      ##      ########    #####    #######
##          ##     ##      ##      ##                  ##     ##
##     ##   ##     ##      ##      ##                  ##     ##
 #######    ##     ##   ########   ##                   #######
)";

	int x = 0, y = 0;

	for (size_t i = 1; i < logo.size(); ++i) {
		char c = logo[i];
		if (c == '\n') {
			++y;
			x = 0;
			continue;
		}
		if (c != ' ' && c != '\r' && c != '\t') {
			rects.push_back(SDL_FRect{
				.x = start_x + x * size_w,
				.y = start_y + y * size_h,
				.w = size_w, .h = size_h });
		}
		++x;
	}

	return rects;
}

void Menu::draw_logo() {
	SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
	SDL_RenderFillRects(renderer, logo_rects.data(), logo_rects.size());
}

std::filesystem::path Menu::rom_picker(SDL_Renderer* renderer)
{
	auto roms = std::filesystem::path(SDL_GetBasePath()) / "roms";
	if (!std::filesystem::exists(roms)) {
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error", "ROM folder missing", nullptr);
		exit(0);
	}
	auto path = Menu(roms, renderer).options_menu();
	if (path == "") exit(0);
	return path;
}