#pragma once
#include "agent.h"

// clasa derivata pentru roboti, mostenire din Agent si polimorfism
// suprascrie parametrii specifici robotilor terestri
class Robot : public Agent {
public:
    Robot(int r, int c) : Agent(KIND_ROBOT, r, c) {}
    int costPerTick() const override { return 1; }
    int batteryDrainPerTick() const override { return 2; }
    int maxBattery() const override { return 300; }
    int speed() const override { return 1; }
    int capacity() const override { return 4; }
};
