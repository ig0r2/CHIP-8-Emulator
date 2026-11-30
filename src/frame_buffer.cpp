#include "frame_buffer.h"

FrameBuffer::Bits::reference FrameBuffer::operator()(size_t x, size_t y)
{
	return data[y * SCREEN_W + x];
}

bool FrameBuffer::operator()(size_t x, size_t y) const
{
	return data[y * SCREEN_W + x];
}

void FrameBuffer::reset()
{
	data.reset();
}
