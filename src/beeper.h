#pragma once
#include <SDL3/SDL.h>
#include <atomic>

class Beeper {
public:
	Beeper();
	~Beeper();
	void set(bool on);
private:
	static constexpr int SAMPLE_RATE = 44100;
	static constexpr float FREQ = 440.0f;
	static constexpr float VOLUME = 0.01f;
	SDL_AudioStream* stream = nullptr;
	std::atomic<bool> playing{ false };
	float phase = 0.0f;

	static void SDLCALL callback(void* userdata, SDL_AudioStream* s, int additional, int);
};