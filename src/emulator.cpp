#include "emulator.h"
#include "display.h"

#define NNN(instr) ((instr) & 0x0FFF)

void Chip8::set_config(Chip chip) {
	switch (chip) {
	case CHIP8: {
		quirks.SHIFT_VY = true;
		quirks.BXNN = false;
		quirks.VF_RESET = true;
		quirks.INCREMENT_I_LOADSAVE = true;
		break;
	}
	case SUPERCHIP: {
		quirks.SHIFT_VY = false;
		quirks.BXNN = true;
		quirks.VF_RESET = false;
		quirks.INCREMENT_I_LOADSAVE = false;
		break;
	}
	}
}

Chip8::Chip8(SDLDisplay* display) : display(display)
{
	reset();
}

void Chip8::reset()
{
	// clear memory
	std::fill(memory.begin(), memory.end(), 0);

	// clear stack
	while (!stack.empty()) stack.pop();

	// clear registers
	std::fill(regs.V, regs.V + 16, 0);
	regs.I = regs.PC = INSTR_START;

	// load fonts
	std::copy(fonts.begin(), fonts.end(), memory.begin() + FONTS_START);

	// clear screen
	clear_screen();
	display->set_emulator_mode();

	// clear sound
	beeper.set(false);

	// clear time
	frame_counter = 0;
	base_time = std::chrono::steady_clock::now();
	delay_timer = 0;
	sound_timer = 0;
}

void Chip8::load(std::filesystem::path path)
{
	reset();

	auto ext = path.extension().string();
	if (ext == ".sc") set_config(SUPERCHIP);
	else set_config(CHIP8);

	std::ifstream file(path.string(), std::ios::binary | std::ios::ate);
	if (!file.is_open()) {
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "CHIP-8", "Error opening ROM file", nullptr);
		exit(0);
	}

	std::streamoff len = file.tellg();
	if (len <= 0) {
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "CHIP-8", "File is empty", nullptr);
		exit(0);
	}
	if (len > 4096 - INSTR_START) {
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "CHIP-8", "File is too big", nullptr);
		exit(0);
	}
	file.seekg(0, std::ios::beg);

	// load program into memory
	file.read(reinterpret_cast<char*>(memory.data() + INSTR_START), len);
}

void Chip8::clear_screen()
{
	frame_buffer.reset();
	frame_changed = true;
}

void Chip8::draw(unsigned x, unsigned y, const std::vector<uint8_t>& sprite)
{
	// wrap starting coords, but clip sprite over edge ... x mod 2^k = x & (2^k - 1)
	x &= SCREEN_W - 1;
	y &= SCREEN_H - 1;

	regs.V[0xF] = 0;
	for (auto row : sprite) {
		if (y >= SCREEN_H) break;

		for (uint8_t ri = 0; ri < 8; ++ri) {
			if (x + ri >= SCREEN_W) break;

			bool current = frame_buffer(x + ri, y);
			bool next = (row & (0b10000000 >> ri)); // mask bit on place ri in row

			frame_buffer(x + ri, y) = current ^ next;  // resulting pixel is XOR from current and new
			if (current && next) regs.V[0xF] = 1;	// flag if collision
		}
		++y;
	}

	frame_changed = true;
}

bool Chip8::wait_frame_end()
{
	// keep running instructions until we have room
	if (++batch_counter < CLOCK_SPEED / 60)
		return false;
	// correct base_time if window resizing stalled the loop 
	auto now = std::chrono::steady_clock::now();
	if (now - (base_time + frame_duration(frame_counter)) > std::chrono::milliseconds(100)) {
		base_time = now;
		frame_counter = 0;
	}
	// wait for frame time
	std::this_thread::sleep_until(base_time + frame_duration(frame_counter));

	SDL_Event event{ 0 };
	while (SDL_PollEvent(&event)) {
		switch (event.type) {
		case SDL_EVENT_QUIT:
			return true;
		case SDL_EVENT_WINDOW_RESTORED:
		case SDL_EVENT_WINDOW_EXPOSED:
		case SDL_EVENT_WINDOW_SHOWN:
		case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
			frame_changed = true;
			break;

		case SDL_EVENT_KEY_DOWN:
		case SDL_EVENT_KEY_UP:
			if (event.key.scancode == SDL_SCANCODE_ESCAPE) {
				restart = true;
				return true;
			}
			keyboard_handle_event(event);
		}
	}

	if (frame_changed) {
		display->refresh_screen(frame_buffer);
		frame_changed = false;
	}

	++frame_counter;
	batch_counter = 0;
	if (delay_timer > 0) --delay_timer;
	if (sound_timer > 0) --sound_timer;
	beeper.set(sound_timer > 0);

	return false;
}

int Chip8::emulator_loop() {
	// fetch/decode/execute loop
	while (true) {
		if (wait_frame_end()) break;

		if (regs.PC + 1 >= memory.size()) {
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "CHIP-8", "Error: goto: Instruction out of bounds", nullptr);
			return 1;
		}

		uint8_t instr_b1 = memory[regs.PC];  // first byte
		uint8_t instr_b2 = memory[regs.PC + 1];  // second byte

		regs.PC += 2;  // move pointer

		uint16_t instr = (instr_b1 << 8) | instr_b2; // both bytes

		uint8_t instr_n1 = instr_b1 >> 4;  // first nibble
		uint8_t instr_n2 = instr_b1 & 0xF;  // second nibbles
		uint8_t instr_n3 = instr_b2 >> 4;  // third nibble
		uint8_t instr_n4 = instr_b2 & 0xF;  // fourth nibbles


		// 0---
		if (instr_n1 == 0x0) {
			// 00E0 - clear screen
			if (instr_b1 == 0x00 && instr_b2 == 0xE0) {
				clear_screen();
			}
			// 00EE - return
			else if (instr_b1 == 0x00 && instr_b2 == 0xEE) {
				regs.PC = stack.top();
				stack.pop();
			}
			// 0NNN - Call
			else {
				//std::cerr << "call " << NNN(instr);
			}
		}
		// 1NNN - jump
		else if (instr_n1 == 0x1) {
			regs.PC = NNN(instr);
		}
		// 2NNN - *(0xNNN)() - call subroutine
		else if (instr_n1 == 0x2) {
			stack.push(regs.PC);
			regs.PC = NNN(instr);
		}
		// 3XNN - if (Vx == NN) skip
		else if (instr_n1 == 0x3) {
			if (regs.V[instr_n2] == instr_b2)
				regs.PC += 2;
		}
		// 4XNN - if (Vx != NN) skip
		else if (instr_n1 == 0x4) {
			if (regs.V[instr_n2] != instr_b2)
				regs.PC += 2;
		}
		// 5XY0 if (Vx == Vy) skip
		else if (instr_n1 == 0x5 && instr_n4 == 0x0) {
			if (regs.V[instr_n2] == regs.V[instr_n3])
				regs.PC += 2;
		}
		// 6XNN - Vx = NN
		else if (instr_n1 == 0x6) {
			regs.V[instr_n2] = instr_b2;
		}
		// 7XNN - Vx += NN
		else if (instr_n1 == 0x7) {
			regs.V[instr_n2] += instr_b2;
		}
		// 8---
		else if (instr_n1 == 0x8) {
			// 8XY0 - Vx = Vy
			if (instr_n4 == 0x0) {
				regs.V[instr_n2] = regs.V[instr_n3];
			}
			// 8XY1 - Vx |= Vy
			else if (instr_n4 == 0x1) {
				regs.V[instr_n2] |= regs.V[instr_n3];
				if (quirks.VF_RESET) regs.V[0xF] = 0;
			}
			// 8XY2 - Vx &= Vy
			else if (instr_n4 == 0x2) {
				regs.V[instr_n2] &= regs.V[instr_n3];
				if (quirks.VF_RESET) regs.V[0xF] = 0;
			}
			// 8XY3 - Vx ^= Vy
			else if (instr_n4 == 0x3) {
				regs.V[instr_n2] ^= regs.V[instr_n3];
				if (quirks.VF_RESET) regs.V[0xF] = 0;
			}
			// 8XY4 - Vx += Vy
			else if (instr_n4 == 0x4) {
				// flag overflow
				uint8_t flag;
				if (regs.V[instr_n2] + regs.V[instr_n3] > 255) flag = 1;
				else flag = 0;

				regs.V[instr_n2] += regs.V[instr_n3];
				regs.V[0xF] = flag;
			}
			// 8XY5 - Vx -= Vy
			else if (instr_n4 == 0x5) {
				uint8_t flag;
				if (regs.V[instr_n2] >= regs.V[instr_n3]) flag = 1;
				else flag = 0;

				regs.V[instr_n2] -= regs.V[instr_n3];
				regs.V[0xF] = flag;
			}
			// 8XY6 - Vx >>= 1
			else if (instr_n4 == 0x6) {
				if (quirks.SHIFT_VY) regs.V[instr_n2] = regs.V[instr_n3]; // In the CHIP-8 for the original COSMAC VIP
				uint8_t flag = regs.V[instr_n2] & 0x01;  // set VF to shifted bit

				regs.V[instr_n2] >>= 1;
				regs.V[0xF] = flag;
			}
			// 8XY7 - Vx = Vy - Vx
			else if (instr_n4 == 0x7) {
				uint8_t flag;
				if (regs.V[instr_n3] >= regs.V[instr_n2]) flag = 1;
				else flag = 0;

				regs.V[instr_n2] = regs.V[instr_n3] - regs.V[instr_n2];
				regs.V[0xF] = flag;
			}
			// 8XYE - Vx <<= 1
			else if (instr_n4 == 0xE) {
				if (quirks.SHIFT_VY) regs.V[instr_n2] = regs.V[instr_n3]; // In the CHIP-8 for the original COSMAC VIP
				uint8_t flag = (regs.V[instr_n2] & 0x80) >> 7;  // set VF to shifted bit

				regs.V[instr_n2] <<= 1;
				regs.V[0xF] = flag;
			}
		}
		// 9XY0 if (Vx != Vy) skip
		else if (instr_n1 == 0x9 && instr_n4 == 0x0) {
			if (regs.V[instr_n2] != regs.V[instr_n3])
				regs.PC += 2;
		}
		// ANNN - I = NNN
		else if (instr_n1 == 0xA) {
			regs.I = NNN(instr);
		}
		// BNNN - PC = V0 + NNN
		else if (instr_n1 == 0xB) {
			if (quirks.BXNN) regs.PC = regs.V[instr_n2] + NNN(instr);
			else regs.PC = regs.V[0] + NNN(instr);
		}
		// CXNN - Vx = rand() & NN
		else if (instr_n1 == 0xC) {
			regs.V[instr_n2] = rand() & instr_b2;
		}
		// DXYN - Display - draw(Vx, Vy, N)
		// Draws a sprite at coordinate (VX, VY) that has a width of 8 pixels and a height of N pixels
		// Each row of 8 pixels is read as bit-coded starting from memory location I
		else if (instr_n1 == 0xD) {
			uint8_t N = instr_n4;
			uint8_t x = regs.V[instr_n2];
			uint8_t y = regs.V[instr_n3];

			std::vector<uint8_t> sprite;

			for (unsigned i = 0; i < N; ++i) {
				int idx = regs.I + i;
				if (idx < 0 || idx >= memory.size()) {
					SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "CHIP-8", "Error: Reading sprite data out of bounds", nullptr);
					return 1;
				}
				sprite.push_back(memory[idx]);
			}

			draw(x, y, sprite);
		}
		// E---
		else if (instr_n1 == 0xE) {
			// EX9E - if (key() == Vx) - Skip if key Vx is pressed
			if (instr_b2 == 0x9E) {
				if (is_key_pressed(regs.V[instr_n2] & 0x0F))
					regs.PC += 2;
			}
			// EXA1 - if (key() != Vx) - Skip if key Vx is not pressed
			else if (instr_b2 == 0xA1) {
				if (!is_key_pressed(regs.V[instr_n2] & 0x0F))
					regs.PC += 2;
			}
		}
		// F---
		else if (instr_n1 == 0xF) {
			// FX07 - Vx = get_delay()
			if (instr_b2 == 0x07) {
				regs.V[instr_n2] = delay_timer;
			}
			// FX0A - Vx = get_key()
			else if (instr_b2 == 0x0A) {
				uint8_t key = key_up();

				if (key != 0xFF) regs.V[instr_n2] = key;
				else regs.PC -= 2; // Execute this instruction again
			}
			// FX15 - delay_timer(Vx)
			else if (instr_b2 == 0x15) {
				delay_timer = regs.V[instr_n2];
			}
			// FX18 - sound_timer(Vx)
			else if (instr_b2 == 0x18) {
				sound_timer = regs.V[instr_n2];
			}
			// FX1E - I += Vx
			else if (instr_b2 == 0x1E) {
				regs.I += regs.V[instr_n2];
			}
			// FX29 - I = sprite_addr[Vx]
			else if (instr_b2 == 0x29) {
				regs.I = FONTS_START + 5 * (regs.V[instr_n2] & 0x0F);
			}
			// FX33 - set_BCD(Vx) *(I + 0) = BCD(3); *(I + 1) = BCD(2); *(I + 2) = BCD(1);
			else if (instr_b2 == 0x33) {
				uint8_t num = regs.V[instr_n2];
				memory[regs.I] = num / 100;
				memory[regs.I + 1] = num % 100 / 10;
				memory[regs.I + 2] = num % 10;
			}
			// FX55 - reg_dump(Vx, &I);
			else if (instr_b2 == 0x55) {
				for (uint8_t i = 0; i <= instr_n2; ++i)
					memory[regs.I + i] = regs.V[i];
				if (quirks.INCREMENT_I_LOADSAVE) regs.I += instr_n2 + 1;
			}
			// FX65 - reg_load(Vx, &I);
			else if (instr_b2 == 0x65) {
				for (uint8_t i = 0; i <= instr_n2; ++i)
					regs.V[i] = memory[regs.I + i];
				if (quirks.INCREMENT_I_LOADSAVE) regs.I += instr_n2 + 1;
			}
		}
	}

	return restart;
}
