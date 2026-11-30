#pragma once

#include <cstdint>
#include <array>
#include <stack>
#include <vector>
#include <fstream>
#include <filesystem>
#include <thread>
#include <chrono>
#include "keyboard.h"
#include "frame_buffer.h"
#include "beeper.h"

/*
https://en.wikipedia.org/wiki/CHIP-8
https://tobiasvl.github.io/blog/write-a-chip-8-emulator

 CHIP-8 interpreter itself occupies the first 512 bytes of the memory space on these machines.
 For this reason, most programs written for the original system begin at memory location 512 (0x200)
 and do not access any of the memory below the location 512 (0x200).
 The uppermost 256 bytes (0xF00-0xFFF) are reserved for display refresh,
 and the 96 bytes below that (0xEA0-0xEFF) were reserved for the call stack, internal use, and other variables.

In modern CHIP-8 implementations, where the interpreter is running natively outside the 4 KiB memory space,
there is no need to avoid the lower 512 bytes of memory (0x000-0x1FF), and it is common to store font data there.
*/

class SDLDisplay;

class Chip8 {
public:
	Chip8(SDLDisplay* display);

	void load(std::filesystem::path path);

	int emulator_loop();

private:
	struct Quirks {
		/*In the CHIP-8 interpreter for the original COSMAC VIP, this instruction did the following:
		It put the value of VY into VX, and then shifted the value in VX 1 bit to the right (8XY6) or left (8XYE).
		VY was not affected, but the flag register VF would be set to the bit that was shifted out.
		However, starting with CHIP-48 and SUPER-CHIP in the early 1990s, these instructions were changed so that they shifted VX in place, and ignored the Y completely.*/
		bool SHIFT_VY = true;
		/* In the original COSMAC VIP interpreter, this instruction jumped to the address NNN plus the value in the register V0.
		Starting with CHIP-48 and SUPER-CHIP, it was (probably unintentionally) changed to work as BXNN:  It will jump to the address XNN, plus the value in the register VX.*/
		bool BXNN = false;
		/* In CHIP-8 The AND, OR and XOR opcodes (8xy1, 8xy2 and 8xy3) reset the flags register to zero */
		bool VF_RESET = true;
		/* In CHIP-8 The save and load opcodes (Fx55 and Fx65) increment the index register */
		bool INCREMENT_I_LOADSAVE = true;
	} quirks;

	unsigned CLOCK_SPEED = 700; // Hz

	enum Chip { CHIP8, SUPERCHIP };
	void set_config(Chip chip);


	// constants
	const unsigned INSTR_START = 0x200;

	// registers
	struct Registers {
		uint8_t V[16]{};
		uint16_t I;
		uint16_t PC;
	} regs;
	// memory
	std::array<uint8_t, 4096> memory;
	// stack
	std::stack<uint16_t> stack;

	// fonts
	const unsigned FONTS_START = 80;
	std::array<uint8_t, 80> fonts{
		0xF0, 0x90, 0x90, 0x90, 0xF0, // 0
		0x20, 0x60, 0x20, 0x20, 0x70, // 1
		0xF0, 0x10, 0xF0, 0x80, 0xF0, // 2
		0xF0, 0x10, 0xF0, 0x10, 0xF0, // 3
		0x90, 0x90, 0xF0, 0x10, 0x10, // 4
		0xF0, 0x80, 0xF0, 0x10, 0xF0, // 5
		0xF0, 0x80, 0xF0, 0x90, 0xF0, // 6
		0xF0, 0x10, 0x20, 0x40, 0x40, // 7
		0xF0, 0x90, 0xF0, 0x90, 0xF0, // 8
		0xF0, 0x90, 0xF0, 0x10, 0xF0, // 9
		0xF0, 0x90, 0xF0, 0x90, 0x90, // A
		0xE0, 0x90, 0xE0, 0x90, 0xE0, // B
		0xF0, 0x80, 0x80, 0x80, 0xF0, // C
		0xE0, 0x90, 0x90, 0x90, 0xE0, // D
		0xF0, 0x80, 0xF0, 0x80, 0xF0, // E
		0xF0, 0x80, 0xF0, 0x80, 0x80  // F
	};

	// state vars
	bool restart;

	void reset();

	// display
	SDLDisplay* display;
	FrameBuffer frame_buffer;
	bool frame_changed = true;

	void clear_screen();
	void draw(unsigned x, unsigned y, const std::vector<uint8_t>& sprite);

	bool wait_frame_end();


	// timing
	int batch_counter = 0;
	int frame_counter = 0;
	std::chrono::steady_clock::time_point base_time;
	using frame_duration = std::chrono::duration<int, std::ratio<1, 60>>; // 60 frames per second

	uint8_t delay_timer;
	uint8_t sound_timer;

	Beeper beeper;
};