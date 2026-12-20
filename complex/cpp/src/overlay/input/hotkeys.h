#pragma once

namespace troy::input {

// Takes a snapshot of every virtual key (GetAsyncKeyState) once per rendered frame.
void Poll();

bool IsDown(int vk);
bool WasPressed(int vk);   // down now, up on the previous poll
bool WasReleased(int vk);  // up now, down on the previous poll

// Selftest helpers: force a key state for a frame without physical input.
void SelfTestSetKey(int vk, bool down);
void SelfTestClear();

}  // namespace troy::input
