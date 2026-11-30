#include "beeper.h"

Beeper::Beeper()
{
	SDL_AudioSpec spec{ SDL_AUDIO_F32, 1, SAMPLE_RATE };
	stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, callback, this);
	if (!stream) { SDL_Log("Audio open failed: %s", SDL_GetError()); return; }
	SDL_ResumeAudioStreamDevice(stream);   // device starts paused
}

Beeper::~Beeper()
{
	if (stream) SDL_DestroyAudioStream(stream);
}

void Beeper::set(bool on)
{
	playing = on;
}

void SDLCALL Beeper::callback(void* userdata, SDL_AudioStream* s, int additional, int) {
	auto* self = static_cast<Beeper*>(userdata);
	int n = additional / sizeof(float);
	float buf[512];
	while (n > 0) {
		int count = SDL_min(n, 512);
		for (int i = 0; i < count; ++i) {
			buf[i] = self->playing ? (self->phase < 0.5f ? VOLUME : -VOLUME) : 0.0f;
			self->phase += FREQ / SAMPLE_RATE;
			if (self->phase >= 1.0f) self->phase -= 1.0f;
		}
		SDL_PutAudioStreamData(s, buf, count * sizeof(float));
		n -= count;
	}
}