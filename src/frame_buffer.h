#pragma once
#include <bitset>

constexpr unsigned SCREEN_W = 64;
constexpr unsigned SCREEN_H = 32;

class FrameBuffer {
private:
	using Bits = std::bitset<SCREEN_W* SCREEN_H>;
	Bits data;
public:
	Bits::reference operator()(size_t x, size_t y); // get/set
	bool operator()(size_t x, size_t y) const;  // const get
	void reset();
};