#include "motion.h"
#include <cmath>

namespace motion {
Mode mode = Idle;
int position[2] = {};
bool known[2] = {}, enabled = false, penDown = false;
const char* fault = "";
static int target[2], delta[2], sign[2], error, homeCount;
static uint32_t lastPulse, settleUntil;
static bool restorePen, settling;

constexpr int penUpAngle = 90;
constexpr int penDownAngle = 122; // Calibrate for the installed servo linkage.
constexpr uint32_t penLiftMs = 300;
constexpr uint32_t penLowerMs = 200;

static void servoAngle(int angle) {
    float us = 544 + angle * (2400 - 544) / 180.0f;
    ledcWrite(channel, lroundf(us * 65535 / 20000));
}

void setPen(bool down) {
    if (penDown == down) return;
    penDown = down;
    servoAngle(down ? penDownAngle : penUpAngle);
    settling = true;
    settleUntil = millis() + (down ? penLowerMs : penLiftMs);
}

void enable(bool on) {
    if (enabled == on) return;
    if (!on) {
        restorePen = penDown && mode == Line;
        setPen(false);
    }
    for (int pin : enablePin) digitalWrite(pin, on ? LOW : HIGH);
    enabled = on;
    if (on && restorePen) {
        setPen(true);
        restorePen = false;
    }
}

void begin() {
    for (int i = 0; i < 2; ++i) {
        pinMode(enablePin[i], OUTPUT);
        digitalWrite(enablePin[i], HIGH);
        pinMode(step[i], OUTPUT);
        digitalWrite(step[i], LOW);
        pinMode(dir[i], OUTPUT);
        pinMode(limit[i], INPUT); // Board provides the switch bias.
    }
    ledcSetup(channel, 50, 16);
    ledcAttachPin(servo, channel);
    servoAngle(penUpAngle);
    settling = true;
    settleUntil = millis() + penLiftMs;
    enable(true);
}

void home() {
    setPen(false);
    fault = "";
    known[0] = known[1] = false;
    mode = HomeX;
    homeCount = 0;
}

void move(int x, int y) {
    target[0] = x;
    target[1] = y;
    for (int i = 0; i < 2; ++i) {
        delta[i] = target[i] >= position[i] ? target[i] - position[i] : position[i] - target[i];
        sign[i] = target[i] >= position[i] ? 1 : -1;
    }
    error = delta[0] - delta[1];
    mode = (delta[0] || delta[1]) ? Line : Idle;
}

void jog(int axis, int pulses) {
    int dest[] = {position[0], position[1]};
    dest[axis] += pulses;
    if (known[axis]) dest[axis] = constrain(dest[axis], 0, maxPulse[axis]);
    move(dest[0], dest[1]);
}

static void pulse(bool x, bool y, int sx, int sy) {
    bool take[] = {x, y};
    int direction[] = {sx, sy};
    for (int i = 0; i < 2; ++i)
        if (take[i]) digitalWrite(dir[i], direction[i] < 0 ? HIGH : LOW);
    delayMicroseconds(3);
    for (int i = 0; i < 2; ++i)
        if (take[i]) digitalWrite(step[i], HIGH);
    delayMicroseconds(175);
    for (int i = 0; i < 2; ++i) {
        if (take[i]) {
            digitalWrite(step[i], LOW);
            position[i] += direction[i];
        }
    }
    lastPulse = micros();
}

void tick() {
    if (!enabled || mode == Idle || micros() - lastPulse < 175) return;
    if (settling && int32_t(millis() - settleUntil) < 0) return;
    settling = false;
    if (mode == HomeX || mode == HomeY) {
        int axis = mode == HomeY;
        if (digitalRead(limit[axis]) == LOW) {
            known[axis] = true;
            position[axis] = 0;
            homeCount = 0;
            mode = axis ? Idle : HomeY;
        } else if (++homeCount > maxPulse[axis] + 16) {
            mode = Idle;
            fault = "Home switch not reached. Check switch and direction, then home again.";
            enable(false);
        } else pulse(axis == 0, axis == 1, -1, -1);
        return;
    }

    int twice = 2 * error;
    bool take[] = {twice > -delta[1], twice < delta[0]};
    for (int i = 0; i < 2; ++i) {
        if (take[i] && sign[i] < 0 && digitalRead(limit[i]) == LOW) {
            bool unexpected = known[i] && position[i] > 8;
            known[i] = true;
            position[i] = 0;
            mode = Idle;
            if (unexpected) {
                fault = "Unexpected limit switch. Home again.";
                known[i] = false;
                enable(false);
            } else {
                target[i] = 0;
                move(target[0], target[1]);
            }
            return;
        }
    }
    if (take[0]) error -= delta[1];
    if (take[1]) error += delta[0];
    pulse(take[0], take[1], sign[0], sign[1]);
    if (position[0] == target[0] && position[1] == target[1]) mode = Idle;
}
}
