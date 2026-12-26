#pragma once
#include <Arduino.h>
namespace motion {
constexpr int dir[] = {33, 21}, step[] = {25, 19}, enablePin[] = {32, 18};
constexpr int limit[] = {12, 13}, maxPulse[] = {6600, 11684}; // 40 pulses/mm
constexpr int servo = 27, channel = 0;
enum Mode { Idle, HomeX, HomeY, Line };
extern Mode mode;
extern int position[2];
extern bool known[2], enabled, penDown;
extern const char* fault;
void begin();
void setPen(bool down);
void enable(bool on);
void home();
void move(int x, int y);
void jog(int axis, int delta);
void tick();
}
